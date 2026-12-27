#include "abi/kernel.h"
#include "abi/gdext.h"
#include "core/modeling.h"
#include "core/sculpt.h"
#include "io/mesh_io.h"

#include <vector>

namespace studio {

namespace {

inline MeshStore* store_from(void* inst) {
	// First member of Kernel is MeshStore; route via explicit accessor friend? Better: helper struct via static_cast
	return reinterpret_cast<MeshStore*>(inst);
}

void m_version(void*, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r_ret) {
	gdext::write_string(r_ret, "Kernel C++20 v1.0.0");
}

void m_memory_bytes(void* inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r_ret) {
	gdext::write_int(r_ret, static_cast<int64_t>(store_from(inst)->total_memory_bytes()));
}

void m_create_mesh(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	if (argc < 4) { gdext::write_int(r_ret, 0); return; }
	const std::vector<Vec3> pos = gdext::read_packed_vec3(args[0]);
	const std::vector<Vec2> uvs = gdext::read_packed_vec2(args[1]);
	const std::vector<int32_t> quads = gdext::read_packed_i32(args[2]);
	const std::vector<int32_t> tris = gdext::read_packed_i32(args[3]);
	std::vector<std::vector<int32_t>> polys;
	polys.reserve((quads.size() / 4) + (tris.size() / 3));
	for (size_t i = 0; i + 3 < quads.size(); i += 4) polys.push_back({quads[i], quads[i + 1], quads[i + 2], quads[i + 3]});
	for (size_t i = 0; i + 2 < tris.size(); i += 3) polys.push_back({tris[i], tris[i + 1], tris[i + 2]});
	gdext::write_int(r_ret, store_from(inst)->create_mesh(pos, uvs, polys));
}

void m_destroy_mesh(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr) {
	if (argc >= 1) store_from(inst)->destroy_mesh(gdext::read_int(args[0]));
}

void m_is_valid(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	gdext::write_bool(r_ret, argc >= 1 && store_from(inst)->is_valid(gdext::read_int(args[0])));
}

void m_build_solid_vertices(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<Vec3> out;
	if (argc >= 3) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = s->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2])).vertices;
	}
	gdext::write_packed_vec3(r_ret, out);
}

void m_build_solid_normals(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<Vec3> out;
	if (argc >= 3) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = s->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2])).normals;
	}
	gdext::write_packed_vec3(r_ret, out);
}

void m_build_solid_uvs(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<Vec2> out;
	if (argc >= 3) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = s->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2])).uvs;
	}
	gdext::write_packed_vec2(r_ret, out);
}

void m_build_solid_indices(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<int32_t> out;
	if (argc >= 3) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = s->mesh.build_render_buffers(gdext::read_bool(args[1]), gdext::read_float(args[2])).indices;
	}
	gdext::write_packed_i32(r_ret, out);
}

void m_build_wire_segments(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<Vec3> out;
	if (argc >= 1) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = s->mesh.build_wire_segments();
	}
	gdext::write_packed_vec3(r_ret, out);
}

void m_build_outline_normals(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<Vec3> out;
	if (argc >= 1) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = s->mesh.build_welded_outline_normals();
	}
	gdext::write_packed_vec3(r_ret, out);
}

void m_stats(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<int32_t> out;
	if (argc >= 1) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			out = {
				static_cast<int32_t>(s->mesh.verts.size()),
				s->mesh.edge_count,
				static_cast<int32_t>(s->mesh.faces.size()),
				s->mesh.triangle_count()
			};
		}
	}
	gdext::write_packed_i32(r_ret, out);
}

void m_raycast(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::vector<float> out = {0.0f, -1.0f, -1.0f};
	if (argc >= 3) {
		MeshStore* st = store_from(inst);
		MeshSlot* s = st->get_slot(gdext::read_int(args[0]));
		if (s && s->bvh) {
			st->ensure_bvh(s);
			const RayHit hit = s->bvh->raycast(gdext::read_vec3(args[1]), gdext::read_vec3(args[2]));
			if (hit.hit) {
				out = {1.0f, hit.distance, static_cast<float>(hit.face_index)};
			}
		}
	}
	gdext::write_packed_f32(r_ret, out);
}

