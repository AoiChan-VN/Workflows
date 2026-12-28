#include "engine/sculpt.h"

#include <algorithm>
#include <cmath>

namespace engine {

namespace sculpt {

size_t HistoryEntry::approx_bytes() const {
	if (is_topology) {
		return (topo_before.positions.size() + topo_after.positions.size()) * (sizeof(Vec3) * 2u + sizeof(Vec2))
			+ (topo_before.face_indices.size() + topo_after.face_indices.size()) * sizeof(uint32_t)
			+ 256u;
	}
	return delta.indices.size() * (sizeof(uint32_t) + sizeof(Vec3) * 2u + sizeof(float) * 2u) + 64u;
}

HistoryStack::HistoryStack(size_t max_bytes) : _max_bytes(std::max<size_t>(max_bytes, 1024u * 1024u)) {}

void HistoryStack::clear() {
	_entries.clear();
	_used_bytes = 0u;
	_cursor = 0u;
	_in_stroke = false;
	_stroke_index_map.clear();
	_active_delta = VertexDelta{};
}

void HistoryStack::trim_budget() {
	while (_used_bytes > _max_bytes && !_entries.empty() && _cursor > 1u) {
		_used_bytes -= _entries.front().approx_bytes();
		_entries.erase(_entries.begin());
		--_cursor;
	}
}

void HistoryStack::push_entry(HistoryEntry entry) {
	while (_entries.size() > _cursor) {
		_used_bytes -= _entries.back().approx_bytes();
		_entries.pop_back();
	}
	_used_bytes += entry.approx_bytes();
	_entries.push_back(std::move(entry));
	_cursor = _entries.size();
	trim_budget();
}

void HistoryStack::begin_stroke(const Mesh& mesh) {
	_in_stroke = !mesh.positions.empty();
	_stroke_index_map.clear();
	_active_delta = VertexDelta{};
}

void HistoryStack::record_touched(uint32_t vert_idx, const Mesh& mesh_before_edit) {
	if (!_in_stroke || vert_idx >= mesh_before_edit.positions.size()) return;
	if (_stroke_index_map.count(vert_idx)) return;
	const size_t slot = _active_delta.indices.size();
	_stroke_index_map[vert_idx] = slot;
	_active_delta.indices.push_back(vert_idx);
	_active_delta.before.push_back(mesh_before_edit.positions[vert_idx]);
	_active_delta.after.push_back(mesh_before_edit.positions[vert_idx]);
	const float m = (vert_idx < mesh_before_edit.masks.size()) ? mesh_before_edit.masks[vert_idx] : 0.0f;
	_active_delta.mask_before.push_back(m);
	_active_delta.mask_after.push_back(m);
}

void HistoryStack::end_stroke(const Mesh& mesh_after) {
	if (!_in_stroke) return;
	_in_stroke = false;
	if (_active_delta.indices.empty()) return;
	for (size_t i = 0; i < _active_delta.indices.size(); ++i) {
		const uint32_t vi = _active_delta.indices[i];
		if (vi < mesh_after.positions.size()) _active_delta.after[i] = mesh_after.positions[vi];
		if (vi < mesh_after.masks.size()) _active_delta.mask_after[i] = mesh_after.masks[vi];
	}
	HistoryEntry e;
	e.is_topology = false;
	e.delta = std::move(_active_delta);
	_stroke_index_map.clear();
	push_entry(std::move(e));
}

void HistoryStack::push_topology(const Mesh& before, const Mesh& after) {
	HistoryEntry e;
	e.is_topology = true;
	e.topo_before = before;
	e.topo_after = after;
	push_entry(std::move(e));
}

bool HistoryStack::undo(Mesh& mesh) {
	if (!can_undo()) return false;
	--_cursor;
	const HistoryEntry& e = _entries[_cursor];
	if (e.is_topology) {
		mesh = e.topo_before;
	} else {
		if (mesh.masks.size() < mesh.positions.size()) mesh.masks.resize(mesh.positions.size(), 0.0f);
		for (size_t i = 0; i < e.delta.indices.size(); ++i) {
			const uint32_t vi = e.delta.indices[i];
			if (vi < mesh.positions.size()) {
				mesh.positions[vi] = e.delta.before[i];
				mesh.masks[vi] = e.delta.mask_before[i];
			}
		}
		mesh.recompute_normals();
	}
	return true;
}

bool HistoryStack::redo(Mesh& mesh) {
	if (!can_redo()) return false;
	const HistoryEntry& e = _entries[_cursor];
	++_cursor;
	if (e.is_topology) {
		mesh = e.topo_after;
	} else {
		if (mesh.masks.size() < mesh.positions.size()) mesh.masks.resize(mesh.positions.size(), 0.0f);
		for (size_t i = 0; i < e.delta.indices.size(); ++i) {
			const uint32_t vi = e.delta.indices[i];
			if (vi < mesh.positions.size()) {
				mesh.positions[vi] = e.delta.after[i];
				mesh.masks[vi] = e.delta.mask_after[i];
			}
		}
		mesh.recompute_normals();
	}
	return true;
}

bool apply_brush(
	Mesh& mesh,
	HistoryStack* history,
	const BrushParams& params,
	const Vec3& hit_pos,
	const Vec3& hit_normal,
	const Vec3& drag_delta
) {
	const size_t vc = mesh.positions.size();
	if (vc == 0u || params.radius <= k_eps) return false;
	if (mesh.normals.size() != vc) mesh.recompute_normals();
	if (mesh.masks.size() != vc) mesh.masks.resize(vc, 0.0f);

	std::vector<std::vector<uint32_t>> adj;
	if (params.mode == BrushMode::Smooth) {
		adj.resize(vc);
		const size_t fc = mesh.face_count();
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t a = mesh.face_indices[k];
				const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
				if (a < vc && b < vc) { adj[a].push_back(b); adj[b].push_back(a); }
			}
		}
	}

