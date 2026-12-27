#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include "core/aoi_mesh_store.h"

namespace godot {

class AoiKernel : public RefCounted {
	GDCLASS(AoiKernel, RefCounted)

public:
	AoiKernel() = default;
	~AoiKernel() override = default;

	String get_kernel_version() const;
	uint64_t get_memory_bytes() const;

	int64_t create_mesh(
		const PackedVector3Array& positions,
		const PackedVector2Array& uvs,
		const PackedInt32Array& quad_indices,
		const PackedInt32Array& tri_indices
	);
	void destroy_mesh(int64_t handle);
	bool is_mesh_valid(int64_t handle) const;

	PackedVector3Array build_solid_vertices(int64_t handle, bool smooth, float crease_angle_deg) const;
	PackedVector3Array build_solid_normals(int64_t handle, bool smooth, float crease_angle_deg) const;
	PackedVector2Array build_solid_uvs(int64_t handle, bool smooth, float crease_angle_deg) const;
	PackedInt32Array build_solid_indices(int64_t handle, bool smooth, float crease_angle_deg) const;
	PackedVector3Array build_wire_segments(int64_t handle) const;
	PackedVector3Array build_outline_normals(int64_t handle) const;
	PackedInt32Array get_topology_stats(int64_t handle) const;

	void rebuild_bvh(int64_t handle);
	PackedFloat32Array raycast_mesh(int64_t handle, const Vector3& local_origin, const Vector3& local_dir);
	PackedInt32Array query_vertices_in_radius(int64_t handle, const Vector3& local_center, float radius) const;

	bool extrude_faces(int64_t handle, const PackedInt32Array& face_indices, float distance);
	bool inset_faces(int64_t handle, const PackedInt32Array& face_indices, float thickness, float depth);
	bool subdivide_catmull_clark(int64_t handle, int32_t levels);
	int32_t weld_vertices_by_distance(int64_t handle, float threshold);

	bool apply_sculpt_brush(
		int64_t handle,
		int32_t brush_mode,
		const Vector3& local_hit,
		const Vector3& local_normal,
		const Vector3& local_delta,
		float radius,
		float strength
	);

	int64_t import_obj_text(const String& obj_text);
	String export_obj_text(int64_t handle) const;
	bool optimize_vertex_cache(int64_t handle);

protected:
	static void _bind_methods();

private:
	aoi::AoiMeshStore _store;
};

} // namespace godot
