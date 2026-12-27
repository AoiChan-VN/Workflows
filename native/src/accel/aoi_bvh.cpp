#define TINYBVH_IMPLEMENTATION
#include "tiny_bvh.h"
#include "accel/aoi_bvh.h"

#include <glm/geometric.hpp>

namespace aoi {

AoiBvh::AoiBvh() : _bvh(std::make_unique<tinybvh::BVH>()) {}
AoiBvh::~AoiBvh() = default;

void AoiBvh::rebuild(const AoiBMesh& mesh) {
	mesh.extract_bvh_triangles(_tri_vec4, _tri_to_face);
	_tri_count = static_cast<uint32_t>(_tri_to_face.size());
	if (_tri_count > 0) {
		_bvh->Build(reinterpret_cast<const tinybvh::bvhvec4*>(_tri_vec4.data()), _tri_count);
	}
}

RayHitResult AoiBvh::raycast(const glm::vec3& origin, const glm::vec3& dir) const {
	RayHitResult out;
	if (_tri_count == 0) return out;
	const glm::vec3 nd = glm::normalize(dir);
	tinybvh::Ray ray(
		tinybvh::bvhvec3(origin.x, origin.y, origin.z),
		tinybvh::bvhvec3(nd.x, nd.y, nd.z)
	);
	_bvh->Intersect(ray);
	if (ray.hit.t < 1e29f && ray.hit.prim < _tri_count) {
		out.hit = true;
		out.distance = ray.hit.t;
		out.tri_index = static_cast<int32_t>(ray.hit.prim);
		out.face_index = _tri_to_face[ray.hit.prim];
	}
	return out;
}

std::vector<int32_t> AoiBvh::query_vertices_in_radius(const AoiBMesh& mesh, const glm::vec3& center, float radius) const {
	std::vector<int32_t> hits;
	const float r_sq = radius * radius;
	const int32_t count = static_cast<int32_t>(mesh.positions.size());
	for (int32_t i = 0; i < count; ++i) {
		const glm::vec3 d = mesh.positions[i] - center;
		if (glm::dot(d, d) <= r_sq) {
			hits.push_back(i);
		}
	}
	return hits;
}

size_t AoiBvh::memory_bytes() const {
	return _tri_vec4.capacity() * sizeof(float) + _tri_to_face.capacity() * sizeof(int32_t);
}

} // namespace aoi