	// Build active symmetry sign combinations (1 to 8 octants)
	struct SymPass { float sx, sy, sz; };
	std::vector<SymPass> passes;
	const float xs[2] = {1.0f, -1.0f};
	for (int ix = 0; ix < (params.sym_x ? 2 : 1); ++ix) {
		for (int iy = 0; iy < (params.sym_y ? 2 : 1); ++iy) {
			for (int iz = 0; iz < (params.sym_z ? 2 : 1); ++iz) {
				passes.push_back({xs[ix], xs[iy], xs[iz]});
			}
		}
	}

	if (history) history->begin_stroke(mesh);
	const float r_sq = params.radius * params.radius;
	const float sign = params.invert ? -1.0f : 1.0f;
	const Vec3 base_hn = normalize_safe(hit_normal);
	bool any_modified = false;

	for (const SymPass& sp : passes) {
		const Vec3 m_hit(hit_pos.x * sp.sx, hit_pos.y * sp.sy, hit_pos.z * sp.sz);
		const Vec3 m_nrm = normalize_safe(Vec3(base_hn.x * sp.sx, base_hn.y * sp.sy, base_hn.z * sp.sz));
		const Vec3 m_delta(drag_delta.x * sp.sx, drag_delta.y * sp.sy, drag_delta.z * sp.sz);
		const std::vector<Vec3> orig_pos = mesh.positions;

		// For Clay brush: compute average local height under brush
		Vec3 clay_plane = m_hit;
		if (params.mode == BrushMode::Clay) {
			Vec3 avg(0.0f, 0.0f, 0.0f);
			uint32_t cnt = 0u;
			for (size_t i = 0; i < vc; ++i) {
				if (length_sq(orig_pos[i] - m_hit) < r_sq) { avg += orig_pos[i]; ++cnt; }
			}
			if (cnt > 0u) clay_plane = avg * (1.0f / static_cast<float>(cnt));
		}

		for (size_t i = 0; i < vc; ++i) {
			const Vec3& p = orig_pos[i];
			const float d_sq = length_sq(p - m_hit);
			if (d_sq >= r_sq) continue;

			const float u = 1.0f - (d_sq / r_sq);
			const float w = u * u * params.strength;
			if (std::fabs(w) <= 1e-7f) continue;

			if (params.mode == BrushMode::Mask) {
				if (history) history->record_touched(static_cast<uint32_t>(i), mesh);
				mesh.masks[i] = clampf(mesh.masks[i] + sign * w, 0.0f, 1.0f);
				any_modified = true;
				continue;
			}

			const float eff_w = w * (1.0f - clampf(mesh.masks[i], 0.0f, 1.0f));
			if (eff_w <= 1e-7f) continue;

			if (history) history->record_touched(static_cast<uint32_t>(i), mesh);
			switch (params.mode) {
				case BrushMode::Grab:
					mesh.positions[i] = p + m_delta * eff_w;
					break;
				case BrushMode::Draw:
					mesh.positions[i] = p + m_nrm * (sign * eff_w * params.radius * 0.25f);
					break;
				case BrushMode::Clay: {
					const Vec3 target_plane = clay_plane + m_nrm * (sign * params.radius * 0.15f);
					const float dist = dot(target_plane - p, m_nrm);
					mesh.positions[i] = p + m_nrm * (dist * clampf(eff_w, 0.0f, 1.0f));
					break;
				}
				case BrushMode::Inflate:
					mesh.positions[i] = p + mesh.normals[i] * (sign * eff_w * params.radius * 0.25f);
					break;
				case BrushMode::Smooth:
					if (!adj[i].empty()) {
						Vec3 avg(0.0f, 0.0f, 0.0f);
						for (uint32_t nb : adj[i]) avg += orig_pos[nb];
						avg = avg * (1.0f / static_cast<float>(adj[i].size()));
						mesh.positions[i] = lerp(p, avg, clampf(eff_w, 0.0f, 1.0f));
					}
					break;
				case BrushMode::Flatten: {
					const float dist = dot(p - m_hit, m_nrm);
					mesh.positions[i] = p - m_nrm * (dist * clampf(eff_w, 0.0f, 1.0f));
					break;
				}
				case BrushMode::Pinch:
					mesh.positions[i] = lerp(p, m_hit, clampf(eff_w, 0.0f, 1.0f)) - m_nrm * (sign * eff_w * params.radius * 0.12f);
					break;
				case BrushMode::Mask:
					break;
			}
			any_modified = true;
		}
	}

	if (any_modified && params.mode != BrushMode::Mask) mesh.recompute_normals();
	if (history) history->end_stroke(mesh);
	return any_modified;
}

void clear_masks(Mesh& mesh) {
	mesh.masks.assign(mesh.positions.size(), 0.0f);
}

} // namespace sculpt

} // namespace engine
