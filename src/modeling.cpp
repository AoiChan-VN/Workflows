#include "engine/modeling.h"
#include "xatlas.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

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

uint32_t append_interp_vertex(Mesh& mesh, uint32_t a, uint32_t b, float t) {
	const uint32_t nv = static_cast<uint32_t>(mesh.positions.size());
	mesh.positions.push_back(lerp(mesh.positions[a], mesh.positions[b], t));
	if (mesh.uvs.size() == nv) {
		mesh.uvs.push_back(mesh.uvs[a] + (mesh.uvs[b] - mesh.uvs[a]) * t);
	}
	if (mesh.colors.size() == nv) {
		const Vec4& ca = mesh.colors[a];
		const Vec4& cb = mesh.colors[b];
		mesh.colors.push_back(Vec4(lerpf(ca.x, cb.x, t), lerpf(ca.y, cb.y, t), lerpf(ca.z, cb.z, t), lerpf(ca.w, cb.w, t)));
	}
	if (mesh.masks.size() == nv) {
		mesh.masks.push_back(lerpf(mesh.masks[a], mesh.masks[b], t));
	}
	return nv;
}

void add_oriented_quad(Mesh& dst, uint32_t v0, uint32_t v1, uint32_t v2, uint32_t v3, const Vec3& desired_normal) {
	const Vec3 n = cross(dst.positions[v1] - dst.positions[v0], dst.positions[v2] - dst.positions[v0]);
	if (dot(n, desired_normal) >= 0.0f) dst.add_face({v0, v1, v2, v3});
	else dst.add_face({v0, v3, v2, v1});
}

bool ray_tri_z(float ox, float oy, const Vec3& a, const Vec3& b, const Vec3& c, float& out_z) {
	const float e1x = b.x - a.x, e1y = b.y - a.y;
	const float e2x = c.x - a.x, e2y = c.y - a.y;
	const float det = e1x * e2y - e1y * e2x;
	if (std::fabs(det) < 1e-10f) return false;
	const float inv = 1.0f / det;
	const float tx = ox - a.x, ty = oy - a.y;
	const float u = (tx * e2y - ty * e2x) * inv;
	if (u < 0.0f || u > 1.0f) return false;
	const float v = (e1x * ty - e1y * tx) * inv;
	if (v < 0.0f || u + v > 1.0f) return false;
	out_z = a.z + u * (b.z - a.z) + v * (c.z - a.z);
	return true;
}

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
	if (m.uvs.size() != m.positions.size()) m.uvs.resize(m.positions.size(), Vec2(0.0f, 0.0f));
	m.colors.assign(m.positions.size(), Vec4(1.0f, 1.0f, 1.0f, 1.0f));
	m.masks.assign(m.positions.size(), 0.0f);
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
					if (dot(face_normals[fi], face_normals[ofi]) >= cos_thresh) n_sum += face_normals[ofi];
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
	const bool has_mask = (mesh.masks.size() == mesh.positions.size());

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
				if (has_mask) mesh.masks.push_back(mesh.masks[a]);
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
			if (!sel_dir_edges.count(dir_edge_key(b, a))) walls.push_back({a, b, remap[b], remap[a]});
		}
	}

	for (size_t fi = 0; fi < fc; ++fi) {
		if (!selected[fi]) continue;
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) mesh.face_indices[k] = remap[mesh.face_indices[k]];
	}
	for (const auto& w : walls) mesh.add_face(w);
	mesh.recompute_normals();
	return true;
}

