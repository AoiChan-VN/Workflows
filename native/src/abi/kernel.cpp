#include "abi/kernel.h"
#include "abi/gdext.h"
#include "core/modeling.h"
#include "core/sculpt.h"
#include "io/mesh_io.h"

#include <string>
#include <vector>

namespace studio {

namespace {

GDExtensionObjectPtr create_kernel(void* /*p_class_userdata*/, GDExtensionBool /*p_notify_postinitialize*/) {
	auto* inst = new Kernel();
	return gdext::create_object(Kernel::PARENT_NAME, Kernel::CLASS_NAME, inst);
}

void free_kernel(void* /*p_class_userdata*/, GDExtensionClassInstancePtr p_instance) {
	delete static_cast<Kernel*>(p_instance);
}

inline Kernel* as_kernel(void* inst) {
	return static_cast<Kernel*>(inst);
}

void m_get_kernel_version(void* /*inst*/, const GDExtensionConstVariantPtr* /*args*/, GDExtensionInt /*argc*/, GDExtensionVariantPtr ret) {
	gdext::write_string(ret, "Kernel C++20 v1.0.0");
}

void m_get_memory_bytes(void* inst, const GDExtensionConstVariantPtr* /*args*/, GDExtensionInt /*argc*/, GDExtensionVariantPtr ret) {
	gdext::write_int(ret, static_cast<int64_t>(as_kernel(inst)->store.total_memory_bytes()));
}

void m_create_mesh(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 4) {
		gdext::write_int(ret, 0);
		return;
	}
	const std::vector<Vec3> pos = gdext::read_packed_vec3(args[0]);
	const std::vector<Vec2> uvs = gdext::read_packed_vec2(args[1]);
	const std::vector<int32_t> q_idx = gdext::read_packed_i32(args[2]);
	const std::vector<int32_t> t_idx = gdext::read_packed_i32(args[3]);

	std::vector<std::vector<int32_t>> polys;
	polys.reserve((q_idx.size() / 4) + (t_idx.size() / 3));
	for (size_t i = 0; i + 3 < q_idx.size(); i += 4) {
		polys.push_back({q_idx[i], q_idx[i + 1], q_idx[i + 2], q_idx[i + 3]});
	}
	for (size_t i = 0; i + 2 < t_idx.size(); i += 3) {
		polys.push_back({t_idx[i], t_idx[i + 1], t_idx[i + 2]});
	}
	gdext::write_int(ret, as_kernel(inst)->store.create_mesh(pos, uvs, polys));
}

void m_destroy_mesh(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr /*ret*/) {
	if (argc >= 1) as_kernel(inst)->store.destroy_mesh(gdext::read_int(args[0]));
}

void m_is_mesh_valid(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	gdext::write_bool(ret, argc >= 1 && as_kernel(inst)->store.is_valid(gdext::read_int(args[0])));
}

void m_build_solid_vertices(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 3) { gdext::write_packed_vec3(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_packed_vec3(ret, {}); return; }
	const RenderBuffers buf = slot->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2]));
	gdext::write_packed_vec3(ret, buf.vertices);
}

void m_build_solid_normals(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 3) { gdext::write_packed_vec3(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_packed_vec3(ret, {}); return; }
	const RenderBuffers buf = slot->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2]));
	gdext::write_packed_vec3(ret, buf.normals);
}

void m_build_solid_uvs(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 3) { gdext::write_packed_vec2(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_packed_vec2(ret, {}); return; }
	const RenderBuffers buf = slot->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2]));
	gdext::write_packed_vec2(ret, buf.uvs);
}

void m_build_solid_indices(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 3) { gdext::write_packed_i32(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_packed_i32(ret, {}); return; }
	const RenderBuffers buf = slot->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2]));
	gdext::write_packed_i32(ret, buf.indices);
}

