#include "abi/aoi_kernel.h"

#include <godot_cpp/core/class_db.hpp>
#include "core/aoi_modeling.h"
#include "core/aoi_sculpt.h"
#include "io/aoi_mesh_io.h"

namespace godot {

String AoiKernel::get_kernel_version() const {
	return String("AOI Kernel C++20 v1.0.0");
}

uint64_t AoiKernel::get_memory_bytes() const {
	return static_cast<uint64_t>(_store.total_memory_bytes());
}

int64_t AoiKernel::create_mesh(
	const PackedVector3Array& positions,
	const PackedVector2Array& uvs,
	const PackedInt32Array& quad_indices,
	const PackedInt32Array& tri_indices
) {
	std::vector<glm::vec3> pos;
	pos.reserve(positions.size());
	for (int64_t i = 0; i < positions.size(); ++i) {
		const Vector3& p = positions[i];
		pos.emplace_back(p.x, p.y, p.z);
	}

	std::vector<glm::vec2> uv_arr;
	uv_arr.reserve(uvs.size());
	for (int64_t i = 0; i < uvs.size(); ++i) {
		const Vector2& u = uvs[i];
		uv_arr.emplace_back(u.x, u.y);
	}

	std::vector<std::vector<int32_t>> polys;
	polys.reserve((quad_indices.size() / 4) + (tri_indices.size() / 3));
	for (int64_t i = 0; i + 3 < quad_indices.size(); i += 4) {
		polys.push_back({quad_indices[i], quad_indices[i + 1], quad_indices[i + 2], quad_indices[i + 3]});
	}
	for (int64_t i = 0; i + 2 < tri_indices.size(); i += 3) {
		polys.push_back({tri_indices[i], tri_indices[i + 1], tri_indices[i + 2]});
	}
	return _store.create_mesh(pos, uv_arr, polys);
}

void AoiKernel::destroy_mesh(int64_t handle) {
	_store.destroy_mesh(handle);
}

bool AoiKernel::is_mesh_valid(int64_t handle) const {
	return _store.is_valid(handle);
}

PackedVector3Array AoiKernel::build_solid_vertices(int64_t handle, bool smooth, float crease_angle_deg) const {
	PackedVector3Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	const aoi::RenderBuffers buf = slot->mesh.build_render_buffers(smooth, crease_angle_deg);
	out.resize(static_cast<int64_t>(buf.vertices.size()));
	for (size_t i = 0; i < buf.vertices.size(); ++i) {
		out[static_cast<int64_t>(i)] = Vector3(buf.vertices[i].x, buf.vertices[i].y, buf.vertices[i].z);
	}
	return out;
}

PackedVector3Array AoiKernel::build_solid_normals(int64_t handle, bool smooth, float crease_angle_deg) const {
	PackedVector3Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	const aoi::RenderBuffers buf = slot->mesh.build_render_buffers(smooth, crease_angle_deg);
	out.resize(static_cast<int64_t>(buf.normals.size()));
	for (size_t i = 0; i < buf.normals.size(); ++i) {
		out[static_cast<int64_t>(i)] = Vector3(buf.normals[i].x, buf.normals[i].y, buf.normals[i].z);
	}
	return out;
}

PackedVector2Array AoiKernel::build_solid_uvs(int64_t handle, bool smooth, float crease_angle_deg) const {
	PackedVector2Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	const aoi::RenderBuffers buf = slot->mesh.build_render_buffers(smooth, crease_angle_deg);
	out.resize(static_cast<int64_t>(buf.uvs.size()));
	for (size_t i = 0; i < buf.uvs.size(); ++i) {
		out[static_cast<int64_t>(i)] = Vector2(buf.uvs[i].x, buf.uvs[i].y);
	}
	return out;
}

PackedInt32Array AoiKernel::build_solid_indices(int64_t handle, bool smooth, float crease_angle_deg) const {
	PackedInt32Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	const aoi::RenderBuffers buf = slot->mesh.build_render_buffers(smooth, crease_angle_deg);
	out.resize(static_cast<int64_t>(buf.indices.size()));
	for (size_t i = 0; i < buf.indices.size(); ++i) {
		out[static_cast<int64_t>(i)] = buf.indices[i];
	}
	return out;
}

PackedVector3Array AoiKernel::build_wire_segments(int64_t handle) const {
	PackedVector3Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	const std::vector<glm::vec3> segs = slot->mesh.build_wire_segments();
	out.resize(static_cast<int64_t>(segs.size()));
	for (size_t i = 0; i < segs.size(); ++i) {
		out[static_cast<int64_t>(i)] = Vector3(segs[i].x, segs[i].y, segs[i].z);
	}
	return out;
}

PackedVector3Array AoiKernel::build_outline_normals(int64_t handle) const {
	PackedVector3Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	const std::vector<glm::vec3> nrms = slot->mesh.build_welded_outline_normals();
	out.resize(static_cast<int64_t>(nrms.size()));
	for (size_t i = 0; i < nrms.size(); ++i) {
		out[static_cast<int64_t>(i)] = Vector3(nrms[i].x, nrms[i].y, nrms[i].z);
	}
	return out;
}

PackedInt32Array AoiKernel::get_topology_stats(int64_t handle) const {
	PackedInt32Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	out.resize(4);
	out[0] = static_cast<int32_t>(slot->mesh.verts.size());
	out[1] = slot->mesh.edge_count;
	out[2] = static_cast<int32_t>(slot->mesh.faces.size());
	out[3] = slot->mesh.triangle_count();
	return out;
}

void AoiKernel::rebuild_bvh(int64_t handle) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return;
	slot->bvh_dirty = true;
	_store.ensure_bvh(slot);
}