bool inset_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float thickness, float depth) {
	const size_t fc = mesh.face_count();
	if (fc == 0u || face_indices.empty()) return false;
	const float t = clampf(thickness, 0.01f, 0.95f);

	std::vector<uint8_t> selected(fc, 0u);
	size_t sel_count = 0u;
	for (int32_t raw : face_indices) {
		if (raw >= 0 && static_cast<size_t>(raw) < fc && !selected[raw]) {
			selected[raw] = 1u;
			++sel_count;
		}
	}
	if (sel_count == 0u) return false;

	const bool has_uv = (mesh.uvs.size() == mesh.positions.size());
	const bool has_col = (mesh.colors.size() == mesh.positions.size());
	const bool has_mask = (mesh.masks.size() == mesh.positions.size());
	std::vector<std::vector<uint32_t>> border_quads;

	for (size_t fi = 0; fi < fc; ++fi) {
		if (!selected[fi]) continue;
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		if (e < s + 3u) continue;
		const uint32_t k_cnt = e - s;
		Vec3 center(0.0f, 0.0f, 0.0f);
		Vec2 center_uv(0.0f, 0.0f);
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t vi = mesh.face_indices[k];
			center += mesh.positions[vi];
			if (has_uv) center_uv = center_uv + mesh.uvs[vi];
		}
		const float inv = 1.0f / static_cast<float>(k_cnt);
		center = center * inv;
		center_uv = center_uv * inv;
		const Vec3 fn = compute_face_normal(mesh, fi);

		std::vector<uint32_t> orig_v(k_cnt);
		std::vector<uint32_t> inner_v(k_cnt);
		for (uint32_t k = 0u; k < k_cnt; ++k) {
			const uint32_t vi = mesh.face_indices[s + k];
			orig_v[k] = vi;
			inner_v[k] = static_cast<uint32_t>(mesh.positions.size());
			mesh.positions.push_back(lerp(mesh.positions[vi], center, t) + fn * depth);
			if (has_uv) mesh.uvs.push_back(mesh.uvs[vi] + (center_uv - mesh.uvs[vi]) * t);
			if (has_col) mesh.colors.push_back(mesh.colors[vi]);
			if (has_mask) mesh.masks.push_back(mesh.masks[vi]);
			mesh.face_indices[s + k] = inner_v[k];
		}
		for (uint32_t k = 0u; k < k_cnt; ++k) {
			const uint32_t nxt = (k + 1u) % k_cnt;
			border_quads.push_back({orig_v[k], orig_v[nxt], inner_v[nxt], inner_v[k]});
		}
	}

	for (const auto& q : border_quads) mesh.add_face(q);
	mesh.recompute_normals();
	return true;
}

bool bevel_faces(Mesh& mesh, const std::vector<int32_t>& face_indices, float width, uint32_t segments) {
	if (width <= k_eps) return false;
	const uint32_t segs = std::clamp(segments, 1u, 6u);
	bool ok = true;
	for (uint32_t s = 0u; s < segs; ++s) {
		const float a0 = (0.5f * k_pi) * static_cast<float>(s) / static_cast<float>(segs);
		const float a1 = (0.5f * k_pi) * static_cast<float>(s + 1u) / static_cast<float>(segs);
		const float inset_step = clampf((std::sin(a1) - std::sin(a0)) * width * 0.5f, 0.02f, 0.45f);
		const float depth_step = (std::cos(a0) - std::cos(a1)) * width;
		if (!inset_faces(mesh, face_indices, inset_step, depth_step)) {
			ok = false;
			break;
		}
	}
	return ok;
}

