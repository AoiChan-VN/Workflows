#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "core/bmesh.h"

namespace tinybvh {
class BVH;
}

namespace studio {

struct RayHit {
	bool hit = false;
	float distance = -1.0f;
	int32_t face_index = -1;
	int32_t tri_index = -1;
};

class Bvh {
public:
	Bvh();
	~Bvh();

	void rebuild(const BMesh& mesh);
	RayHit raycast(const Vec3& origin, const Vec3& dir) const;
	std::vector<int32_t> query_vertices_in_radius(const BMesh& mesh, const Vec3& center, float radius) const;
	size_t memory_bytes() const;

private:
	std::unique_ptr<tinybvh::BVH> _bvh;
	std::vector<float> _tri_vec4;
	std::vector<int32_t> _tri_to_face;
	uint32_t _tri_count = 0;
};

} // namespace studio
