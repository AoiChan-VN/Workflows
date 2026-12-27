#include "engine/modeling.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace engine {

namespace modeling {

namespace {

uint64_t edge_key(uint32_t a, uint32_t b) {
	const uint32_t lo = std::min(a, b);
	const uint32_t hi = std::max(a, b);
	return (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
}

uint64_t dir_edge_key(uint32_t a, uint32_t b) {
	return (static_cast<uint64_t>(a) << 32) | static_cast<uint64_t>(b);
}

Vec3 compute_face_normal(const Mesh& mesh, size_t fi) {
	const uint32_t start = mesh.face_offsets[fi];
	const uint32_t end = mesh.face_offsets[fi + 1u];
	if (end < start + 3u) return Vec3(0.0f, 1.0f, 0.0f);
	Vec3 sum(0.0f, 0.0f, 0.0f);
	const uint32_t i0 = mesh.face_indices[start];
	for (uint32_t k = start + 1u; k + 1u < end; ++k) {
		const uint32_t i1 = mesh.face_indices[k];
		const uint32_t i2 = mesh.face_indices[k + 1u];
		sum += cross(mesh.positions[i1] - mesh.positions[i0], mesh.positions[i2] - mesh.positions[i0]);
	}
	return normalize_safe(sum, Vec3(0.0f, 1.0f, 0.0f));
}

struct CellKey {
	int64_t x = 0, y = 0, z = 0;
	bool operator==(const CellKey& o) const { return x == o.x && y == o.y && z == o.z; }
};

struct CellHash {
	size_t operator()(const CellKey& c) const {
		size_t h = static_cast<size_t>(c.x) * 73856093u;
		h ^= static_cast<size_t>(c.y) * 19349663u;
		h ^= static_cast<size_t>(c.z) * 83492791u;
		return h;
	}
};

} // namespace

Mesh from_indexed_polygons(
	const std::vector<Vec3>& positions,
	const std::vector<Vec2>& uvs,
	const std::vector<uint32_t>& quad_indices,
	const std::vector<uint32_t>& tri_indices
) {
	Mesh m;
	m.name = "Model";
	m.positions = positions;
	m.uvs = uvs;
	if (m.uvs.size() != m.positions.size()) {
		m.uvs.resize(m.positions.size(), Vec2(0.0f, 0.0f));
	}
	m.colors.assign(m.positions.size(), Vec4(1.0f, 1.0f, 1.0f, 1.0f));
	const uint32_t vc = static_cast<uint32_t>(m.positions.size());

	for (size_t i = 0; i + 3u < quad_indices.size(); i += 4u) {
		const uint32_t a = quad_indices[i], b = quad_indices[i + 1u], c = quad_indices[i + 2u], d = quad_indices[i + 3u];
		if (a < vc && b < vc && c < vc && d < vc) m.add_face({a, b, c, d});
	}
	for (size_t i = 0; i + 2u < tri_indices.size(); i += 3u) {
		const uint32_t a = tri_indices[i], b = tri_indices[i + 1u], c = tri_indices[i + 2u];
		if (a < vc && b < vc && c < vc) m.add_face({a, b, c});
	}
	m.recompute_normals();
	return m;
}

SolidBuffers build_solid_buffers(const Mesh& mesh, bool smooth, float crease_deg) {
	SolidBuffers out;
	const size_t fc = mesh.face_count();
	const size_t vc = mesh.positions.size();
	if (fc == 0u || vc == 0u) return out;

	const bool has_uv = (mesh.uvs.size() == vc);
	std::vector<Vec3> face_normals(fc);
	std::vector<std::vector<uint32_t>> vert_faces(vc);
	for (size_t fi = 0; fi < fc; ++fi) {
		face_normals[fi] = compute_face_normal(mesh, fi);
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t vi = mesh.face_indices[k];
			if (vi < vc) vert_faces[vi].push_back(static_cast<uint32_t>(fi));
		}
	}