bool loop_cut(Mesh& mesh, uint32_t edge_v0, uint32_t edge_v1, uint32_t cuts) {
	if (!mesh.is_valid() || cuts == 0u) return false;
	const uint32_t num_cuts = std::min(cuts, 16u);
	const size_t fc = mesh.face_count();

	// Map undirected edge -> incident quad face indices
	std::unordered_map<uint64_t, std::vector<uint32_t>> edge_to_quads;
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		if (e - s != 4u) continue;
		for (uint32_t k = 0u; k < 4u; ++k) {
			const uint32_t a = mesh.face_indices[s + k];
			const uint32_t b = mesh.face_indices[s + ((k + 1u) % 4u)];
			edge_to_quads[edge_key(a, b)].push_back(static_cast<uint32_t>(fi));
		}
	}

	const uint64_t seed_ek = edge_key(edge_v0, edge_v1);
	if (!edge_to_quads.count(seed_ek)) return false;

	struct RingStep {
		uint32_t face = 0u;
		uint32_t ea = 0u, eb = 0u; // entry edge
		uint32_t oa = 0u, ob = 0u; // opposite edge aligned (ea->oa, eb->ob)
	};

	auto get_opposite_in_quad = [&](uint32_t fi, uint32_t a, uint32_t b, uint32_t& oa, uint32_t& ob) -> bool {
		const uint32_t s = mesh.face_offsets[fi];
		for (uint32_t k = 0u; k < 4u; ++k) {
			const uint32_t v0 = mesh.face_indices[s + k];
			const uint32_t v1 = mesh.face_indices[s + ((k + 1u) % 4u)];
			if ((v0 == a && v1 == b) || (v0 == b && v1 == a)) {
				const uint32_t v2 = mesh.face_indices[s + ((k + 2u) % 4u)];
				const uint32_t v3 = mesh.face_indices[s + ((k + 3u) % 4u)];
				if (v0 == a) { ob = v2; oa = v3; }
				else         { oa = v2; ob = v3; }
				return true;
			}
		}
		return false;
	};

	std::vector<RingStep> steps;
	std::unordered_set<uint32_t> visited_faces;
	auto walk = [&](uint32_t start_fi) {
		uint32_t cur_fi = start_fi;
		uint32_t cur_a = edge_v0, cur_b = edge_v1;
		while (!visited_faces.count(cur_fi)) {
			uint32_t oa = 0u, ob = 0u;
			if (!get_opposite_in_quad(cur_fi, cur_a, cur_b, oa, ob)) break;
			visited_faces.insert(cur_fi);
			steps.push_back({cur_fi, cur_a, cur_b, oa, ob});
			const auto& adj = edge_to_quads[edge_key(oa, ob)];
			uint32_t next_fi = UINT32_MAX;
			for (uint32_t nf : adj) {
				if (nf != cur_fi && !visited_faces.count(nf)) { next_fi = nf; break; }
			}
			if (next_fi == UINT32_MAX) break;
			cur_fi = next_fi;
			cur_a = oa;
			cur_b = ob;
		}
	};

	for (uint32_t fi : edge_to_quads[seed_ek]) walk(fi);
	if (steps.empty()) return false;

	// Create split vertices per unique edge touched in the ring
	std::unordered_map<uint64_t, std::vector<uint32_t>> edge_splits;
	auto get_or_split = [&](uint32_t a, uint32_t b) -> std::vector<uint32_t> {
		const uint64_t ek = edge_key(a, b);
		auto it = edge_splits.find(ek);
		if (it != edge_splits.end()) {
			if (a < b) return it->second;
			std::vector<uint32_t> rev = it->second;
			std::reverse(rev.begin(), rev.end());
			return rev;
		}
		const uint32_t lo = std::min(a, b), hi = std::max(a, b);
		std::vector<uint32_t> pts(num_cuts);
		for (uint32_t c = 0u; c < num_cuts; ++c) {
			const float t = static_cast<float>(c + 1u) / static_cast<float>(num_cuts + 1u);
			pts[c] = append_interp_vertex(mesh, lo, hi, t);
		}
		edge_splits[ek] = pts;
		if (a < b) return pts;
		std::reverse(pts.begin(), pts.end());
		return pts;
	};

	std::unordered_map<uint32_t, RingStep> step_by_face;
	for (const RingStep& st : steps) step_by_face[st.face] = st;

	Mesh next;
	next.name = mesh.name;
	next.material_index = mesh.material_index;
	next.positions = mesh.positions;
	next.uvs = mesh.uvs;
	next.colors = mesh.colors;
	next.masks = mesh.masks;

	// Copy untouched faces, split traversed quads
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		auto it = step_by_face.find(static_cast<uint32_t>(fi));
		if (it == step_by_face.end()) {
			std::vector<uint32_t> f(mesh.face_indices.begin() + s, mesh.face_indices.begin() + e);
			next.add_face(f);
			continue;
		}
		const RingStep& st = it->second;
		const Vec3 fn = compute_face_normal(mesh, fi);
		std::vector<uint32_t> s_in = get_or_split(st.ea, st.eb);
		std::vector<uint32_t> s_out = get_or_split(st.oa, st.ob);

		// Build (num_cuts + 1) columns from ea -> eb
		std::vector<uint32_t> col_in, col_out;
		col_in.push_back(st.ea);
		col_in.insert(col_in.end(), s_in.begin(), s_in.end());
		col_in.push_back(st.eb);

		col_out.push_back(st.oa);
		col_out.insert(col_out.end(), s_out.begin(), s_out.end());
		col_out.push_back(st.ob);

		// Refresh positions/uvs in `next` since append_interp_vertex appended to `mesh`
		next.positions = mesh.positions;
		next.uvs = mesh.uvs;
		next.colors = mesh.colors;
		next.masks = mesh.masks;

		for (uint32_t c = 0u; c <= num_cuts; ++c) {
			add_oriented_quad(next, col_in[c], col_in[c + 1u], col_out[c + 1u], col_out[c], fn);
		}
	}
	next.recompute_normals();
	mesh = std::move(next);
	return true;
}