PackedFloat32Array AoiKernel::raycast_mesh(int64_t handle, const Vector3& local_origin, const Vector3& local_dir) {
	PackedFloat32Array out;
	out.resize(3);
	out[0] = 0.0f;
	out[1] = -1.0f;
	out[2] = -1.0f;
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return out;
	_store.ensure_bvh(slot);
	const aoi::RayHitResult hit = slot->bvh->raycast(
		glm::vec3(local_origin.x, local_origin.y, local_origin.z),
		glm::vec3(local_dir.x, local_dir.y, local_dir.z)
	);
	if (hit.hit) {
		out[0] = 1.0f;
		out[1] = hit.distance;
		out[2] = static_cast<float>(hit.face_index);
	}
	return out;
}

PackedInt32Array AoiKernel::query_vertices_in_radius(int64_t handle, const Vector3& local_center, float radius) const {
	PackedInt32Array out;
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr || !slot->bvh) return out;
	const std::vector<int32_t> hits = slot->bvh->query_vertices_in_radius(
		slot->mesh,
		glm::vec3(local_center.x, local_center.y, local_center.z),
		radius
	);
	out.resize(static_cast<int64_t>(hits.size()));
	for (size_t i = 0; i < hits.size(); ++i) {
		out[static_cast<int64_t>(i)] = hits[i];
	}
	return out;
}

bool AoiKernel::extrude_faces(int64_t handle, const PackedInt32Array& face_indices, float distance) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return false;
	std::vector<int32_t> faces_vec(face_indices.size());
	for (int64_t i = 0; i < face_indices.size(); ++i) faces_vec[i] = face_indices[i];
	const bool ok = aoi::AoiModeling::extrude_faces(slot->mesh, faces_vec, distance);
	if (ok) slot->bvh_dirty = true;
	return ok;
}

bool AoiKernel::inset_faces(int64_t handle, const PackedInt32Array& face_indices, float thickness, float depth) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return false;
	std::vector<int32_t> faces_vec(face_indices.size());
	for (int64_t i = 0; i < face_indices.size(); ++i) faces_vec[i] = face_indices[i];
	const bool ok = aoi::AoiModeling::inset_faces(slot->mesh, faces_vec, thickness, depth);
	if (ok) slot->bvh_dirty = true;
	return ok;
}

bool AoiKernel::subdivide_catmull_clark(int64_t handle, int32_t levels) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return false;
	const bool ok = aoi::AoiModeling::subdivide_catmull_clark(slot->mesh, levels);
	if (ok) slot->bvh_dirty = true;
	return ok;
}

int32_t AoiKernel::weld_vertices_by_distance(int64_t handle, float threshold) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return 0;
	const int32_t removed = aoi::AoiModeling::weld_vertices_by_distance(slot->mesh, threshold);
	if (removed > 0) slot->bvh_dirty = true;
	return removed;
}

bool AoiKernel::apply_sculpt_brush(
	int64_t handle,
	int32_t brush_mode,
	const Vector3& local_hit,
	const Vector3& local_normal,
	const Vector3& local_delta,
	float radius,
	float strength
) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return false;
	const bool ok = aoi::AoiSculpt::apply_brush(
		slot->mesh,
		brush_mode,
		glm::vec3(local_hit.x, local_hit.y, local_hit.z),
		glm::vec3(local_normal.x, local_normal.y, local_normal.z),
		glm::vec3(local_delta.x, local_delta.y, local_delta.z),
		radius,
		strength
	);
	if (ok) slot->bvh_dirty = true;
	return ok;
}

