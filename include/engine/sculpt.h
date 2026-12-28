#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "engine/mesh.h"

namespace engine {

namespace sculpt {

enum class BrushMode : uint8_t {
	Grab = 0,
	Draw = 1,
	Clay = 2,
	Inflate = 3,
	Smooth = 4,
	Flatten = 5,
	Pinch = 6,
	Mask = 7
};

struct BrushParams {
	BrushMode mode = BrushMode::Draw;
	float radius = 0.4f;
	float strength = 0.5f;
	bool sym_x = false;
	bool sym_y = false;
	bool sym_z = false;
	bool invert = false;
};

struct VertexDelta {
	std::vector<uint32_t> indices;
	std::vector<Vec3> before;
	std::vector<Vec3> after;
	std::vector<float> mask_before;
	std::vector<float> mask_after;
};

struct HistoryEntry {
	bool is_topology = false;
	VertexDelta delta;
	Mesh topo_before;
	Mesh topo_after;
	size_t approx_bytes() const;
};

// Bounded C++ Undo/Redo stack (incremental vertex deltas for mobile RAM efficiency)
class HistoryStack {
public:
	explicit HistoryStack(size_t max_bytes = 128u * 1024u * 1024u);

	void clear();
	bool can_undo() const { return _cursor > 0u; }
	bool can_redo() const { return _cursor < _entries.size(); }
	size_t memory_bytes() const { return _used_bytes; }

	void begin_stroke(const Mesh& mesh);
	void record_touched(uint32_t vert_idx, const Mesh& mesh_before_edit);
	void end_stroke(const Mesh& mesh_after);

	void push_topology(const Mesh& before, const Mesh& after);

	bool undo(Mesh& mesh);
	bool redo(Mesh& mesh);

private:
	void push_entry(HistoryEntry entry);
	void trim_budget();

	size_t _max_bytes;
	size_t _used_bytes = 0u;
	size_t _cursor = 0u;
	std::vector<HistoryEntry> _entries;

	bool _in_stroke = false;
	std::unordered_map<uint32_t, size_t> _stroke_index_map;
	VertexDelta _active_delta;
};

bool apply_brush(
	Mesh& mesh,
	HistoryStack* history,
	const BrushParams& params,
	const Vec3& hit_pos,
	const Vec3& hit_normal,
	const Vec3& drag_delta
);

void clear_masks(Mesh& mesh);

} // namespace sculpt

} // namespace engine