bool bridge_edge_loops(Mesh& mesh, const std::vector<uint32_t>& loop_a, const std::vector<uint32_t>& loop_b, int32_t twist) {
	const size_t na = loop_a.size(), nb = loop_b.size();
	const size_t vc = mesh.positions.size();
	if (na < 3u || nb < 3u) return false;
	for (uint32_t v : loop_a) if (v >= vc) return false;
	for (uint32_t v : loop_b) if (v >= vc) return false;

	auto shifted_b = [&](size_t idx) -> uint32_t {
		const int64_t m = static_cast<int64_t>(nb);
		const int64_t r = ((static_cast<int64_t>(idx) + twist) % m + m) % m;
		return loop_b[static_cast<size_t>(r)];
	};

	if (na == nb) {
		for (size_t i = 0; i < na; ++i) {
			const size_t nxt = (i + 1u) % na;
			mesh.add_face({loop_a[i], loop_a[nxt], shifted_b(nxt), shifted_b(i)});
		}
	} else {
		size_t ia = 0u, ib = 0u;
		while (ia < na || ib < nb) {
			const float fa = static_cast<float>(ia + 1u) / static_cast<float>(na);
			const float fb = static_cast<float>(ib + 1u) / static_cast<float>(nb);
			const uint32_t a0 = loop_a[ia % na];
			const uint32_t a1 = loop_a[(ia + 1u) % na];
			const uint32_t b0 = shifted_b(ib % nb);
			const uint32_t b1 = shifted_b((ib + 1u) % nb);
			if (fa < fb && ia < na) {
				mesh.add_face({a0, a1, b0});
				++ia;
			} else if (ib < nb) {
				mesh.add_face({a0, b1, b0});
				++ib;
			} else {
				mesh.add_face({a0, a1, b0});
				++ia;
			}
		}
	}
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
		const bool has_mask = (mesh.masks.size() == vc);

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

		struct EdgeInfo {
			uint32_t a = 0u, b = 0u, pt_idx = 0u;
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
				ei.a = std::min(a, b); ei.b = std::max(a, b);
				ei.faces.push_back(static_cast<uint32_t>(fi));
			}
		}

		std::vector<Vec3> new_pos(vc);
		std::vector<Vec2> new_uv(vc, Vec2(0.0f, 0.0f));
		std::vector<float> new_mask(vc, 0.0f);
		if (has_uv) new_uv = mesh.uvs;
		if (has_mask) new_mask = mesh.masks;

		std::vector<Vec3> sum_fp(vc), sum_mid(vc), sum_bd(vc);
		std::vector<uint32_t> cnt_fp(vc, 0u), cnt_e(vc, 0u), cnt_bd(vc, 0u);
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t vi = mesh.face_indices[k];
				sum_fp[vi] += face_pos[fi]; ++cnt_fp[vi];
			}
		}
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
				new_pos[vi] = mesh.positions[vi] * 0.5f + sum_bd[vi] * (0.5f / static_cast<float>(cnt_bd[vi]));
			} else if (cnt_fp[vi] >= 3u && cnt_e[vi] == cnt_fp[vi]) {
				const float n = static_cast<float>(cnt_fp[vi]);
				new_pos[vi] = (sum_fp[vi] * (1.0f / n) + sum_mid[vi] * (2.0f / n) + mesh.positions[vi] * (n - 3.0f)) * (1.0f / n);
			} else {
				new_pos[vi] = mesh.positions[vi];
			}
		}

		for (size_t fi = 0; fi < fc; ++fi) {
			face_pt_idx[fi] = static_cast<uint32_t>(new_pos.size());
			new_pos.push_back(face_pos[fi]);
			new_uv.push_back(face_uv[fi]);
			new_mask.push_back(0.0f);
		}
		for (auto& kv : edges) {
			EdgeInfo& ei = kv.second;
			ei.pt_idx = static_cast<uint32_t>(new_pos.size());
			Vec3 ep = (mesh.positions[ei.a] + mesh.positions[ei.b]) * 0.5f;
			Vec2 euv = has_uv ? (mesh.uvs[ei.a] + mesh.uvs[ei.b]) * 0.5f : Vec2(0.0f, 0.0f);
			if (ei.faces.size() == 2u) {
				ep = (mesh.positions[ei.a] + mesh.positions[ei.b] + face_pos[ei.faces[0]] + face_pos[ei.faces[1]]) * 0.25f;
				if (has_uv) euv = (mesh.uvs[ei.a] + mesh.uvs[ei.b] + face_uv[ei.faces[0]] + face_uv[ei.faces[1]]) * 0.25f;
			}
			new_pos.push_back(ep);
			new_uv.push_back(euv);
			new_mask.push_back(has_mask ? (mesh.masks[ei.a] + mesh.masks[ei.b]) * 0.5f : 0.0f);
		}

		Mesh next;
		next.name = mesh.name;
		next.material_index = mesh.material_index;
		next.positions = std::move(new_pos);
		next.uvs = std::move(new_uv);
		next.masks = std::move(new_mask);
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
	std::vector<float> new_mask;
	const bool has_uv = (mesh.uvs.size() == vc);
	const bool has_col = (mesh.colors.size() == vc);
	const bool has_mask = (mesh.masks.size() == vc);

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
							target = existing; found = true; break;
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
			if (has_mask) new_mask.push_back(mesh.masks[i]);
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
	next.masks = std::move(new_mask);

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

