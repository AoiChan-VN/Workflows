#include "core/aoi_sculpt.h"

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <vector>
#include <glm/geometric.hpp>

namespace aoi {

namespace {

inline float smooth_falloff(float dist, float radius) {
	const float t = std::clamp(dist / radius, 0.0f, 1.0f);
	return 0.5f + 0.5f * std::cos(3.14159265f * t);
}

} // namespace

bool AoiSculpt::apply_brush(
	AoiBMesh& mesh,
	int32_t brush_mode,
	const glm::vec3& local_hit,
	const glm::vec3& local_normal,
	const glm::vec3& local_delta,
	float radius,
	float strength
) {
	if (mesh.positions.empty() || radius <= 1e-5f) return false;
	const float r_sq = radius * radius;
	const int32_t v_count = static_cast<int32_t>(mesh.positions.size());

	std::vector<int32_t> affected;
	for (int32_t i = 0; i < v_count; ++i) {
		const glm::vec3 d = mesh.positions[i] - local_hit;
		if (glm::dot(d, d) <= r_sq) affected.push_back(i);
	}
	if (affected.empty()) return false;

	const SculptBrush mode = static_cast<SculptBrush>(brush_mode);
	std::vector<glm::vec3> next_pos = mesh.positions;
	std::vector<glm::vec3> vert_nrms;
	if (mode == SculptBrush::INFLATE) {
		vert_nrms = mesh.build_welded_outline_normals();
	}

	glm::vec3 plane_avg(0.0f);
	if (mode == SculptBrush::CLAY) {
		for (int32_t vi : affected) plane_avg += mesh.positions[vi];
		plane_avg /= static_cast<float>(affected.size());
	}

	for (int32_t vi : affected) {
		const glm::vec3& p = mesh.positions[vi];
		const float dist = glm::length(p - local_hit);
		const float w = smooth_falloff(dist, radius) * strength;

		switch (mode) {
			case SculptBrush::DRAW:
				next_pos[vi] = p + local_normal * w;
				break;
			case SculptBrush::CLAY: {
				const float signed_d = glm::dot(p - plane_avg, local_normal);
				const glm::vec3 projected = p - local_normal * (signed_d * 0.45f);
				next_pos[vi] = projected + local_normal * w;
				break;
			}
			case SculptBrush::SMOOTH: {
				std::unordered_set<int32_t> nbs;
				for (const BMFace& f : mesh.faces) {
					int32_t cur = f.half_edge;
					bool has_v = false;
					for (int32_t k = 0; k < f.vert_count && cur >= 0; ++k) {
						if (mesh.half_edges[cur].vert == vi) {
							has_v = true;
							break;
						}
						cur = mesh.half_edges[cur].next;
					}
					if (has_v) {
						const int32_t prev_he = mesh.half_edges[cur].prev;
						const int32_t next_he = mesh.half_edges[cur].next;
						if (prev_he >= 0) nbs.insert(mesh.half_edges[prev_he].vert);
						if (next_he >= 0) nbs.insert(mesh.half_edges[next_he].vert);
					}
				}
				if (!nbs.empty()) {
					glm::vec3 avg(0.0f);
					for (int32_t nb : nbs) avg += mesh.positions[nb];
					avg /= static_cast<float>(nbs.size());
					next_pos[vi] = glm::mix(p, avg, std::clamp(w * 2.5f, 0.0f, 0.85f));
				}
				break;
			}
			case SculptBrush::INFLATE:
				next_pos[vi] = p + vert_nrms[vi] * w;
				break;
			case SculptBrush::GRAB:
				next_pos[vi] = p + local_delta * smooth_falloff(dist, radius);
				break;
			case SculptBrush::PINCH:
				next_pos[vi] = glm::mix(p, local_hit, std::clamp(w, 0.0f, 0.5f));
				break;
		}
	}

	mesh.positions = std::move(next_pos);
	return true;
}

} // namespace aoi