void m_extrude(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	bool ok = false;
	if (argc >= 3) {
		MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			ok = Modeling::extrude_faces(s->mesh, gdext::read_packed_i32(args[1]), gdext::read_float(args[2]));
			if (ok) s->bvh_dirty = true;
		}
	}
	gdext::write_bool(r_ret, ok);
}

void m_inset(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	bool ok = false;
	if (argc >= 4) {
		MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			ok = Modeling::inset_faces(s->mesh, gdext::read_packed_i32(args[1]), gdext::read_float(args[2]), gdext::read_float(args[3]));
			if (ok) s->bvh_dirty = true;
		}
	}
	gdext::write_bool(r_ret, ok);
}

void m_subdivide(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	bool ok = false;
	if (argc >= 2) {
		MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			ok = Modeling::subdivide_catmull_clark(s->mesh, static_cast<int32_t>(gdext::read_int(args[1])));
			if (ok) s->bvh_dirty = true;
		}
	}
	gdext::write_bool(r_ret, ok);
}

void m_weld(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	int32_t removed = 0;
	if (argc >= 2) {
		MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			removed = Modeling::weld_vertices_by_distance(s->mesh, gdext::read_float(args[1]));
			if (removed > 0) s->bvh_dirty = true;
		}
	}
	gdext::write_int(r_ret, removed);
}

void m_sculpt(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	bool ok = false;
	if (argc >= 7) {
		MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			ok = Sculpt::apply_brush(
				s->mesh,
				static_cast<int32_t>(gdext::read_int(args[1])),
				gdext::read_vec3(args[2]),
				gdext::read_vec3(args[3]),
				gdext::read_vec3(args[4]),
				gdext::read_float(args[5]),
				gdext::read_float(args[6])
			);
			if (ok) s->bvh_dirty = true;
		}
	}
	gdext::write_bool(r_ret, ok);
}

void m_import_obj(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	int64_t handle = 0;
	if (argc >= 1) {
		BMesh temp;
		if (MeshIO::parse_obj(gdext::read_string(args[0]), temp)) {
			std::vector<std::vector<int32_t>> polys;
			polys.reserve(temp.faces.size());
			for (size_t fi = 0; fi < temp.faces.size(); ++fi) polys.push_back(temp.get_face_verts(static_cast<int32_t>(fi)));
			handle = store_from(inst)->create_mesh(temp.positions, temp.uvs, polys);
		}
	}
	gdext::write_int(r_ret, handle);
}

void m_export_obj(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	std::string out;
	if (argc >= 1) {
		const MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) out = MeshIO::serialize_obj(s->mesh);
	}
	gdext::write_string(r_ret, out);
}

void m_optimize(void* inst, const GDExtensionConstVariantPtr* args, GDExtensionInt argc, GDExtensionVariantPtr r_ret) {
	bool ok = false;
	if (argc >= 1) {
		MeshSlot* s = store_from(inst)->get_slot(gdext::read_int(args[0]));
		if (s) {
			ok = MeshIO::optimize_cache(s->mesh);
			if (ok) s->bvh_dirty = true;
		}
	}
	gdext::write_bool(r_ret, ok);
}

} // namespace

GDExtensionObjectPtr Kernel::create_instance(void*, GDExtensionBool) {
	Kernel* inst = new Kernel();
	return gdext::create_object("RefCounted", CLASS_NAME, inst);
}

void Kernel::free_instance(void*, GDExtensionClassInstancePtr instance) {
	delete static_cast<Kernel*>(instance);
}