bool mirror_mesh(Mesh& mesh, uint32_t axis_mask, float merge_threshold) {
	if (!mesh.is_valid() || (axis_mask & 7u) == 0u) return false;
	for (int axis = 0; axis < 3; ++axis) {
		if ((axis_mask & (1u << axis)) == 0u) continue;
		const uint32_t base_v = static_cast<uint32_t>(mesh.positions.size());
		const bool has_uv = (mesh.uvs.size() == base_v);
		const bool has_col = (mesh.colors.size() == base_v);
		const bool has_mask = (mesh.masks.size() == base_v);
		const size_t orig_fc = mesh.face_count();

		mesh.positions.reserve(base_v * 2u);
		for (uint32_t i = 0u; i < base_v; ++i) {
			Vec3 p = mesh.positions[i];
			if (axis == 0) p.x = -p.x;
			else if (axis == 1) p.y = -p.y;
			else p.z = -p.z;
			mesh.positions.push_back(p);
			if (has_uv) mesh.uvs.push_back(mesh.uvs[i]);
			if (has_col) mesh.colors.push_back(mesh.colors[i]);
			if (has_mask) mesh.masks.push_back(mesh.masks[i]);
		}
		for (size_t fi = 0; fi < orig_fc; ++fi) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			std::vector<uint32_t> rev;
			rev.reserve(e - s);
			for (uint32_t k = e; k > s; --k) rev.push_back(base_v + mesh.face_indices[k - 1u]);
			mesh.add_face(rev);
		}
	}
	if (merge_threshold > 0.0f) weld_vertices(mesh, merge_threshold);
	else mesh.recompute_normals();
	return true;
}

bool smooth_laplacian(Mesh& mesh, float factor, uint32_t iterations) {
	const size_t vc = mesh.positions.size();
	const size_t fc = mesh.face_count();
	if (vc == 0u || fc == 0u || iterations == 0u) return false;

	std::vector<std::unordered_set<uint32_t>> adj(vc);
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t a = mesh.face_indices[k];
			const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
			if (a < vc && b < vc && a != b) { adj[a].insert(b); adj[b].insert(a); }
		}
	}

	const float lam = clampf(factor, 0.01f, 0.9f);
	const float mu = -lam * 1.02f; // Taubin anti-shrinkage pass
	const float passes[2] = {lam, mu};
	std::vector<Vec3> tmp(vc);

	for (uint32_t it = 0u; it < iterations; ++it) {
		for (float weight : passes) {
			tmp = mesh.positions;
			for (size_t i = 0; i < vc; ++i) {
				if (adj[i].empty()) continue;
				const float mask_lock = (i < mesh.masks.size()) ? clampf(mesh.masks[i], 0.0f, 1.0f) : 0.0f;
				Vec3 avg(0.0f, 0.0f, 0.0f);
				for (uint32_t nb : adj[i]) avg += mesh.positions[nb];
				avg = avg * (1.0f / static_cast<float>(adj[i].size()));
				tmp[i] = mesh.positions[i] + (avg - mesh.positions[i]) * (weight * (1.0f - mask_lock));
			}
			mesh.positions = std::move(tmp);
		}
	}
	mesh.recompute_normals();
	return true;
}

bool recalculate_normals_outside(Mesh& mesh) {
	const size_t fc = mesh.face_count();
	if (fc == 0u) return false;

	struct FaceEdgeRef { uint32_t face = 0u; bool reversed = false; };
	std::unordered_map<uint64_t, std::vector<FaceEdgeRef>> edge_faces;
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
		for (uint32_t k = s; k < e; ++k) {
			const uint32_t a = mesh.face_indices[k];
			const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
			edge_faces[edge_key(a, b)].push_back({static_cast<uint32_t>(fi), a > b});
		}
	}

	std::vector<uint8_t> visited(fc, 0u);
	std::vector<uint8_t> flip_flag(fc, 0u);
	for (size_t seed = 0; seed < fc; ++seed) {
		if (visited[seed]) continue;
		std::vector<uint32_t> comp;
		std::queue<uint32_t> q;
		visited[seed] = 1u;
		q.push(static_cast<uint32_t>(seed));

		while (!q.empty()) {
			const uint32_t fi = q.front(); q.pop();
			comp.push_back(fi);
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			for (uint32_t k = s; k < e; ++k) {
				const uint32_t a = mesh.face_indices[k];
				const uint32_t b = mesh.face_indices[(k + 1u < e) ? (k + 1u) : s];
				const bool my_dir = (a > b) ^ (flip_flag[fi] != 0u);
				for (const auto& ref : edge_faces[edge_key(a, b)]) {
					if (visited[ref.face]) continue;
					visited[ref.face] = 1u;
					// Consistent manifold edges have opposite traversal directions
					flip_flag[ref.face] = (ref.reversed == my_dir) ? 1u : 0u;
					q.push(ref.face);
				}
			}
		}

		// Compute signed volume of component to enforce outward orientation
		float signed_vol = 0.0f;
		for (uint32_t fi : comp) {
			const uint32_t s = mesh.face_offsets[fi], e = mesh.face_offsets[fi + 1u];
			if (e < s + 3u) continue;
			const uint32_t i0 = mesh.face_indices[s];
			for (uint32_t k = s + 1u; k + 1u < e; ++k) {
				const Vec3& p0 = mesh.positions[i0];
				const Vec3& p1 = mesh.positions[mesh.face_indices[k]];
				const Vec3& p2 = mesh.positions[mesh.face_indices[k + 1u]];
				const float v = dot(p0, cross(p1, p2));
				signed_vol += flip_flag[fi] ? -v : v;
			}
		}
		if (signed_vol < 0.0f) {
			for (uint32_t fi : comp) flip_flag[fi] ^= 1u;
		}
	}

	for (size_t fi = 0; fi < fc; ++fi) {
		if (flip_flag[fi]) {
			std::reverse(mesh.face_indices.begin() + mesh.face_offsets[fi], mesh.face_indices.begin() + mesh.face_offsets[fi + 1u]);
		}
	}
	mesh.recompute_normals();
	return true;
}

