#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <glm/vec3.hpp>
#include "core/aoi_bmesh.h"

namespace tinybvh {
class BVH;
}

namespace aoi {

struct RayHitResult {
	bool hit = false;
	float distance = -1.0f;
	int32_t face_index = -1;
	int32_t tri_index = -1;
};

class AoiBvh {
public:
	AoiBvh();
	~AoiBvh();

	void rebuild(const AoiBMesh& mesh);
	RayHitResult raycast(const glm::vec3& origin, const glm::vec3& dir) const;
	std::vector<int32_t> query_vertices_in_radius(const AoiBMesh& mesh, const glm::vec3& center, float radius) const;
	size_t memory_bytes() const;

private:
	std::unique_ptr<tinybvh::BVH> _bvh;
	std::vector<float> _tri_vec4;
	std::vector<int32_t> _tri_to_face;
	uint32_t _tri_count = 0;
};

} // namespace aoi
