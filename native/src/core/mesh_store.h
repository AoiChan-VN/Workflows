#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "core/bmesh.h"
#include "accel/bvh.h"

namespace studio {

struct MeshSlot {
	uint32_t generation = 1;
	bool occupied = false;
	BMesh mesh;
	std::unique_ptr<Bvh> bvh;
	bool bvh_dirty = true;
};

class MeshStore {
public:
	static constexpr uint32_t MAX_SLOTS = 65536;

	int64_t create_mesh(
		const std::vector<Vec3>& pos,
		const std::vector<Vec2>& uv,
		const std::vector<std::vector<int32_t>>& polys
	);
	void destroy_mesh(int64_t handle);
	bool is_valid(int64_t handle) const;
	MeshSlot* get_slot(int64_t handle);
	const MeshSlot* get_slot(int64_t handle) const;
	void ensure_bvh(MeshSlot* slot);
	size_t total_memory_bytes() const;

private:
	std::vector<MeshSlot> _slots;
	std::vector<uint32_t> _free_indices;
};

} // namespace studio
