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

// Core Blender-class Modeling Operators
bool extrude_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float distance);
bool inset_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float thickness, float depth = 0.0f);
bool bevel_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float width, uint32_t segments = 1u);
bool loop_cut(Mesh& mesh, uint32_t edge_v0, uint32_t edge_v1, uint32_t cuts = 1u);
bool bridge_edge_loops(Mesh& mesh, const std::vector<uint32_t>& loop_a, const std::vector<uint32_t>& loop_b, int32_t twist = 0);
bool subdivide_catmull_clark(Mesh& mesh, uint32_t levels);
uint32_t weld_vertices(Mesh& mesh, float threshold);

// axis_mask bitflags: 1=X, 2=Y, 4=Z
bool mirror_mesh(Mesh& mesh, uint32_t axis_mask, float merge_threshold = 1e-4f);
bool smooth_laplacian(Mesh& mesh, float factor = 0.5f, uint32_t iterations = 2u);
bool recalculate_normals_outside(Mesh& mesh);
bool flip_normals(Mesh& mesh);

// Watertight Surface-Nets all-quad voxel remesher
bool remesh_voxel(Mesh& mesh, float voxel_size);

// Automatic UV chart segmentation, parameterization & packing (xatlas)
bool unwrap_uv(Mesh& mesh);

} // namespace modeling

} // namespace engine