void m_build_wire_segments(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 1) { gdext::write_packed_vec3(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	gdext::write_packed_vec3(ret, slot ? slot->mesh.build_wire_segments() : std::vector<Vec3>{});
}

void m_build_outline_normals(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 1) { gdext::write_packed_vec3(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	gdext::write_packed_vec3(ret, slot ? slot->mesh.build_welded_outline_normals() : std::vector<Vec3>{});
}

void m_get_topology_stats(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 1) { gdext::write_packed_i32(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_packed_i32(ret, {}); return; }
	gdext::write_packed_i32(ret, {
		static_cast<int32_t>(slot->mesh.verts.size()),
		slot->mesh.edge_count,
		static_cast<int32_t>(slot->mesh.faces.size()),
		slot->mesh.triangle_count()
	});
}

void m_rebuild_bvh(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr /*ret*/) {
	if (argc < 1) return;
	Kernel* k = as_kernel(inst);
	MeshSlot* slot = k->store.get_slot(gdext::read_int(args[0]));
	if (slot) {
		slot->bvh_dirty = true;
		k->store.ensure_bvh(slot);
	}
}

void m_raycast_mesh(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	std::vector<float> out = {0.0f, -1.0f, -1.0f};
	if (argc >= 3) {
		Kernel* k = as_kernel(inst);
		MeshSlot* slot = k->store.get_slot(gdext::read_int(args[0]));
		if (slot) {
			k->store.ensure_bvh(slot);
			const RayHit hit = slot->bvh->raycast(gdext::read_vec3(args[1]), gdext::read_vec3(args[2]));
			if (hit.hit) {
				out[0] = 1.0f;
				out[1] = hit.distance;
				out[2] = static_cast<float>(hit.face_index);
			}
		}
	}
	gdext::write_packed_f32(ret, out);
}

void m_query_vertices_in_radius(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 3) { gdext::write_packed_i32(ret, {}); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot || !slot->bvh) { gdext::write_packed_i32(ret, {}); return; }
	gdext::write_packed_i32(ret, slot->bvh->query_vertices_in_radius(slot->mesh, gdext::read_vec3(args[1]), gdext::read_float(args[2])));
}

void m_extrude_faces(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 3) { gdext::write_bool(ret, false); return; }
	MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_bool(ret, false); return; }
	const bool ok = Modeling::extrude_faces(slot->mesh, gdext::read_packed_i32(args[1]), gdext::read_float(args[2]));
	if (ok) slot->bvh_dirty = true;
	gdext::write_bool(ret, ok);
}

void m_inset_faces(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 4) { gdext::write_bool(ret, false); return; }
	MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_bool(ret, false); return; }
	const bool ok = Modeling::inset_faces(slot->mesh, gdext::read_packed_i32(args[1]), gdext::read_float(args[2]), gdext::read_float(args[3]));
	if (ok) slot->bvh_dirty = true;
	gdext::write_bool(ret, ok);
}

void m_subdivide_catmull_clark(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 2) { gdext::write_bool(ret, false); return; }
	MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_bool(ret, false); return; }
	const bool ok = Modeling::subdivide_catmull_clark(slot->mesh, static_cast<int32_t>(gdext::read_int(args[1])));
	if (ok) slot->bvh_dirty = true;
	gdext::write_bool(ret, ok);
}

void m_weld_vertices_by_distance(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 2) { gdext::write_int(ret, 0); return; }
	MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_int(ret, 0); return; }
	const int32_t removed = Modeling::weld_vertices_by_distance(slot->mesh, gdext::read_float(args[1]));
	if (removed > 0) slot->bvh_dirty = true;
	gdext::write_int(ret, removed);
}

void m_apply_sculpt_brush(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 7) { gdext::write_bool(ret, false); return; }
	MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_bool(ret, false); return; }
	const bool ok = Sculpt::apply_brush(
		slot->mesh,
		static_cast<int32_t>(gdext::read_int(args[1])),
		gdext::read_vec3(args[2]),
		gdext::read_vec3(args[3]),
		gdext::read_vec3(args[4]),
		gdext::read_float(args[5]),
		gdext::read_float(args[6])
	);
	if (ok) slot->bvh_dirty = true;
	gdext::write_bool(ret, ok);
}

void m_import_obj_text(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 1) { gdext::write_int(ret, 0); return; }
	BMesh temp;
	if (!MeshIO::parse_obj_from_memory(gdext::read_string(args[0]), temp)) {
		gdext::write_int(ret, 0);
		return;
	}
	std::vector<std::vector<int32_t>> polys;
	polys.reserve(temp.faces.size());
	for (size_t fi = 0; fi < temp.faces.size(); ++fi) {
		polys.push_back(temp.get_face_verts(static_cast<int32_t>(fi)));
	}
	gdext::write_int(ret, as_kernel(inst)->store.create_mesh(temp.positions, temp.uvs, polys));
}

void m_export_obj_text(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 1) { gdext::write_string(ret, ""); return; }
	const MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	gdext::write_string(ret, slot ? MeshIO::serialize_obj_to_memory(slot->mesh) : "");
}

void m_optimize_vertex_cache(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr ret) {
	if (argc < 1) { gdext::write_bool(ret, false); return; }
	MeshSlot* slot = as_kernel(inst)->store.get_slot(gdext::read_int(args[0]));
	if (!slot) { gdext::write_bool(ret, false); return; }
	const bool ok = MeshIO::optimize_mesh_topology(slot->mesh);
	if (ok) slot->bvh_dirty = true;
	gdext::write_bool(ret, ok);
}

} // namespace