	const float cos_thresh = std::cos(clampf(crease_deg, 0.0f, 180.0f) * (k_pi / 180.0f));
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		if (e < s + 3u) continue;
		const uint32_t base = static_cast<uint32_t>(out.positions.size());
		const uint32_t count = e - s;
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t vi = mesh.face_indices[k];
			out.positions.push_back(mesh.positions[vi]);
			out.uvs.push_back(has_uv ? mesh.uvs[vi] : Vec2(0.0f, 0.0f));
			if (!smooth) {
				out.normals.push_back(face_normals[fi]);
			} else {
				Vec3 n_sum(0.0f, 0.0f, 0.0f);
				for (uint32_t ofi : vert_faces[vi]) {
					if (dot(face_normals[fi], face_normals[ofi]) >= cos_thresh) {
						n_sum += face_normals[ofi];
					}
				}
				out.normals.push_back(normalize_safe(n_sum, face_normals[fi]));
			}
		}
		for (uint32_t k = 1u; k + 1u < count; ++k) {
			out.indices.push_back(base);
			out.indices.push_back(base + k);
			out.indices.push_back(base + k + 1u);
		}
	}
	return out;
}

std::vector<Vec3> build_wire_segments(const Mesh& mesh) {
	std::vector<Vec3> segs;
	const size_t fc = mesh.face_count();
	const size_t vc = mesh.positions.size();
	std::unordered_set<uint64_t> seen;
	seen.reserve(fc * 4u);
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		if (e < s + 2u) continue;
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t a = mesh.face_indices[k];
			const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
			if (a >= vc || b >= vc || a == b) continue;
			if (seen.insert(edge_key(a, b)).second) {
				segs.push_back(mesh.positions[a]);
				segs.push_back(mesh.positions[b]);
			}
		}
	}
	return segs;
}

std::vector<Vec3> build_outline_normals(const Mesh& mesh) {
	const size_t vc = mesh.positions.size();
	const size_t fc = mesh.face_count();
	std::vector<Vec3> out(vc, Vec3(0.0f, 0.0f, 0.0f));
	for (size_t fi = 0; fi < fc; ++fi) {
		const Vec3 fn = compute_face_normal(mesh, fi);
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t vi = mesh.face_indices[k];
			if (vi < vc) out[vi] += fn;
		}
	}
	for (Vec3& n : out) n = normalize_safe(n);
	return out;
}

RaycastMesh build_raycast_mesh(const Mesh& mesh) {
	RaycastMesh rm;
	rm.tri.positions = mesh.positions;
	const size_t fc = mesh.face_count();
	const size_t vc = mesh.positions.size();
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		if (e < s + 3u) continue;
		const uint32_t i0 = mesh.face_indices[s];
		if (i0 >= vc) continue;
		for (uint32_t k = s + 1u; k + 1u < e; ++k) {
			const uint32_t i1 = mesh.face_indices[k];
			const uint32_t i2 = mesh.face_indices[k + 1u];
			if (i1 >= vc || i2 >= vc) continue;
			rm.tri.indices.push_back(i0);
			rm.tri.indices.push_back(i1);
			rm.tri.indices.push_back(i2);
			rm.tri_to_face.push_back(static_cast<uint32_t>(fi));
		}
	}
	return rm;
}

bool extrude_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float distance) {
	const size_t fc = mesh.face_count();
	if (fc == 0u || face_indices.empty()) return false;

	std::vector<uint8_t> selected(fc, 0u);
	size_t sel_count = 0u;
	Vec3 avg_n(0.0f, 0.0f, 0.0f);
	for (int32_t raw : face_indices) {
		if (raw >= 0 && static_cast<size_t>(raw) < fc && !selected[raw]) {
			selected[raw] = 1u;
			avg_n += compute_face_normal(mesh, static_cast<size_t>(raw));
			++sel_count;
		}
	}
	if (sel_count == 0u) return false;
	avg_n = normalize_safe(avg_n);

	std::unordered_set<uint64_t> sel_dir_edges;
	std::unordered_map<uint32_t, uint32_t> remap;
	const bool has_uv = (mesh.uvs.size() == mesh.positions.size());
	const bool has_col = (mesh.colors.size() == mesh.positions.size());

	for (size_t fi = 0; fi < fc; ++fi) {
		if (!selected[fi]) continue;
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t a = mesh.face_indices[k];
			const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
			sel_dir_edges.insert(dir_edge_key(a, b));
			if (!remap.count(a)) {
				const uint32_t nv = static_cast<uint32_t>(mesh.positions.size());
				mesh.positions.push_back(mesh.positions[a] + avg_n * distance);
				if (has_uv) mesh.uvs.push_back(mesh.uvs[a]);
				if (has_col) mesh.colors.push_back(mesh.colors[a]);
				remap[a] = nv;
			}
		}
	}

	std::vector<std::vector<uint32_t>> walls;
	for (size_t fi = 0; fi < fc; ++fi) {
		if (!selected[fi]) continue;
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t a = mesh.face_indices[k];
			const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
			if (!sel_dir_edges.count(dir_edge_key(b, a))) {
				walls.push_back({a, b, remap[b], remap[a]});
			}
		}
	}

	for (size_t fi = 0; fi < fc; ++fi) {
		if (!selected[fi]) continue;
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			mesh.face_indices[k] = remap[mesh.face_indices[k]];
		}
	}

	for (const auto& w : walls) mesh.add_face(w);
	mesh.recompute_normals();
	return true;
}

