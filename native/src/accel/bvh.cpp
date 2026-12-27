#define TINYBVH_IMPLEMENTATION
#include "tiny_bvh.h"
#include "accel/bvh.h"

namespace studio {

Bvh::Bvh() : _bvh(std::make_unique<tinybvh::BVH>()) {}
Bvh::~Bvh() = default;

void Bvh::rebuild(const BMesh& mesh) {
	mesh.extract_bvh_triangles(_tri_vec4, _tri_to_face);
	_tri_count = static_cast<uint32_t>(_tri_to_face.size());
	if (_tri_count > 0) {
		_bvh->Build(reinterpret_cast<const tinybvh::bvhvec4*>(_tri_vec4.data()), _tri_count);
	}
}

RayHit Bvh::raycast(const Vec3& origin, const Vec3& dir) const {
	RayHit out;
	if (_tri_count == 0) return out;
	const Vec3 nd = normalize_safe(dir, Vec3(0.0f, 0.0f, -1.0f));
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

std::vector<int32_t> Bvh::query_vertices_in_radius(const BMesh& mesh, const Vec3& center, float radius) const {
	std::vector<int32_t> hits;
	const float r_sq = radius * radius;
	const int32_t count = static_cast<int32_t>(mesh.positions.size());
	for (int32_t i = 0; i < count; ++i) {
		const Vec3 d = mesh.positions[i] - center;
		if (dot(d, d) <= r_sq) hits.push_back(i);
	}
	return hits;
}

size_t Bvh::memory_bytes() const {
	return _tri_vec4.capacity() * sizeof(float) + _tri_to_face.capacity() * sizeof(int32_t);
}

} // namespace studio
