#include "core/aoi_mesh_store.h"

namespace aoi {

namespace {

inline int64_t pack_handle(uint32_t index, uint32_t gen) {
	return static_cast<int64_t>((static_cast<uint64_t>(gen) << 32) | static_cast<uint64_t>(index));
}

inline void unpack_handle(int64_t handle, uint32_t& out_index, uint32_t& out_gen) {
	const uint64_t u = static_cast<uint64_t>(handle);
	out_index = static_cast<uint32_t>(u & 0xFFFFFFFFu);
	out_gen = static_cast<uint32_t>(u >> 32);
}

} // namespace

int64_t AoiMeshStore::create_mesh(
	const std::vector<glm::vec3>& pos,
	const std::vector<glm::vec2>& uv,
	const std::vector<std::vector<int32_t>>& polys
) {
	uint32_t idx = 0;
	if (!_free_indices.empty()) {
		idx = _free_indices.back();
		_free_indices.pop_back();
	} else {
		if (_slots.size() >= MAX_SLOTS) return 0;
		idx = static_cast<uint32_t>(_slots.size());
		_slots.emplace_back();
	}

	MeshSlot& slot = _slots[idx];
	slot.occupied = true;
	if (!slot.bvh) slot.bvh = std::make_unique<AoiBvh>();
	slot.mesh.build_from_polygons(pos, uv, polys);
	slot.bvh_dirty = true;
	return pack_handle(idx, slot.generation);
}

void AoiMeshStore::destroy_mesh(int64_t handle) {
	MeshSlot* slot = get_slot(handle);
	if (slot == nullptr) return;
	uint32_t idx = 0, gen = 0;
	unpack_handle(handle, idx, gen);
	slot->mesh.clear();
	slot->occupied = false;
	slot->generation++;
	if (slot->generation == 0) slot->generation = 1;
	slot->bvh_dirty = true;
	_free_indices.push_back(idx);
}

bool AoiMeshStore::is_valid(int64_t handle) const {
	return get_slot(handle) != nullptr;
}

MeshSlot* AoiMeshStore::get_slot(int64_t handle) {
	if (handle <= 0) return nullptr;
	uint32_t idx = 0, gen = 0;
	unpack_handle(handle, idx, gen);
	if (idx >= _slots.size()) return nullptr;
	MeshSlot& slot = _slots[idx];
	return (slot.occupied && slot.generation == gen) ? &slot : nullptr;
}

const MeshSlot* AoiMeshStore::get_slot(int64_t handle) const {
	if (handle <= 0) return nullptr;
	uint32_t idx = 0, gen = 0;
	unpack_handle(handle, idx, gen);
	if (idx >= _slots.size()) return nullptr;
	const MeshSlot& slot = _slots[idx];
	return (slot.occupied && slot.generation == gen) ? &slot : nullptr;
}

void AoiMeshStore::ensure_bvh(MeshSlot* slot) {
	if (slot != nullptr && slot->bvh_dirty && slot->bvh) {
		slot->bvh->rebuild(slot->mesh);
		slot->bvh_dirty = false;
	}
}

size_t AoiMeshStore::total_memory_bytes() const {
	size_t total = _slots.capacity() * sizeof(MeshSlot);
	for (const MeshSlot& slot : _slots) {
		if (slot.occupied) {
			total += slot.mesh.memory_bytes();
			if (slot.bvh) total += slot.bvh->memory_bytes();
		}
	}
	return total;
}

} // namespace aoi