bool subdivide_catmull_clark(Mesh& mesh, uint32_t levels) {
	if (!mesh.is_valid() || levels == 0u) return false;
	const uint32_t steps = std::min(levels, 3u);

	for (uint32_t lv = 0; lv < steps; ++lv) {
		const size_t vc = mesh.positions.size();
		const size_t fc = mesh.face_count();
		if (vc == 0u || fc == 0u) return false;
		const bool has_uv = (mesh.uvs.size() == vc);

		// 1. Face points
		std::vector<Vec3> face_pos(fc, Vec3(0.0f, 0.0f, 0.0f));
		std::vector<Vec2> face_uv(fc, Vec2(0.0f, 0.0f));
		std::vector<uint32_t> face_pt_idx(fc, 0u);
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			const float inv = 1.0f / static_cast<float>(std::max<uint32_t>(1u, e - s));
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t vi = mesh.face_indices[k];
				face_pos[fi] += mesh.positions[vi];
				if (has_uv) face_uv[fi] = face_uv[fi] + mesh.uvs[vi];
			}
			face_pos[fi] = face_pos[fi] * inv;
			face_uv[fi] = face_uv[fi] * inv;
		}

		// 2. Edge adjacency
		struct EdgeInfo {
			uint32_t a = 0u, b = 0u;
			uint32_t pt_idx = 0u;
			std::vector<uint32_t> faces;
		};
		std::unordered_map<uint64_t, EdgeInfo> edges;
		edges.reserve(fc * 4u);
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t a = mesh.face_indices[k];
				const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
				auto& ei = edges[edge_key(a, b)];
				ei.a = std::min(a, b);
				ei.b = std::max(a, b);
				ei.faces.push_back(static_cast<uint32_t>(fi));
			}
		}

		// 3. New vertex buffer layout: [updated original verts] + [face points] + [edge points]
		std::vector<Vec3> new_pos(vc);
		std::vector<Vec2> new_uv(vc, Vec2(0.0f, 0.0f));
		if (has_uv) new_uv = mesh.uvs;

		std::vector<Vec3> sum_fp(vc, Vec3(0.0f, 0.0f, 0.0f));
		std::vector<uint32_t> cnt_fp(vc, 0u);
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t vi = mesh.face_indices[k];
				sum_fp[vi] += face_pos[fi];
				++cnt_fp[vi];
			}
		}

		std::vector<Vec3> sum_mid(vc, Vec3(0.0f, 0.0f, 0.0f));
		std::vector<uint32_t> cnt_e(vc, 0u);
		std::vector<Vec3> sum_bd(vc, Vec3(0.0f, 0.0f, 0.0f));
		std::vector<uint32_t> cnt_bd(vc, 0u);

		for (auto& kv : edges) {
			const EdgeInfo& ei = kv.second;
			const Vec3 mid = (mesh.positions[ei.a] + mesh.positions[ei.b]) * 0.5f;
			sum_mid[ei.a] += mid; ++cnt_e[ei.a];
			sum_mid[ei.b] += mid; ++cnt_e[ei.b];
			if (ei.faces.size() == 1u) {
				sum_bd[ei.a] += mid; ++cnt_bd[ei.a];
				sum_bd[ei.b] += mid; ++cnt_bd[ei.b];
			}
		}

		for (size_t vi = 0; vi < vc; ++vi) {
			if (cnt_bd[vi] > 0u) {
				const Vec3 avg_bd = sum_bd[vi] * (1.0f / static_cast<float>(cnt_bd[vi]));
				new_pos[vi] = mesh.positions[vi] * 0.5f + avg_bd * 0.5f;
			} else if (cnt_fp[vi] >= 3u && cnt_e[vi] == cnt_fp[vi]) {
				const float n = static_cast<float>(cnt_fp[vi]);
				const Vec3 f = sum_fp[vi] * (1.0f / n);
				const Vec3 r = sum_mid[vi] * (1.0f / n);
				new_pos[vi] = (f + r * 2.0f + mesh.positions[vi] * (n - 3.0f)) * (1.0f / n);
			} else {
				new_pos[vi] = mesh.positions[vi];
			}
		}

		for (size_t fi = 0; fi < fc; ++fi) {
			face_pt_idx[fi] = static_cast<uint32_t>(new_pos.size());
			new_pos.push_back(face_pos[fi]);
			new_uv.push_back(face_uv[fi]);
		}

		for (auto& kv : edges) {
			EdgeInfo& ei = kv.second;
			ei.pt_idx = static_cast<uint32_t>(new_pos.size());
			Vec3 ep = (mesh.positions[ei.a] + mesh.positions[ei.b]) * 0.5f;
			Vec2 euv = has_uv ? (mesh.uvs[ei.a] + mesh.uvs[ei.b]) * 0.5f : Vec2(0.0f, 0.0f);
			if (ei.faces.size() == 2u) {
				ep = (mesh.positions[ei.a] + mesh.positions[ei.b] + face_pos[ei.faces[0]] + face_pos[ei.faces[1]]) * 0.25f;
				if (has_uv) {
					euv = (mesh.uvs[ei.a] + mesh.uvs[ei.b] + face_uv[ei.faces[0]] + face_uv[ei.faces[1]]) * 0.25f;
				}
			}
			new_pos.push_back(ep);
			new_uv.push_back(euv);
		}

		Mesh next;
		next.name = mesh.name;
		next.material_index = mesh.material_index;
		next.positions = std::move(new_pos);
		next.uvs = std::move(new_uv);
		next.colors.assign(next.positions.size(), Vec4(1.0f, 1.0f, 1.0f, 1.0f));

		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			const uint32_t cnt = e - s;
			for (uint32_t k = 0; k < cnt; ++k) {
				const uint32_t v_prev = mesh.face_indices[s + ((k + cnt - 1u) % cnt)];
				const uint32_t v_curr = mesh.face_indices[s + k];
				const uint32_t v_next = mesh.face_indices[s + ((k + 1u) % cnt)];
				next.add_face({
					v_curr,
					edges.at(edge_key(v_curr, v_next)).pt_idx,
					face_pt_idx[fi],
					edges.at(edge_key(v_prev, v_curr)).pt_idx
				});
			}
		}
		mesh = std::move(next);
	}
	mesh.recompute_normals();
	return true;
}

