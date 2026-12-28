#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "engine/math.h"

namespace engine {

struct SkinInfluence {
	uint32_t joints[4] = {0u, 0u, 0u, 0u};
	float weights[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	void normalize();
};

struct ShapeKey {
	std::string name;
	float weight = 0.0f;
	std::vector<Vec3> deltas;
};

struct TriMesh {
	std::vector<Vec3> positions;
	std::vector<Vec3> normals;
	std::vector<Vec2> uvs;
	std::vector<Vec4> colors;
	std::vector<Vec4> tangents;
	std::vector<SkinInfluence> influences;
	std::vector<uint32_t> indices;
};

struct Mesh {
	std::string name;
	int32_t material_index = -1;

	std::vector<Vec3> positions;
	std::vector<Vec3> normals;
	std::vector<Vec2> uvs;
	std::vector<Vec4> colors;
	std::vector<float> masks; // per-vertex sculpt lock mask [0..1]
	std::vector<SkinInfluence> influences;

	// Polygon storage (supports tris, quads, and arbitrary NGons)
	std::vector<uint32_t> face_indices;
	std::vector<uint32_t> face_offsets; // size = face_count + 1
	std::vector<ShapeKey> shape_keys;

	size_t vertex_count() const { return positions.size(); }
	size_t face_count() const { return face_offsets.empty() ? 0u : face_offsets.size() - 1u; }
	bool is_valid() const { return !positions.empty() && face_count() > 0u; }

	void clear();
	void add_face(const std::vector<uint32_t>& verts);
	void recompute_normals();
	TriMesh triangulate() const;

	// MeshOptimizer pipeline (Preserves attributes + skin influences)
	bool optimize();
	bool simplify(float target_ratio, float target_error = 0.02f);
	bool spatial_sort();

	static Mesh make_plane(float size = 2.0f);
	static Mesh make_cube(float size = 1.0f);
	static Mesh make_sphere(float radius = 0.5f, uint32_t segments = 16, uint32_t rings = 12);
};

} // namespace engine