void Kernel::register_class_and_methods() {
	gdext::register_class(CLASS_NAME, "RefCounted", &Kernel::create_instance, &Kernel::free_instance);

	gdext::bind_method(CLASS_NAME, "get_kernel_version", m_version, GDEXTENSION_VARIANT_TYPE_STRING, nullptr, 0);
	gdext::bind_method(CLASS_NAME, "get_memory_bytes", m_memory_bytes, GDEXTENSION_VARIANT_TYPE_INT, nullptr, 0);

	const gdext::ParamSpec p_create[] = {
		{"positions", GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY},
		{"uvs", GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY},
		{"quad_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
		{"tri_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
	};
	gdext::bind_method(CLASS_NAME, "create_mesh", m_create_mesh, GDEXTENSION_VARIANT_TYPE_INT, p_create, 4);

	const gdext::ParamSpec p_h[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}};
	gdext::bind_method(CLASS_NAME, "destroy_mesh", m_destroy_mesh, GDEXTENSION_VARIANT_TYPE_NIL, p_h, 1);
	gdext::bind_method(CLASS_NAME, "is_mesh_valid", m_is_valid, GDEXTENSION_VARIANT_TYPE_BOOL, p_h, 1);
	gdext::bind_method(CLASS_NAME, "build_wire_segments", m_build_wire_segments, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_h, 1);
	gdext::bind_method(CLASS_NAME, "build_outline_normals", m_build_outline_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_h, 1);
	gdext::bind_method(CLASS_NAME, "get_topology_stats", m_stats, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_h, 1);
	gdext::bind_method(CLASS_NAME, "export_obj_text", m_export_obj, GDEXTENSION_VARIANT_TYPE_STRING, p_h, 1);
	gdext::bind_method(CLASS_NAME, "optimize_vertex_cache", m_optimize, GDEXTENSION_VARIANT_TYPE_BOOL, p_h, 1);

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
	gdext::bind_method(CLASS_NAME, "raycast_mesh", m_raycast, GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, p_ray, 3);

	const gdext::ParamSpec p_extrude[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
		{"distance", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "extrude_faces", m_extrude, GDEXTENSION_VARIANT_TYPE_BOOL, p_extrude, 3);

	const gdext::ParamSpec p_inset[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY},
		{"thickness", GDEXTENSION_VARIANT_TYPE_FLOAT},
		{"depth", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "inset_faces", m_inset, GDEXTENSION_VARIANT_TYPE_BOOL, p_inset, 4);

	const gdext::ParamSpec p_subdiv[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"levels", GDEXTENSION_VARIANT_TYPE_INT},
	};
	gdext::bind_method(CLASS_NAME, "subdivide_catmull_clark", m_subdivide, GDEXTENSION_VARIANT_TYPE_BOOL, p_subdiv, 2);

	const gdext::ParamSpec p_weld[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"threshold", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "weld_vertices_by_distance", m_weld, GDEXTENSION_VARIANT_TYPE_INT, p_weld, 2);

	const gdext::ParamSpec p_sculpt[] = {
		{"handle", GDEXTENSION_VARIANT_TYPE_INT},
		{"brush_mode", GDEXTENSION_VARIANT_TYPE_INT},
		{"local_hit", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"local_normal", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"local_delta", GDEXTENSION_VARIANT_TYPE_VECTOR3},
		{"radius", GDEXTENSION_VARIANT_TYPE_FLOAT},
		{"strength", GDEXTENSION_VARIANT_TYPE_FLOAT},
	};
	gdext::bind_method(CLASS_NAME, "apply_sculpt_brush", m_sculpt, GDEXTENSION_VARIANT_TYPE_BOOL, p_sculpt, 7);

	const gdext::ParamSpec p_obj[] = {{"obj_text", GDEXTENSION_VARIANT_TYPE_STRING}};
	gdext::bind_method(CLASS_NAME, "import_obj_text", m_import_obj, GDEXTENSION_VARIANT_TYPE_INT, p_obj, 1);
}

} // namespace studio