uint32_t weld_vertices(Mesh& mesh, float threshold) {
	const size_t vc = mesh.positions.size();
	if (vc == 0u) return 0u;
	const float thr = std::max(threshold, 1e-6f);
	const float thr_sq = thr * thr;
	const float inv_cell = 1.0f / thr;

	std::unordered_map<CellKey, std::vector<uint32_t>, CellHash> grid;
	std::vector<uint32_t> remap(vc, 0u);
	std::vector<Vec3> new_pos;
	std::vector<Vec2> new_uv;
	std::vector<Vec4> new_col;
	const bool has_uv = (mesh.uvs.size() == vc);
	const bool has_col = (mesh.colors.size() == vc);

	for (size_t i = 0; i < vc; ++i) {
		const Vec3& p = mesh.positions[i];
		const CellKey ck{
			static_cast<int64_t>(std::floor(p.x * inv_cell)),
			static_cast<int64_t>(std::floor(p.y * inv_cell)),
			static_cast<int64_t>(std::floor(p.z * inv_cell))
		};
		bool found = false;
		uint32_t target = 0u;
		for (int64_t dx = -1; dx <= 1 && !found; ++dx) {
			for (int64_t dy = -1; dy <= 1 && !found; ++dy) {
				for (int64_t dz = -1; dz <= 1 && !found; ++dz) {
					auto it = grid.find(CellKey{ck.x + dx, ck.y + dy, ck.z + dz});
					if (it == grid.end()) continue;
					for (uint32_t existing : it->second) {
						if (length_sq(new_pos[existing] - p) <= thr_sq) {
							target = existing;
							found = true;
							break;
						}
					}
				}
			}
		}
		if (!found) {
			target = static_cast<uint32_t>(new_pos.size());
			new_pos.push_back(p);
			if (has_uv) new_uv.push_back(mesh.uvs[i]);
			if (has_col) new_col.push_back(mesh.colors[i]);
			grid[ck].push_back(target);
		}
		remap[i] = target;
	}

	const uint32_t merged = static_cast<uint32_t>(vc - new_pos.size());
	if (merged == 0u) return 0u;

	Mesh next;
	next.name = mesh.name;
	next.material_index = mesh.material_index;
	next.positions = std::move(new_pos);
	next.uvs = std::move(new_uv);
	next.colors = std::move(new_col);

	const size_t fc = mesh.face_count();
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		std::vector<uint32_t> face;
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t rv = remap[mesh.face_indices[k]];
			if (face.empty() || face.back() != rv) face.push_back(rv);
		}
		if (face.size() >= 2u && face.front() == face.back()) face.pop_back();
		if (face.size() >= 3u) next.add_face(face);
	}
	next.recompute_normals();
	mesh = std::move(next);
	return merged;
}

