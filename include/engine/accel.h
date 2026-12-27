#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include "engine/mesh.h"

namespace engine {

struct RayHit {
	bool hit = false;
	float distance = -1.0f;
	uint32_t tri_index = 0u;
	Vec3 point;
	Vec3 normal;
};

class Accel {
public:
	Accel();
	~Accel();

	Accel(const Accel&) = delete;
	Accel& operator=(const Accel&) = delete;

	void build(const TriMesh& mesh);
	RayHit raycast(const Vec3& origin, const Vec3& dir) const;
	std::vector<uint32_t> query_radius(const TriMesh& mesh, const Vec3& center, float radius) const;
	uint32_t triangle_count() const;

private:
	struct Impl;
	std::unique_ptr<Impl> _impl;
};

} // namespace engine