bool flip_normals(Mesh& mesh) {
	const size_t fc = mesh.face_count();
	if (fc == 0u) return false;
	for (size_t fi = 0; fi < fc; ++fi) {
		std::reverse(mesh.face_indices.begin() + mesh.face_offsets[fi], mesh.face_indices.begin() + mesh.face_offsets[fi + 1u]);
	}
	mesh.recompute_normals();
	return true;
}

bool remesh_voxel(Mesh& mesh, float voxel_size) {
	const TriMesh tri = mesh.triangulate();
	if (tri.positions.empty() || tri.indices.size() < 3u) return false;

	Vec3 bmin = tri.positions[0], bmax = tri.positions[0];
	for (const Vec3& p : tri.positions) {
		bmin.x = std::min(bmin.x, p.x); bmin.y = std::min(bmin.y, p.y); bmin.z = std::min(bmin.z, p.z);
		bmax.x = std::max(bmax.x, p.x); bmax.y = std::max(bmax.y, p.y); bmax.z = std::max(bmax.z, p.z);
	}
	const Vec3 ext = bmax - bmin;
	float vs = std::max(voxel_size, std::max({ext.x, ext.y, ext.z}) / 58.0f);
	vs = std::max(vs, 1e-4f);

	const Vec3 origin = bmin - Vec3(vs * 2.5f, vs * 2.5f, vs * 2.5f);
	const uint32_t nx = std::clamp(static_cast<uint32_t>(std::ceil((ext.x + vs * 5.0f) / vs)) + 1u, 6u, 64u);
	const uint32_t ny = std::clamp(static_cast<uint32_t>(std::ceil((ext.y + vs * 5.0f) / vs)) + 1u, 6u, 64u);
	const uint32_t nz = std::clamp(static_cast<uint32_t>(std::ceil((ext.z + vs * 5.0f) / vs)) + 1u, 6u, 64u);

	const size_t tc = tri.indices.size() / 3u;
	struct TriXY { float min_x, max_x, min_y, max_y; Vec3 a, b, c; };
	std::vector<TriXY> tboxes(tc);
	for (size_t t = 0; t < tc; ++t) {
		const Vec3& a = tri.positions[tri.indices[t * 3u]];
		const Vec3& b = tri.positions[tri.indices[t * 3u + 1u]];
		const Vec3& c = tri.positions[tri.indices[t * 3u + 2u]];
		tboxes[t] = {
			std::min({a.x, b.x, c.x}), std::max({a.x, b.x, c.x}),
			std::min({a.y, b.y, c.y}), std::max({a.y, b.y, c.y}),
			a, b, c
		};
	}

	auto v_idx = [nx, ny](uint32_t x, uint32_t y, uint32_t z) -> size_t {
		return static_cast<size_t>(x) + static_cast<size_t>(nx) * (static_cast<size_t>(y) + static_cast<size_t>(ny) * static_cast<size_t>(z));
	};
	std::vector<uint8_t> inside(static_cast<size_t>(nx) * ny * nz, 0u);

	// Z-column ray-parity fill (tiny irrational jitter prevents edge-hit degeneracy)
	std::vector<float> z_hits;
	for (uint32_t y = 1u; y + 1u < ny; ++y) {
		const float py = origin.y + static_cast<float>(y) * vs + vs * 0.00137f;
		for (uint32_t x = 1u; x + 1u < nx; ++x) {
			const float px = origin.x + static_cast<float>(x) * vs + vs * 0.00219f;
			z_hits.clear();
			for (const TriXY& tb : tboxes) {
				if (px < tb.min_x || px > tb.max_x || py < tb.min_y || py > tb.max_y) continue;
				float z_hit = 0.0f;
				if (ray_tri_z(px, py, tb.a, tb.b, tb.c, z_hit)) z_hits.push_back(z_hit);
			}
			if (z_hits.size() < 2u) continue;
			std::sort(z_hits.begin(), z_hits.end());
			size_t hi = 0u;
			uint8_t parity = 0u;
			for (uint32_t z = 0u; z < nz; ++z) {
				const float pz = origin.z + static_cast<float>(z) * vs;
				while (hi < z_hits.size() && z_hits[hi] <= pz) { parity ^= 1u; ++hi; }
				if (z > 0u && z + 1u < nz) inside[v_idx(x, y, z)] = parity;
			}
		}
	}

	// Surface Nets cell vertices
	const uint32_t cx_n = nx - 1u, cy_n = ny - 1u, cz_n = nz - 1u;
	auto c_idx = [cx_n, cy_n](uint32_t x, uint32_t y, uint32_t z) -> size_t {
		return static_cast<size_t>(x) + static_cast<size_t>(cx_n) * (static_cast<size_t>(y) + static_cast<size_t>(cy_n) * static_cast<size_t>(z));
	};
	std::vector<int32_t> cell_vert(static_cast<size_t>(cx_n) * cy_n * cz_n, -1);

	Mesh out;
	out.name = mesh.name;
	out.material_index = mesh.material_index;

	static constexpr uint32_t k_edge_corners[12][2] = {
		{0,1},{2,3},{4,5},{6,7},
		{0,2},{1,3},{4,6},{5,7},
		{0,4},{1,5},{2,6},{3,7}
	};
	for (uint32_t z = 0u; z < cz_n; ++z) {
		for (uint32_t y = 0u; y < cy_n; ++y) {
			for (uint32_t x = 0u; x < cx_n; ++x) {
				uint8_t mask = 0u;
				for (uint32_t c = 0u; c < 8u; ++c) {
					if (inside[v_idx(x + (c & 1u), y + ((c >> 1u) & 1u), z + ((c >> 2u) & 1u))]) mask |= static_cast<uint8_t>(1u << c);
				}
				if (mask == 0u || mask == 0xFFu) continue;
				Vec3 acc(0.0f, 0.0f, 0.0f);
				uint32_t hits = 0u;
				for (uint32_t e = 0u; e < 12u; ++e) {
					const uint32_t c0 = k_edge_corners[e][0], c1 = k_edge_corners[e][1];
					if (((mask >> c0) & 1u) == ((mask >> c1) & 1u)) continue;
					const Vec3 p0(origin.x + static_cast<float>(x + (c0 & 1u)) * vs, origin.y + static_cast<float>(y + ((c0 >> 1u) & 1u)) * vs, origin.z + static_cast<float>(z + ((c0 >> 2u) & 1u)) * vs);
					const Vec3 p1(origin.x + static_cast<float>(x + (c1 & 1u)) * vs, origin.y + static_cast<float>(y + ((c1 >> 1u) & 1u)) * vs, origin.z + static_cast<float>(z + ((c1 >> 2u) & 1u)) * vs);
					acc += (p0 + p1) * 0.5f;
					++hits;
				}
				cell_vert[c_idx(x, y, z)] = static_cast<int32_t>(out.positions.size());
				out.positions.push_back(acc * (1.0f / static_cast<float>(hits)));
			}
		}
	}
	if (out.positions.empty()) return false;

	// Emit quads perpendicular to every sign-changing grid edge
	for (uint32_t z = 1u; z + 1u < nz; ++z) {
		for (uint32_t y = 1u; y + 1u < ny; ++y) {
			for (uint32_t x = 1u; x + 1u < nx; ++x) {
				const uint8_t s0 = inside[v_idx(x, y, z)];
				// +X edge
				if (x + 2u < nx && s0 != inside[v_idx(x + 1u, y, z)]) {
					const int32_t a = cell_vert[c_idx(x, y - 1u, z - 1u)], b = cell_vert[c_idx(x, y, z - 1u)];
					const int32_t c = cell_vert[c_idx(x, y, z)], d = cell_vert[c_idx(x, y - 1u, z)];
					if (a >= 0 && b >= 0 && c >= 0 && d >= 0) {
						if (s0) out.add_face({uint32_t(a), uint32_t(b), uint32_t(c), uint32_t(d)});
						else    out.add_face({uint32_t(a), uint32_t(d), uint32_t(c), uint32_t(b)});
					}
				}
				// +Y edge
				if (y + 2u < ny && s0 != inside[v_idx(x, y + 1u, z)]) {
					const int32_t a = cell_vert[c_idx(x - 1u, y, z - 1u)], b = cell_vert[c_idx(x - 1u, y, z)];
					const int32_t c = cell_vert[c_idx(x, y, z)], d = cell_vert[c_idx(x, y, z - 1u)];
					if (a >= 0 && b >= 0 && c >= 0 && d >= 0) {
						if (s0) out.add_face({uint32_t(a), uint32_t(b), uint32_t(c), uint32_t(d)});
						else    out.add_face({uint32_t(a), uint32_t(d), uint32_t(c), uint32_t(b)});
					}
				}
				// +Z edge
				if (z + 2u < nz && s0 != inside[v_idx(x, y, z + 1u)]) {
					const int32_t a = cell_vert[c_idx(x - 1u, y - 1u, z)], b = cell_vert[c_idx(x, y - 1u, z)];
					const int32_t c = cell_vert[c_idx(x, y, z)], d = cell_vert[c_idx(x - 1u, y, z)];
					if (a >= 0 && b >= 0 && c >= 0 && d >= 0) {
						if (s0) out.add_face({uint32_t(a), uint32_t(b), uint32_t(c), uint32_t(d)});
						else    out.add_face({uint32_t(a), uint32_t(d), uint32_t(c), uint32_t(b)});
					}
				}
			}
		}
	}
	if (!out.is_valid()) return false;
	out.uvs.assign(out.positions.size(), Vec2(0.0f, 0.0f));
	out.colors.assign(out.positions.size(), Vec4(1.0f, 1.0f, 1.0f, 1.0f));
	out.masks.assign(out.positions.size(), 0.0f);
	smooth_laplacian(out, 0.35f, 2u);
	mesh = std::move(out);
	return true;
}