bool apply_sculpt_brush(
	Mesh& mesh,
	int32_t brush_mode,
	const Vec3& hit_pos,
	const Vec3& hit_normal,
	const Vec3& drag_delta,
	float radius,
	float strength
) {
	const size_t vc = mesh.positions.size();
	if (vc == 0u || radius <= k_eps) return false;
	const float r_sq = radius * radius;
	const Vec3 hn = normalize_safe(hit_normal);
	const std::vector<Vec3> orig_pos = mesh.positions;
	if (mesh.normals.size() != vc) mesh.recompute_normals();

	std::vector<std::vector<uint32_t>> adj;
	if (brush_mode == 3) {
		adj.resize(vc);
		const size_t fc = mesh.face_count();
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t a = mesh.face_indices[k];
				const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
				if (a < vc && b < vc) {
					adj[a].push_back(b);
					adj[b].push_back(a);
				}
			}
		}
	}

	bool modified = false;
	for (size_t i = 0; i < vc; ++i) {
		const Vec3& p = orig_pos[i];
		const float d_sq = length_sq(p - hit_pos);
		if (d_sq >= r_sq) continue;
		const float u = 1.0f - (d_sq / r_sq);
		const float w = u * u * strength;
		if (std::fabs(w) <= 1e-7f) continue;

		switch (brush_mode) {
			case 0: // Grab
				mesh.positions[i] = p + drag_delta * w;
				break;
			case 1: // Draw / Clay
				mesh.positions[i] = p + hn * (w * radius * 0.25f);
				break;
			case 2: // Inflate
				mesh.positions[i] = p + mesh.normals[i] * (w * radius * 0.25f);
				break;
			case 3: { // Smooth
				if (!adj[i].empty()) {
					Vec3 avg(0.0f, 0.0f, 0.0f);
					for (uint32_t nb : adj[i]) avg += orig_pos[nb];
					avg = avg * (1.0f / static_cast<float>(adj[i].size()));
					mesh.positions[i] = lerp(p, avg, clampf(w, 0.0f, 1.0f));
				}
				break;
			}
			case 4: { // Flatten
				const float dist = dot(p - hit_pos, hn);
				mesh.positions[i] = p - hn * (dist * clampf(w, 0.0f, 1.0f));
				break;
			}
			case 5: // Pinch
				mesh.positions[i] = lerp(p, hit_pos, clampf(w, 0.0f, 1.0f));
				break;
			default:
				return false;
		}
		modified = true;
	}
	if (modified) mesh.recompute_normals();
	return modified;
}

} // namespace modeling

} // namespace engine