int64_t AoiKernel::import_obj_text(const String& obj_text) {
	const CharString utf8 = obj_text.utf8();
	const std::string str(utf8.get_data(), static_cast<size_t>(utf8.length()));
	aoi::AoiBMesh temp;
	if (!aoi::AoiMeshIO::parse_obj_from_memory(str, temp)) return 0;

	std::vector<std::vector<int32_t>> polys;
	polys.reserve(temp.faces.size());
	for (size_t fi = 0; fi < temp.faces.size(); ++fi) {
		polys.push_back(temp.get_face_verts(static_cast<int32_t>(fi)));
	}
	return _store.create_mesh(temp.positions, temp.uvs, polys);
}

String AoiKernel::export_obj_text(int64_t handle) const {
	const aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return String();
	const std::string out = aoi::AoiMeshIO::serialize_obj_to_memory(slot->mesh);
	return String::utf8(out.c_str(), static_cast<int>(out.size()));
}

bool AoiKernel::optimize_vertex_cache(int64_t handle) {
	aoi::MeshSlot* slot = _store.get_slot(handle);
	if (slot == nullptr) return false;
	const bool ok = aoi::AoiMeshIO::optimize_mesh_topology(slot->mesh);
	if (ok) slot->bvh_dirty = true;
	return ok;
}

void AoiKernel::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_kernel_version"), &AoiKernel::get_kernel_version);
	ClassDB::bind_method(D_METHOD("get_memory_bytes"), &AoiKernel::get_memory_bytes);
	ClassDB::bind_method(D_METHOD("create_mesh", "positions", "uvs", "quad_indices", "tri_indices"), &AoiKernel::create_mesh);
	ClassDB::bind_method(D_METHOD("destroy_mesh", "handle"), &AoiKernel::destroy_mesh);
	ClassDB::bind_method(D_METHOD("is_mesh_valid", "handle"), &AoiKernel::is_mesh_valid);

	ClassDB::bind_method(D_METHOD("build_solid_vertices", "handle", "smooth", "crease_angle_deg"), &AoiKernel::build_solid_vertices);
	ClassDB::bind_method(D_METHOD("build_solid_normals", "handle", "smooth", "crease_angle_deg"), &AoiKernel::build_solid_normals);
	ClassDB::bind_method(D_METHOD("build_solid_uvs", "handle", "smooth", "crease_angle_deg"), &AoiKernel::build_solid_uvs);
	ClassDB::bind_method(D_METHOD("build_solid_indices", "handle", "smooth", "crease_angle_deg"), &AoiKernel::build_solid_indices);
	ClassDB::bind_method(D_METHOD("build_wire_segments", "handle"), &AoiKernel::build_wire_segments);
	ClassDB::bind_method(D_METHOD("build_outline_normals", "handle"), &AoiKernel::build_outline_normals);
	ClassDB::bind_method(D_METHOD("get_topology_stats", "handle"), &AoiKernel::get_topology_stats);

	ClassDB::bind_method(D_METHOD("rebuild_bvh", "handle"), &AoiKernel::rebuild_bvh);
	ClassDB::bind_method(D_METHOD("raycast_mesh", "handle", "local_origin", "local_dir"), &AoiKernel::raycast_mesh);
	ClassDB::bind_method(D_METHOD("query_vertices_in_radius", "handle", "local_center", "radius"), &AoiKernel::query_vertices_in_radius);

	ClassDB::bind_method(D_METHOD("extrude_faces", "handle", "face_indices", "distance"), &AoiKernel::extrude_faces);
	ClassDB::bind_method(D_METHOD("inset_faces", "handle", "face_indices", "thickness", "depth"), &AoiKernel::inset_faces);
	ClassDB::bind_method(D_METHOD("subdivide_catmull_clark", "handle", "levels"), &AoiKernel::subdivide_catmull_clark);
	ClassDB::bind_method(D_METHOD("weld_vertices_by_distance", "handle", "threshold"), &AoiKernel::weld_vertices_by_distance);
	ClassDB::bind_method(D_METHOD("apply_sculpt_brush", "handle", "brush_mode", "local_hit", "local_normal", "local_delta", "radius", "strength"), &AoiKernel::apply_sculpt_brush);

	ClassDB::bind_method(D_METHOD("import_obj_text", "obj_text"), &AoiKernel::import_obj_text);
	ClassDB::bind_method(D_METHOD("export_obj_text", "handle"), &AoiKernel::export_obj_text);
	ClassDB::bind_method(D_METHOD("optimize_vertex_cache", "handle"), &AoiKernel::optimize_vertex_cache);
}

} // namespace godot