bool unwrap_uv(Mesh& mesh) {
	const TriMesh tri = mesh.triangulate();
	if (tri.positions.empty() || tri.indices.size() < 3u) return false;

	xatlas::Atlas* atlas = xatlas::Create();
	if (!atlas) return false;

	xatlas::MeshDecl decl;
	decl.vertexCount = static_cast<uint32_t>(tri.positions.size());
	decl.vertexPositionData = tri.positions.data();
	decl.vertexPositionStride = sizeof(Vec3);
	decl.vertexNormalData = tri.normals.data();
	decl.vertexNormalStride = sizeof(Vec3);
	decl.indexCount = static_cast<uint32_t>(tri.indices.size());
	decl.indexData = tri.indices.data();
	decl.indexFormat = xatlas::IndexFormat::UInt32;

	if (xatlas::AddMesh(atlas, decl) != xatlas::AddMeshError::Success) {
		xatlas::Destroy(atlas);
		return false;
	}
	xatlas::Generate(atlas);
	if (atlas->meshCount == 0u || atlas->meshes[0].indexCount < 3u) {
		xatlas::Destroy(atlas);
		return false;
	}

	const xatlas::Mesh& xm = atlas->meshes[0];
	const float inv_w = (atlas->width > 0u) ? (1.0f / static_cast<float>(atlas->width)) : 1.0f;
	const float inv_h = (atlas->height > 0u) ? (1.0f / static_cast<float>(atlas->height)) : 1.0f;

	Mesh next;
	next.name = mesh.name;
	next.material_index = mesh.material_index;
	next.positions.resize(xm.vertexCount);
	next.normals.resize(xm.vertexCount);
	next.uvs.resize(xm.vertexCount);
	next.colors.resize(xm.vertexCount);
	const bool had_mask = (mesh.masks.size() == tri.positions.size());
	const bool had_skin = (tri.influences.size() == tri.positions.size());
	if (had_mask) next.masks.resize(xm.vertexCount);
	if (had_skin) next.influences.resize(xm.vertexCount);

	for (uint32_t i = 0u; i < xm.vertexCount; ++i) {
		const xatlas::Vertex& xv = xm.vertexArray[i];
		const uint32_t src = std::min(xv.xref, static_cast<uint32_t>(tri.positions.size() - 1u));
		next.positions[i] = tri.positions[src];
		next.normals[i] = tri.normals[src];
		next.uvs[i] = Vec2(xv.uv[0] * inv_w, xv.uv[1] * inv_h);
		next.colors[i] = tri.colors[src];
		if (had_mask) next.masks[i] = mesh.masks[src];
		if (had_skin) next.influences[i] = tri.influences[src];
	}
	for (uint32_t i = 0u; i + 2u < xm.indexCount; i += 3u) {
		next.add_face({xm.indexArray[i], xm.indexArray[i + 1u], xm.indexArray[i + 2u]});
	}

	xatlas::Destroy(atlas);
	mesh = std::move(next);
	return true;
}

} // namespace modeling

} // namespace engine
