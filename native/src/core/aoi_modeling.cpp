#include "core/aoi_modeling.h"
#include "meshoptimizer.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <glm/geometric.hpp>

namespace aoi {

namespace {

inline uint64_t edge_key(int32_t a, int32_t b) {
	const uint32_t lo = static_cast<uint32_t>(std::min(a, b));
	const uint32_t hi = static_cast<uint32_t>(std::max(a, b));
	return (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
}

std::vector<std::vector<int32_t>> extract_all_polys(const AoiBMesh& mesh) {
	std::vector<std::vector<int32_t>> polys;
	polys.reserve(mesh.faces.size());
	for (size_t fi = 0; fi < mesh.faces.size(); ++fi) {
		polys.push_back(mesh.get_face_verts(static_cast<int32_t>(fi)));
	}
	return polys;
}

} // namespace

bool AoiModeling::extrude_faces(AoiBMesh& mesh, const std::vector<int32_t>& face_indices, float distance) {
	if (face_indices.empty() || mesh.faces.empty()) return false;
	std::unordered_set<int32_t> sel_faces;
	for (int32_t f : face_indices) {
		if (f >= 0 && f < static_cast<int32_t>(mesh.faces.size())) sel_faces.insert(f);
	}
	if (sel_faces.empty()) return false;

	glm::vec3 avg_normal(0.0f);
	std::unordered_set<int32_t> touched_verts;
	for (int32_t f : sel_faces) {
		avg_normal += mesh.compute_face_normal_cw(f);
		for (int32_t v : mesh.get_face_verts(f)) touched_verts.insert(v);
	}
	const float nlen = glm::dot(avg_normal, avg_normal);
	avg_normal = nlen > 1e-8f ? avg_normal / std::sqrt(nlen) : glm::vec3(0.0f, 1.0f, 0.0f);

	std::unordered_map<int32_t, int32_t> dup_vert;
	for (int32_t old_v : touched_verts) {
		const int32_t new_v = static_cast<int32_t>(mesh.positions.size());
		mesh.positions.push_back(mesh.positions[old_v] + avg_normal * distance);
		mesh.uvs.push_back(old_v < static_cast<int32_t>(mesh.uvs.size()) ? mesh.uvs[old_v] : glm::vec2(0.0f));
		dup_vert[old_v] = new_v;
	}

	std::vector<std::vector<int32_t>> new_polys = extract_all_polys(mesh);
	std::vector<std::pair<int32_t, int32_t>> boundary_edges;

	for (int32_t f : sel_faces) {
		const std::vector<int32_t> fv = new_polys[f];
		const size_t n = fv.size();
		for (size_t i = 0; i < n; ++i) {
			const int32_t a = fv[i];
			const int32_t b = fv[(i + 1) % n];
			// Check if edge belongs to another selected face
			bool shared_in_sel = false;
			int32_t cur_he = mesh.faces[f].half_edge;
			for (size_t k = 0; k < n && cur_he >= 0; ++k) {
				if (mesh.half_edges[cur_he].vert == a) {
					const int32_t twin = mesh.half_edges[cur_he].twin;
					if (twin >= 0 && sel_faces.count(mesh.half_edges[twin].face) > 0) {
						shared_in_sel = true;
					}
					break;
				}
				cur_he = mesh.half_edges[cur_he].next;
			}
			if (!shared_in_sel) {
				boundary_edges.emplace_back(a, b);
			}
		}
		for (size_t i = 0; i < n; ++i) {
			new_polys[f][i] = dup_vert[fv[i]];
		}
	}

	for (const auto& edge : boundary_edges) {
		const int32_t a = edge.first;
		const int32_t b = edge.second;
		const int32_t a2 = dup_vert[a];
		const int32_t b2 = dup_vert[b];
		new_polys.push_back({a, b, b2, a2});
	}

	mesh.rebuild_topology_from_faces(new_polys);
	return true;
}

bool AoiModeling::inset_faces(AoiBMesh& mesh, const std::vector<int32_t>& face_indices, float thickness, float depth) {
	if (face_indices.empty() || mesh.faces.empty()) return false;
	const float t = std::clamp(thickness, 0.01f, 0.95f);
	std::vector<std::vector<int32_t>> new_polys = extract_all_polys(mesh);
	bool changed = false;

	for (int32_t f : face_indices) {
		if (f < 0 || f >= static_cast<int32_t>(mesh.faces.size())) continue;
		const std::vector<int32_t> fv = mesh.get_face_verts(f);
		const size_t n = fv.size();
		if (n < 3) continue;

		glm::vec3 center(0.0f);
		for (int32_t vi : fv) center += mesh.positions[vi];
		center /= static_cast<float>(n);
		const glm::vec3 nrm = mesh.compute_face_normal_cw(f);

		std::vector<int32_t> inner(n);
		for (size_t i = 0; i < n; ++i) {
			const int32_t vi = fv[i];
			const int32_t ni = static_cast<int32_t>(mesh.positions.size());
			const glm::vec3 p = mesh.positions[vi] + (center - mesh.positions[vi]) * t + nrm * depth;
			mesh.positions.push_back(p);
			mesh.uvs.push_back(vi < static_cast<int32_t>(mesh.uvs.size()) ? mesh.uvs[vi] : glm::vec2(0.5f));
			inner[i] = ni;
		}
		new_polys[f] = inner;
		for (size_t i = 0; i < n; ++i) {
			const size_t next = (i + 1) % n;
			new_polys.push_back({fv[i], fv[next], inner[next], inner[i]});
		}
		changed = true;
	}

	if (changed) mesh.rebuild_topology_from_faces(new_polys);
	return changed;
}

bool AoiModeling::subdivide_catmull_clark(AoiBMesh& mesh, int32_t levels) {
	if (mesh.faces.empty() || levels <= 0) return false;
	const int32_t clamped_levels = std::clamp(levels, 1, 3);

	for (int32_t lvl = 0; lvl < clamped_levels; ++lvl) {
		const int32_t orig_v_count = static_cast<int32_t>(mesh.positions.size());
		const int32_t orig_f_count = static_cast<int32_t>(mesh.faces.size());

		std::vector<glm::vec3> new_pos = mesh.positions;
		std::vector<glm::vec2> new_uv = mesh.uvs;
		if (new_uv.size() != new_pos.size()) new_uv.assign(new_pos.size(), glm::vec2(0.0f));

		// 1. Face Points
		std::vector<int32_t> face_pt_idx(orig_f_count);
		for (int32_t fi = 0; fi < orig_f_count; ++fi) {
			const std::vector<int32_t> fv = mesh.get_face_verts(fi);
			glm::vec3 c(0.0f);
			glm::vec2 cuv(0.0f);
			for (int32_t vi : fv) {
				c += mesh.positions[vi];
				cuv += new_uv[vi];
			}
			const float inv = 1.0f / static_cast<float>(std::max<size_t>(1, fv.size()));
			face_pt_idx[fi] = static_cast<int32_t>(new_pos.size());
			new_pos.push_back(c * inv);
			new_uv.push_back(cuv * inv);
		}

		// 2. Edge Points & Adjacency
		struct EdgeAccum {
			int32_t v0 = -1, v1 = -1;
			int32_t f0 = -1, f1 = -1;
			int32_t edge_pt = -1;
		};
		std::unordered_map<uint64_t, EdgeAccum> edge_map;
		std::vector<std::vector<int32_t>> v_faces(orig_v_count);
		std::vector<std::vector<uint64_t>> v_edges(orig_v_count);

		for (int32_t fi = 0; fi < orig_f_count; ++fi) {
			const std::vector<int32_t> fv = mesh.get_face_verts(fi);
			const size_t n = fv.size();
			for (size_t i = 0; i < n; ++i) {
				const int32_t a = fv[i];
				const int32_t b = fv[(i + 1) % n];
				v_faces[a].push_back(fi);
				const uint64_t ek = edge_key(a, b);
				auto& ea = edge_map[ek];
				if (ea.v0 == -1) {
					ea.v0 = std::min(a, b);
					ea.v1 = std::max(a, b);
					ea.f0 = fi;
					v_edges[a].push_back(ek);
					v_edges[b].push_back(ek);
				} else if (ea.f1 == -1) {
					ea.f1 = fi;
				}
			}
		}

		for (auto& kv : edge_map) {
			EdgeAccum& ea = kv.second;
			glm::vec3 ep = (mesh.positions[ea.v0] + mesh.positions[ea.v1]) * 0.5f;
			if (ea.f0 >= 0 && ea.f1 >= 0) {
				ep = (mesh.positions[ea.v0] + mesh.positions[ea.v1] + new_pos[face_pt_idx[ea.f0]] + new_pos[face_pt_idx[ea.f1]]) * 0.25f;
			}
			ea.edge_pt = static_cast<int32_t>(new_pos.size());
			new_pos.push_back(ep);
			new_uv.push_back((new_uv[ea.v0] + new_uv[ea.v1]) * 0.5f);
		}

		// 3. Smooth Original Vertex Positions (Boundary-safe)
		for (int32_t vi = 0; vi < orig_v_count; ++vi) {
			const auto& adj_e = v_edges[vi];
			const auto& adj_f = v_faces[vi];
			if (adj_e.empty() || adj_f.empty()) continue;

			std::vector<int32_t> boundary_nb;
			for (uint64_t ek : adj_e) {
				const EdgeAccum& ea = edge_map[ek];
				if (ea.f1 == -1) {
					boundary_nb.push_back(ea.v0 == vi ? ea.v1 : ea.v0);
				}
			}

			if (!boundary_nb.empty()) {
				glm::vec3 sum_b = mesh.positions[vi] * 6.0f;
				float weight = 6.0f;
				for (int32_t nb : boundary_nb) {
					sum_b += mesh.positions[nb];
					weight += 1.0f;
				}
				new_pos[vi] = sum_b / weight;
			} else {
				const float n = static_cast<float>(adj_f.size());
				glm::vec3 f_avg(0.0f);
				for (int32_t fi : adj_f) f_avg += new_pos[face_pt_idx[fi]];
				f_avg /= n;

				glm::vec3 r_avg(0.0f);
				for (uint64_t ek : adj_e) {
					const EdgeAccum& ea = edge_map[ek];
					r_avg += (mesh.positions[ea.v0] + mesh.positions[ea.v1]) * 0.5f;
				}
				r_avg /= static_cast<float>(adj_e.size());
				new_pos[vi] = (f_avg + 2.0f * r_avg + (n - 3.0f) * mesh.positions[vi]) / n;
			}
		}

		// 4. Emit Quad Sub-Faces
		std::vector<std::vector<int32_t>> sub_polys;
		sub_polys.reserve(orig_f_count * 4);
		for (int32_t fi = 0; fi < orig_f_count; ++fi) {
			const std::vector<int32_t> fv = mesh.get_face_verts(fi);
			const size_t n = fv.size();
			const int32_t fp = face_pt_idx[fi];
			for (size_t i = 0; i < n; ++i) {
				const int32_t prev_v = fv[(i + n - 1) % n];
				const int32_t curr_v = fv[i];
				const int32_t next_v = fv[(i + 1) % n];
				const int32_t e_prev = edge_map[edge_key(prev_v, curr_v)].edge_pt;
				const int32_t e_next = edge_map[edge_key(curr_v, next_v)].edge_pt;
				sub_polys.push_back({curr_v, e_next, fp, e_prev});
			}
		}

		mesh.build_from_polygons(new_pos, new_uv, sub_polys);
	}
	return true;
}

int32_t AoiModeling::weld_vertices_by_distance(AoiBMesh& mesh, float threshold) {
	if (mesh.positions.empty()) return 0;
	const float cell = std::max(1e-5f, threshold);
	const int32_t old_count = static_cast<int32_t>(mesh.positions.size());

	struct QuantVert {
		int32_t qx, qy, qz;
	};
	std::vector<QuantVert> qverts(old_count);
	for (int32_t i = 0; i < old_count; ++i) {
		const glm::vec3& p = mesh.positions[i];
		qverts[i] = {
			static_cast<int32_t>(std::llround(p.x / cell)),
			static_cast<int32_t>(std::llround(p.y / cell)),
			static_cast<int32_t>(std::llround(p.z / cell))
		};
	}

	std::vector<unsigned int> remap(old_count);
	const size_t unique_count = meshopt_generateVertexRemap(remap.data(), nullptr, old_count, qverts.data(), old_count, sizeof(QuantVert));

	std::vector<glm::vec3> new_pos(unique_count);
	std::vector<glm::vec2> new_uv(unique_count);
	meshopt_remapVertexBuffer(new_pos.data(), mesh.positions.data(), old_count, sizeof(glm::vec3), remap.data());
	if (mesh.uvs.size() == static_cast<size_t>(old_count)) {
		meshopt_remapVertexBuffer(new_uv.data(), mesh.uvs.data(), old_count, sizeof(glm::vec2), remap.data());
	} else {
		new_uv.assign(unique_count, glm::vec2(0.0f));
	}

	std::vector<std::vector<int32_t>> welded_polys;
	for (size_t fi = 0; fi < mesh.faces.size(); ++fi) {
		const std::vector<int32_t> fv = mesh.get_face_verts(static_cast<int32_t>(fi));
		std::vector<int32_t> cleaned;
		cleaned.reserve(fv.size());
		for (int32_t vi : fv) {
			const int32_t mapped = static_cast<int32_t>(remap[vi]);
			if (cleaned.empty() || cleaned.back() != mapped) cleaned.push_back(mapped);
		}
		if (cleaned.size() >= 3 && cleaned.front() == cleaned.back()) cleaned.pop_back();
		if (cleaned.size() >= 3) welded_polys.push_back(std::move(cleaned));
	}

	mesh.build_from_polygons(new_pos, new_uv, welded_polys);
	return old_count - static_cast<int32_t>(unique_count);
}

} // namespace aoi
