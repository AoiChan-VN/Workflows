#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include "core/math.h"

namespace studio {

struct BMVert {
	int32_t half_edge = -1;
	uint32_t flags = 0;
};

struct BMHalfEdge {
	int32_t vert = -1;
	int32_t edge = -1;
	int32_t face = -1;
	int32_t next = -1;
	int32_t prev = -1;
	int32_t twin = -1;
};

struct BMFace {
	int32_t half_edge = -1;
	int32_t vert_count = 0;
	uint32_t flags = 0;
};

struct RenderBuffers {
	std::vector<Vec3> vertices;
	std::vector<Vec3> normals;
	std::vector<Vec2> uvs;
	std::vector<int32_t> indices;
};

class BMesh {
public:
	std::vector<Vec3> positions;
	std::vector<Vec2> uvs;
	std::vector<BMVert> verts;
	std::vector<BMHalfEdge> half_edges;
	std::vector<BMFace> faces;
	int32_t edge_count = 0;

	void clear();
	void build_from_polygons(
		const std::vector<Vec3>& in_pos,
		const std::vector<Vec2>& in_uv,
		const std::vector<std::vector<int32_t>>& poly_faces
	);
	void rebuild_topology_from_faces(const std::vector<std::vector<int32_t>>& poly_faces);

	Vec3 compute_face_normal_cw(int32_t face_idx) const;
	Vec3 compute_face_weighted_cw(int32_t face_idx) const;
	std::vector<int32_t> get_face_verts(int32_t face_idx) const;

	RenderBuffers build_render_buffers(bool smooth, float crease_angle_deg) const;
	std::vector<Vec3> build_wire_segments() const;
	std::vector<Vec3> build_welded_outline_normals() const;
	void extract_bvh_triangles(std::vector<float>& out_vec4_tris, std::vector<int32_t>& out_face_map) const;
	int32_t triangle_count() const;
	size_t memory_bytes() const;
};

} // namespace studio
