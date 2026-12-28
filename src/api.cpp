#include "engine/api.h"
#include "engine/accel.h"
#include "engine/io.h"
#include "engine/modeling.h"
#include "engine/scene.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

struct EngineScene {
	engine::Scene data;
};

namespace {

engine::Format to_format(int32_t fmt) {
	switch (fmt) {
		case 1: return engine::Format::Obj;
		case 2: return engine::Format::Gltf;
		case 3: return engine::Format::Glb;
		case 4: return engine::Format::Fbx;
		default: return engine::Format::Auto;
	}
}

engine::SkinMode to_skin_mode(int32_t mode) {
	switch (mode) {
		case 1: return engine::SkinMode::DualQuaternion;
		case 2: return engine::SkinMode::Blended;
		default: return engine::SkinMode::LinearBlend;
	}
}

bool valid_mesh_idx(const EngineScene* s, int32_t idx) {
	return s && idx >= 0 && static_cast<size_t>(idx) < s->data.meshes.size();
}

} // namespace

extern "C" {

ENGINE_API const char* engine_version(void) { return "1.1.0"; }
ENGINE_API void engine_free_buffer(void* ptr) { std::free(ptr); }
ENGINE_API EngineScene* scene_create(void) { return new (std::nothrow) EngineScene(); }
ENGINE_API void scene_destroy(EngineScene* scene) { delete scene; }
ENGINE_API void scene_clear(EngineScene* scene) { if (scene) scene->data.clear(); }
ENGINE_API void scene_update(EngineScene* scene) { if (scene) scene->data.update_transforms(); }

ENGINE_API int32_t scene_add_plane(EngineScene* scene, const char* name, float size) {
	if (!scene) return -1;
	try {
		engine::Mesh m = engine::Mesh::make_plane(size);
		if (name && name[0]) m.name = name;
		engine::Object obj; obj.name = m.name; obj.mesh_index = scene->data.add_mesh(std::move(m));
		scene->data.add_object(std::move(obj));
		return obj.mesh_index;
	} catch (...) { return -1; }
}

ENGINE_API int32_t scene_add_cube(EngineScene* scene, const char* name, float size) {
	if (!scene) return -1;
	try {
		engine::Mesh m = engine::Mesh::make_cube(size);
		if (name && name[0]) m.name = name;
		engine::Object obj; obj.name = m.name; obj.mesh_index = scene->data.add_mesh(std::move(m));
		scene->data.add_object(std::move(obj));
		return obj.mesh_index;
	} catch (...) { return -1; }
}

ENGINE_API int32_t scene_add_sphere(EngineScene* scene, const char* name, float radius, uint32_t segments, uint32_t rings) {
	if (!scene) return -1;
	try {
		engine::Mesh m = engine::Mesh::make_sphere(radius, segments, rings);
		if (name && name[0]) m.name = name;
		engine::Object obj; obj.name = m.name; obj.mesh_index = scene->data.add_mesh(std::move(m));
		scene->data.add_object(std::move(obj));
		return obj.mesh_index;
	} catch (...) { return -1; }
}

ENGINE_API int32_t scene_mesh_count(const EngineScene* scene) { return scene ? static_cast<int32_t>(scene->data.meshes.size()) : 0; }
ENGINE_API int32_t scene_armature_count(const EngineScene* scene) { return scene ? static_cast<int32_t>(scene->data.armatures.size()) : 0; }
ENGINE_API int32_t scene_clip_count(const EngineScene* scene) { return scene ? static_cast<int32_t>(scene->data.clips.size()) : 0; }
ENGINE_API int32_t scene_object_count(const EngineScene* scene) { return scene ? static_cast<int32_t>(scene->data.objects.size()) : 0; }

ENGINE_API int32_t scene_mesh_vertex_count(const EngineScene* scene, int32_t mesh_index) {
	return valid_mesh_idx(scene, mesh_index) ? static_cast<int32_t>(scene->data.meshes[mesh_index].vertex_count()) : 0;
}
ENGINE_API int32_t scene_mesh_face_count(const EngineScene* scene, int32_t mesh_index) {
	return valid_mesh_idx(scene, mesh_index) ? static_cast<int32_t>(scene->data.meshes[mesh_index].face_count()) : 0;
}
ENGINE_API int32_t scene_armature_bone_count(const EngineScene* scene, int32_t armature_index) {
	if (!scene || armature_index < 0 || static_cast<size_t>(armature_index) >= scene->data.armatures.size()) return 0;
	return static_cast<int32_t>(scene->data.armatures[armature_index].bones.size());
}
ENGINE_API float scene_clip_duration(const EngineScene* scene, int32_t clip_index) {
	if (!scene || clip_index < 0 || static_cast<size_t>(clip_index) >= scene->data.clips.size()) return 0.0f;
	return scene->data.clips[clip_index].duration;
}

ENGINE_API int32_t scene_mesh_optimize(EngineScene* scene, int32_t mesh_index) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return scene->data.meshes[mesh_index].optimize() ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_simplify(EngineScene* scene, int32_t mesh_index, float target_ratio, float target_error) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return scene->data.meshes[mesh_index].simplify(target_ratio, target_error) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_spatial_sort(EngineScene* scene, int32_t mesh_index) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return scene->data.meshes[mesh_index].spatial_sort() ? 1 : 0; } catch (...) { return 0; }
}

