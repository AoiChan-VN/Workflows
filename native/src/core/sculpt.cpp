#include "core/sculpt.h"

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <vector>

namespace studio {

namespace {

inline float smooth_falloff(float dist, float radius) {
	const float t = std::clamp(dist / radius, 0.0f, 1.0f);
	return 0.5f + 0.5f * std::cos(PI_F * t);
}

} // namespace

bool Sculpt::apply_brush(
	BMesh& mesh,
	int32_t brush_mode,
	const Vec3& local_hit,
	const Vec3& local_normal,
	const Vec3& local_delta,
	float radius,
	float strength
) {
	if (mesh.positions.empty() || radius <= 1e-5f) return false;
	const float r_sq = radius * radius;
	const int32_t v_count = static_cast<int32_t>(mesh.positions.size());

	std::vector<int32_t> affected;
	for (int32_t i = 0; i < v_count; ++i) {
		const Vec3 d = mesh.positions[i] - local_hit;
		if (dot(d, d) <= r_sq) affected.push_back(i);
	}
	if (affected.empty()) return false;

	const SculptBrush mode = static_cast<SculptBrush>(brush_mode);
	std::vector<Vec3> next_pos = mesh.positions;
	std::vector<Vec3> vert_nrms;
	if (mode == SculptBrush::INFLATE) {
		vert_nrms = mesh.build_welded_outline_normals();
	}

	Vec3 plane_avg(0.0f);
	if (mode == SculptBrush::CLAY) {
		for (int32_t vi : affected) plane_avg += mesh.positions[vi];
		plane_avg /= static_cast<float>(affected.size());
	}

	std::vector<std::unordered_set<int32_t>> vert_neighbors;
	if (mode == SculptBrush::SMOOTH) {
		vert_neighbors.resize(v_count);
		for (const BMHalfEdge& he : mesh.half_edges) {
			if (he.next >= 0 && he.vert >= 0) {
				const int32_t nb = mesh.half_edges[he.next].vert;
				if (nb >= 0) {
					vert_neighbors[he.vert].insert(nb);
					vert_neighbors[nb].insert(he.vert);
				}
			}
		}
	}

	const Vec3 unit_nrm = normalize_safe(local_normal);
	for (int32_t vi : affected) {
		const Vec3& p = mesh.positions[vi];
		const float dist = length(p - local_hit);
		const float f = smooth_falloff(dist, radius);
		const float w = f * strength;

		switch (mode) {
			case SculptBrush::DRAW:
				next_pos[vi] = p + unit_nrm * w;
				break;
			case SculptBrush::CLAY: {
				const float signed_d = dot(p - plane_avg, unit_nrm);
				const Vec3 projected = p - unit_nrm * (signed_d * 0.45f);
				next_pos[vi] = projected + unit_nrm * w;
				break;
			}
			case SculptBrush::SMOOTH: {
				const auto& nbs = vert_neighbors[vi];
				if (!nbs.empty()) {
					Vec3 avg(0.0f);
					for (int32_t nb : nbs) avg += mesh.positions[nb];
					avg /= static_cast<float>(nbs.size());
					next_pos[vi] = lerp(p, avg, std::clamp(w * 2.5f, 0.0f, 0.85f));
				}
				break;
			}
			case SculptBrush::INFLATE:
				next_pos[vi] = p + vert_nrms[vi] * w;
				break;
			case SculptBrush::GRAB:
				next_pos[vi] = p + local_delta * f;
				break;
			case SculptBrush::PINCH:
				next_pos[vi] = lerp(p, local_hit, std::clamp(w, 0.0f, 0.5f));
				break;
		}
	}

	mesh.positions = std::move(next_pos);
	return true;
}

} // namespace studio
