#ifndef NO_THREADED_BUILDS
#define NO_THREADED_BUILDS
#endif
#ifndef NO_DOUBLE_PRECISION_SUPPORT
#define NO_DOUBLE_PRECISION_SUPPORT
#endif
#define TINYBVH_IMPLEMENTATION
#include "tiny_bvh.h"
#include "engine/accel.h"

namespace engine {

struct Accel::Impl {
	tinybvh::BVH tree;
	std::vector<float> tri_vec4;
	std::vector<Vec3> tri_normals;
	uint32_t tri_count = 0u;
};

Accel::Accel() : _impl(std::make_unique<Impl>()) {}
Accel::~Accel() = default;

void Accel::build(const TriMesh& mesh) {
	const uint32_t tc = static_cast<uint32_t>(mesh.indices.size() / 3u);
	_impl->tri_count = tc;
	_impl->tri_vec4.clear();
	_impl->tri_normals.clear();
	if (tc == 0u) return;

	_impl->tri_vec4.reserve(static_cast<size_t>(tc) * 12u);
	_impl->tri_normals.reserve(tc);
	for (uint32_t t = 0; t < tc; ++t) {
		const Vec3& a = mesh.positions[mesh.indices[t * 3u]];
		const Vec3& b = mesh.positions[mesh.indices[t * 3u + 1u]];
		const Vec3& c = mesh.positions[mesh.indices[t * 3u + 2u]];
		_impl->tri_vec4.push_back(a.x); _impl->tri_vec4.push_back(a.y); _impl->tri_vec4.push_back(a.z); _impl->tri_vec4.push_back(0.0f);
		_impl->tri_vec4.push_back(b.x); _impl->tri_vec4.push_back(b.y); _impl->tri_vec4.push_back(b.z); _impl->tri_vec4.push_back(0.0f);
		_impl->tri_vec4.push_back(c.x); _impl->tri_vec4.push_back(c.y); _impl->tri_vec4.push_back(c.z); _impl->tri_vec4.push_back(0.0f);
		_impl->tri_normals.push_back(normalize_safe(cross(b - a, c - a)));
	}
	_impl->tree.Build(reinterpret_cast<const tinybvh::bvhvec4*>(_impl->tri_vec4.data()), tc);
}

RayHit Accel::raycast(const Vec3& origin, const Vec3& dir) const {
	RayHit out;
	if (_impl->tri_count == 0u) return out;
	const Vec3 nd = normalize_safe(dir, Vec3(0.0f, 0.0f, -1.0f));
	tinybvh::Ray ray(
		tinybvh::bvhvec3(origin.x, origin.y, origin.z),
		tinybvh::bvhvec3(nd.x, nd.y, nd.z),
		BVH_FAR
	);
	_impl->tree.Intersect(ray);
	if (ray.hit.t < BVH_FAR && ray.hit.prim < _impl->tri_count) {
		out.hit = true;
		out.distance = ray.hit.t;
		out.tri_index = ray.hit.prim;
		out.point = origin + nd * ray.hit.t;
		out.normal = _impl->tri_normals[ray.hit.prim];
	}
	return out;
}

std::vector<uint32_t> Accel::query_radius(const TriMesh& mesh, const Vec3& center, float radius) const {
	std::vector<uint32_t> out;
	const float r_sq = radius * radius;
	for (uint32_t i = 0; i < static_cast<uint32_t>(mesh.positions.size()); ++i) {
		if (length_sq(mesh.positions[i] - center) <= r_sq) {
			out.push_back(i);
		}
	}
	return out;
}

uint32_t Accel::triangle_count() const {
	return _impl->tri_count;
}

} // namespace engine
