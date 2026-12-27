#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include "core/aoi_bmesh.h"
#include "accel/aoi_bvh.h"

namespace aoi {

struct MeshSlot {
	uint32_t generation = 1;
	bool occupied = false;
	AoiBMesh mesh;
	std::unique_ptr<AoiBvh> bvh;
	bool bvh_dirty = true;
};

class AoiMeshStore {
public:
	static constexpr uint32_t MAX_SLOTS = 65536;

	int64_t create_mesh(
		const std::vector<glm::vec3>& pos,
		const std::vector<glm::vec2>& uv,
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

} // namespace aoi
