#pragma once

#include <cstdint>
#include <vector>
#include "engine/mesh.h"

namespace engine {

struct SolidBuffers {
	std::vector<Vec3> positions;
	std::vector<Vec3> normals;
	std::vector<Vec2> uvs;
	std::vector<uint32_t> indices;
};

struct RaycastMesh {
	TriMesh tri;
	std::vector<uint32_t> tri_to_face;
};

namespace modeling {

Mesh from_indexed_polygons(
	const std::vector<Vec3>& positions,
	const std::vector<Vec2>& uvs,
	const std::vector<uint32_t>& quad_indices,
	const std::vector<uint32_t>& tri_indices
);

SolidBuffers build_solid_buffers(const Mesh& mesh, bool smooth, float crease_deg);
std::vector<Vec3> build_wire_segments(const Mesh& mesh);
std::vector<Vec3> build_outline_normals(const Mesh& mesh);
RaycastMesh build_raycast_mesh(const Mesh& mesh);

bool extrude_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float distance);
bool subdivide_catmull_clark(Mesh& mesh, uint32_t levels);
uint32_t weld_vertices(Mesh& mesh, float threshold);

// brush_mode: 0=Grab, 1=Draw/Clay, 2=Inflate, 3=Smooth, 4=Flatten, 5=Pinch
bool apply_sculpt_brush(
	Mesh& mesh,
	int32_t brush_mode,
	const Vec3& hit_pos,
	const Vec3& hit_normal,
	const Vec3& drag_delta,
	float radius,
	float strength
);

} // namespace modeling

} // namespace engine