ENGINE_API int32_t scene_mesh_extrude(EngineScene* scene, int32_t mesh_index, const int32_t* faces, uint32_t face_count, float distance) {
	if (!valid_mesh_idx(scene, mesh_index) || !faces || face_count == 0u) return 0;
	try { return engine::modeling::extrude_faces(scene->data.meshes[mesh_index], std::vector<int32_t>(faces, faces + face_count), distance) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_inset(EngineScene* scene, int32_t mesh_index, const int32_t* faces, uint32_t face_count, float thickness, float depth) {
	if (!valid_mesh_idx(scene, mesh_index) || !faces || face_count == 0u) return 0;
	try { return engine::modeling::inset_faces(scene->data.meshes[mesh_index], std::vector<int32_t>(faces, faces + face_count), thickness, depth) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_bevel(EngineScene* scene, int32_t mesh_index, const int32_t* faces, uint32_t face_count, float width, uint32_t segments) {
	if (!valid_mesh_idx(scene, mesh_index) || !faces || face_count == 0u) return 0;
	try { return engine::modeling::bevel_faces(scene->data.meshes[mesh_index], std::vector<int32_t>(faces, faces + face_count), width, segments) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_subdivide(EngineScene* scene, int32_t mesh_index, uint32_t levels) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return engine::modeling::subdivide_catmull_clark(scene->data.meshes[mesh_index], levels) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_mirror(EngineScene* scene, int32_t mesh_index, uint32_t axis_mask, float merge_threshold) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return engine::modeling::mirror_mesh(scene->data.meshes[mesh_index], axis_mask, merge_threshold) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_remesh_voxel(EngineScene* scene, int32_t mesh_index, float voxel_size) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return engine::modeling::remesh_voxel(scene->data.meshes[mesh_index], voxel_size) ? 1 : 0; } catch (...) { return 0; }
}
ENGINE_API int32_t scene_mesh_unwrap_uv(EngineScene* scene, int32_t mesh_index) {
	if (!valid_mesh_idx(scene, mesh_index)) return 0;
	try { return engine::modeling::unwrap_uv(scene->data.meshes[mesh_index]) ? 1 : 0; } catch (...) { return 0; }
}

ENGINE_API int32_t scene_raycast_mesh(
	const EngineScene* scene, int32_t mesh_index, const float origin[3], const float dir[3],
	float* out_distance, float out_point[3], float out_normal[3], uint32_t* out_tri_index
) {
	if (!valid_mesh_idx(scene, mesh_index) || !origin || !dir) return 0;
	try {
		const engine::TriMesh tri = scene->data.meshes[mesh_index].triangulate();
		engine::Accel accel; accel.build(tri);
		const engine::RayHit hit = accel.raycast(engine::Vec3(origin[0], origin[1], origin[2]), engine::Vec3(dir[0], dir[1], dir[2]));
		if (!hit.hit) return 0;
		if (out_distance) *out_distance = hit.distance;
		if (out_point) { out_point[0] = hit.point.x; out_point[1] = hit.point.y; out_point[2] = hit.point.z; }
		if (out_normal) { out_normal[0] = hit.normal.x; out_normal[1] = hit.normal.y; out_normal[2] = hit.normal.z; }
		if (out_tri_index) *out_tri_index = hit.tri_index;
		return 1;
	} catch (...) { return 0; }
}

ENGINE_API int32_t scene_auto_rig_mesh(EngineScene* scene, int32_t mesh_index, int32_t armature_index, float falloff) {
	if (!valid_mesh_idx(scene, mesh_index) || armature_index < 0 || static_cast<size_t>(armature_index) >= scene->data.armatures.size()) return 0;
	try {
		engine::skin::bind_automatic_weights(scene->data.meshes[mesh_index], scene->data.armatures[armature_index], falloff);
		return 1;
	} catch (...) { return 0; }
}

ENGINE_API int32_t scene_deform_skinned_mesh(
	const EngineScene* scene, int32_t mesh_index, int32_t armature_index, int32_t clip_index,
	float time, int32_t skin_mode, float dq_blend, float* out_positions_xyz, float* out_normals_xyz, uint32_t max_vertices
) {
	if (!valid_mesh_idx(scene, mesh_index) || !out_positions_xyz || armature_index < 0 || static_cast<size_t>(armature_index) >= scene->data.armatures.size()) return 0;
	try {
		const engine::Mesh& mesh = scene->data.meshes[mesh_index];
		const engine::Armature& arm = scene->data.armatures[armature_index];
		engine::Pose pose = arm.create_rest_pose();
		if (clip_index >= 0 && static_cast<size_t>(clip_index) < scene->data.clips.size()) {
			arm.apply_clip(pose, scene->data.clips[clip_index], time, 1.0f, false);
		}
		arm.evaluate_fk(pose); arm.solve_ik(pose); arm.update_skin_matrices(pose);

		std::vector<engine::Vec3> pos, nrm;
		engine::skin::deform(mesh, pose, to_skin_mode(skin_mode), dq_blend, pos, nrm);
		const uint32_t count = std::min(max_vertices, static_cast<uint32_t>(pos.size()));
		for (uint32_t i = 0u; i < count; ++i) {
			out_positions_xyz[i * 3u] = pos[i].x; out_positions_xyz[i * 3u + 1u] = pos[i].y; out_positions_xyz[i * 3u + 2u] = pos[i].z;
			if (out_normals_xyz) { out_normals_xyz[i * 3u] = nrm[i].x; out_normals_xyz[i * 3u + 1u] = nrm[i].y; out_normals_xyz[i * 3u + 2u] = nrm[i].z; }
		}
		return static_cast<int32_t>(count);
	} catch (...) { return 0; }
}

ENGINE_API int32_t scene_import_memory(EngineScene* scene, const uint8_t* data, size_t size, int32_t fmt) {
	if (!scene || !data || size == 0u) return 0;
	try { return engine::import_memory(data, size, to_format(fmt), scene->data).ok ? 1 : 0; } catch (...) { return 0; }
}

ENGINE_API int32_t scene_export_memory(const EngineScene* scene, int32_t fmt, uint8_t** out_data, size_t* out_size) {
	if (!scene || !out_data || !out_size) return 0;
	*out_data = nullptr; *out_size = 0u;
	try {
		std::vector<uint8_t> buf;
		if (!engine::export_memory(scene->data, to_format(fmt), buf).ok || buf.empty()) return 0;
		void* raw = std::malloc(buf.size());
		if (!raw) return 0;
		std::memcpy(raw, buf.data(), buf.size());
		*out_data = static_cast<uint8_t*>(raw);
		*out_size = buf.size();
		return 1;
	} catch (...) { return 0; }
}

ENGINE_API int32_t scene_import_file(EngineScene* scene, const char* path, int32_t fmt) {
	if (!scene || !path) return 0;
	try { return engine::import_file(path, scene->data, to_format(fmt)).ok ? 1 : 0; } catch (...) { return 0; }
}

ENGINE_API int32_t scene_export_file(const EngineScene* scene, const char* path, int32_t fmt) {
	if (!scene || !path) return 0;
	try { return engine::export_file(path, scene->data, to_format(fmt)).ok ? 1 : 0; } catch (...) { return 0; }
}

} // extern "C"