void Kernel::register_to_engine() {
	gdext::register_class(CLASS_NAME, PARENT_NAME, create_kernel, free_kernel);

	gdext::bind_method(CLASS_NAME, "get_kernel_version", m_get_kernel_version, GDEXTENSION_VARIANT_TYPE_STRING, nullptr, 0);
	gdext::bind_method(CLASS_NAME, "get_memory_bytes", m_get_memory_bytes, GDEXTENSION_VARIANT_TYPE_INT, nullptr, 0);

	const gdext::ParamSpec p_create[] = {
		{"positions", GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY},
		{"uvs", GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY},
		{"quad_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
		{"tri_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
	};
	gdext::bind_method(CLASS_NAME, "create_mesh", m_create_mesh, GDEXTENSION_VARIANT_TYPE_INT, p_create, 4);

	const gdext::ParamSpec p_h[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}};
	gdext::bind_method(CLASS_NAME, "destroy_mesh", m_destroy_mesh, GDEXTENSION_VARIANT_TYPE_NIL, p_h, 1);
	gdext::bind_method(CLASS_NAME, "is_mesh_valid", m_is_mesh_valid, GDEXTENSION_VARIANT_TYPE_BOOL, p_h, 1);
	gdext::bind_method(CLASS_NAME, "build_wire_segments", m_build_wire_segments, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_h, 1);
	gdext::bind_method(CLASS_NAME, "build_outline_normals", m_build_outline_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_h, 1);
	gdext::bind_method(CLASS_NAME, "get_topology_stats", m_get_topology_stats, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_h, 1);
	gdext::bind_method(CLASS_NAME, "rebuild_bvh", m_rebuild_bvh, GDEXTENSION_VARIANT_TYPE_NIL, p_h, 1);
	gdext::bind_method(CLASS_NAME, "export_obj_text", m_export_obj_text, GDEXTENSION_VARIANT_TYPE_STRING, p_h, 1);
	gdext::bind_method(CLASS_NAME, "optimize_vertex_cache", m_optimize_vertex_cache, GDEXTENSION_VARIANT_TYPE_BOOL, p_h, 1);

	const gdext::ParamSpec p_render[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"smooth", GDEXTENSION_VARIANT_TYPE_BOOL},
		{"crease_angle_deg", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "build_solid_vertices", m_build_solid_vertices, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_render, 3);
	gdext::bind_method(CLASS_NAME, "build_solid_normals", m_build_solid_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_render, 3);
	gdext::bind_method(CLASS_NAME, "build_solid_uvs", m_build_solid_uvs, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, p_render, 3);
	gdext::bind_method(CLASS_NAME, "build_solid_indices", m_build_solid_indices, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_render, 3);

	const gdext::ParamSpec p_ray[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"local_origin", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"local_dir", GDEXTENSION_VARIANT_TYPE_VECTOR3},
	};
	gdext::bind_method(CLASS_NAME, "raycast_mesh", m_raycast_mesh, GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, p_ray, 3);

	const gdext::ParamSpec p_rad[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"local_center", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"radius", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "query_vertices_in_radius", m_query_vertices_in_radius, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_rad, 3);

	const gdext::ParamSpec p_ext[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
		{"distance", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "extrude_faces", m_extrude_faces, GDEXTENSION_VARIANT_TYPE_BOOL, p_ext, 3);

	const gdext::ParamSpec p_ins[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
		{"thickness", GDEXTENSION_VARIANT_TYPE_FLOAT},
		{"depth", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "inset_faces", m_inset_faces, GDEXTENSION_VARIANT_TYPE_BOOL, p_ins, 4);

	const gdext::ParamSpec p_sub[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"levels", GDEXTENSION_VARIANT_TYPE_INT},
	};
	gdext::bind_method(CLASS_NAME, "subdivide_catmull_clark", m_subdivide_catmull_clark, GDEXTENSION_VARIANT_TYPE_BOOL, p_sub, 2);

	const gdext::ParamSpec p_weld[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"threshold", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "weld_vertices_by_distance", m_weld_vertices_by_distance, GDEXTENSION_VARIANT_TYPE_INT, p_weld, 2);

	const gdext::ParamSpec p_sc[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"brush_mode", GDEXTENSION_VARIANT_TYPE_INT},
		{"local_hit", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"local_normal", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"local_delta", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"radius", GDEXTENSION_VARIANT_TYPE_FLOAT},
		{"strength", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "apply_sculpt_brush", m_apply_sculpt_brush, GDEXTENSION_VARIANT_TYPE_BOOL, p_sc, 7);

	const gdext::ParamSpec p_obj[] = {{"obj_text", GDEXTENSION_VARIANT_TYPE_STRING}};
	gdext::bind_method(CLASS_NAME, "import_obj_text", m_import_obj_text, GDEXTENSION_VARIANT_TYPE_INT, p_obj, 1);
}

} // namespace studio
