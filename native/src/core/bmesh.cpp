#include "core/bmesh.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>

namespace studio {

namespace {

inline uint64_t make_edge_key(int32_t a, int32_t b) {
	const uint32_t lo = static_cast<uint32_t>(std::min(a, b));
	const uint32_t hi = static_cast<uint32_t>(std::max(a, b));
	return (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
}

inline uint64_t make_directed_key(int32_t a, int32_t b) {
	return (static_cast<uint64_t>(static_cast<uint32_t>(a)) << 32) | static_cast<uint64_t>(static_cast<uint32_t>(b));
}

} // namespace

void BMesh::clear() {
	positions.clear();
	uvs.clear();
	verts.clear();
	half_edges.clear();
	faces.clear();
	edge_count = 0;
}

void BMesh::build_from_polygons(
	const std::vector<Vec3>& in_pos,
	const std::vector<Vec2>& in_uv,
	const std::vector<std::vector<int32_t>>& poly_faces
) {
	positions = in_pos;
	if (in_uv.size() == in_pos.size()) {
		uvs = in_uv;
	} else {
		uvs.assign(in_pos.size(), Vec2(0.0f, 0.0f));
	}
	rebuild_topology_from_faces(poly_faces);
}

void BMesh::rebuild_topology_from_faces(const std::vector<std::vector<int32_t>>& poly_faces) {
	verts.assign(positions.size(), BMVert{});
	half_edges.clear();
	faces.clear();
	edge_count = 0;

	std::unordered_map<uint64_t, int32_t> directed_map;
	std::unordered_map<uint64_t, int32_t> undirected_edge_map;
	directed_map.reserve(poly_faces.size() * 4);
	undirected_edge_map.reserve(poly_faces.size() * 2);

	const int32_t pos_count = static_cast<int32_t>(positions.size());

	for (const auto& poly : poly_faces) {
		const int32_t n = static_cast<int32_t>(poly.size());
		if (n < 3) continue;
		bool valid = true;
		for (int32_t v : poly) {
			if (v < 0 || v >= pos_count) {
				valid = false;
				break;
			}
		}
		if (!valid) continue;

		const int32_t face_idx = static_cast<int32_t>(faces.size());
		const int32_t base_he = static_cast<int32_t>(half_edges.size());
		faces.push_back(BMFace{base_he, n, 0});

		for (int32_t i = 0; i < n; ++i) {
			const int32_t v0 = poly[i];
			const int32_t v1 = poly[(i + 1) % n];
			const int32_t he_idx = base_he + i;

			BMHalfEdge he;
			he.vert = v0;
			he.face = face_idx;
			he.next = base_he + ((i + 1) % n);
			he.prev = base_he + ((i - 1 + n) % n);

			const uint64_t ukey = make_edge_key(v0, v1);
			auto eit = undirected_edge_map.find(ukey);
			if (eit == undirected_edge_map.end()) {
				he.edge = edge_count;
				undirected_edge_map.emplace(ukey, edge_count);
				edge_count++;
			} else {
				he.edge = eit->second;
			}

			const uint64_t rev_key = make_directed_key(v1, v0);
			auto dit = directed_map.find(rev_key);
			if (dit != directed_map.end() && half_edges[dit->second].twin == -1) {
				he.twin = dit->second;
				half_edges[dit->second].twin = he_idx;
			} else {
				directed_map[make_directed_key(v0, v1)] = he_idx;
			}

			if (verts[v0].half_edge == -1) {
				verts[v0].half_edge = he_idx;
			}
			half_edges.push_back(he);
		}
	}
}

std::vector<int32_t> BMesh::get_face_verts(int32_t face_idx) const {
	std::vector<int32_t> out;
	if (face_idx < 0 || face_idx >= static_cast<int32_t>(faces.size())) return out;
	const BMFace& f = faces[face_idx];
	if (f.half_edge < 0 || f.vert_count <= 0) return out;
	out.reserve(f.vert_count);
	int32_t cur = f.half_edge;
	for (int32_t i = 0; i < f.vert_count && cur >= 0; ++i) {
		out.push_back(half_edges[cur].vert);
		cur = half_edges[cur].next;
	}
	return out;
}

Vec3 BMesh::compute_face_weighted_cw(int32_t face_idx) const {
	const std::vector<int32_t> fv = get_face_verts(face_idx);
	if (fv.size() < 3) return Vec3(0.0f, 1.0f, 0.0f);
	Vec3 n(0.0f);
	const size_t cnt = fv.size();
	for (size_t i = 0; i < cnt; ++i) {
		const Vec3& a = positions[fv[i]];
		const Vec3& b = positions[fv[(i + 1) % cnt]];
		n.x += (a.y - b.y) * (a.z + b.z);
		n.y += (a.z - b.z) * (a.x + b.x);
		n.z += (a.x - b.x) * (a.y + b.y);
	}
	return -n * 0.5f;
}

Vec3 BMesh::compute_face_normal_cw(int32_t face_idx) const {
	return normalize_safe(compute_face_weighted_cw(face_idx));
}

RenderBuffers BMesh::build_render_buffers(bool smooth, float crease_angle_deg) const {
	RenderBuffers buf;
	const int32_t f_count = static_cast<int32_t>(faces.size());
	if (f_count == 0 || positions.empty()) return buf;

	const float crease_cos = std::cos(crease_angle_deg * (PI_F / 180.0f));
	std::vector<Vec3> face_nrms(f_count);
	std::vector<Vec3> face_weights(f_count);
	std::vector<std::vector<int32_t>> vert_faces(positions.size());

	for (int32_t fi = 0; fi < f_count; ++fi) {
		const Vec3 w = compute_face_weighted_cw(fi);
		face_weights[fi] = w;
		face_nrms[fi] = normalize_safe(w);
		if (smooth) {
			for (int32_t vi : get_face_verts(fi)) {
				vert_faces[vi].push_back(fi);
			}
		}
	}

	const bool has_uv = (uvs.size() == positions.size());
	for (int32_t fi = 0; fi < f_count; ++fi) {
		const std::vector<int32_t> fv = get_face_verts(fi);
		const int32_t n = static_cast<int32_t>(fv.size());
		if (n < 3) continue;

		const int32_t base = static_cast<int32_t>(buf.vertices.size());
		for (int32_t i = 0; i < n; ++i) {
			const int32_t vid = fv[i];
			buf.vertices.push_back(positions[vid]);
			if (has_uv) {
				buf.uvs.push_back(uvs[vid]);
			} else {
				buf.uvs.push_back(Vec2((i == 1 || i == 2) ? 1.0f : 0.0f, (i >= 2) ? 1.0f : 0.0f));
			}

			if (smooth) {
				Vec3 accum(0.0f);
				const Vec3& ref_n = face_nrms[fi];
				for (int32_t adj_f : vert_faces[vid]) {
					if (dot(ref_n, face_nrms[adj_f]) >= crease_cos) {
						accum += face_weights[adj_f];
					}
				}
				buf.normals.push_back(normalize_safe(accum, ref_n));
			} else {
				buf.normals.push_back(face_nrms[fi]);
			}
		}

		for (int32_t i = 1; i + 1 < n; ++i) {
			buf.indices.push_back(base);
			buf.indices.push_back(base + i);
			buf.indices.push_back(base + i + 1);
		}
	}
	return buf;
}

std::vector<Vec3> BMesh::build_wire_segments() const {
	std::vector<Vec3> lines;
	std::unordered_set<uint64_t> seen;
	seen.reserve(half_edges.size());
	lines.reserve(half_edges.size() * 2);

	for (const BMHalfEdge& he : half_edges) {
		if (he.next < 0) continue;
		const int32_t v0 = he.vert;
		const int32_t v1 = half_edges[he.next].vert;
		const uint64_t key = make_edge_key(v0, v1);
		if (seen.insert(key).second) {
			lines.push_back(positions[v0]);
			lines.push_back(positions[v1]);
		}
	}
	return lines;
}

std::vector<Vec3> BMesh::build_welded_outline_normals() const {
	std::vector<Vec3> accum(positions.size(), Vec3(0.0f));
	const int32_t f_count = static_cast<int32_t>(faces.size());
	for (int32_t fi = 0; fi < f_count; ++fi) {
		const Vec3 w = compute_face_weighted_cw(fi);
		for (int32_t vi : get_face_verts(fi)) {
			accum[vi] += w;
		}
	}
	for (Vec3& n : accum) {
		n = normalize_safe(n);
	}
	return accum;
}

void BMesh::extract_bvh_triangles(std::vector<float>& out_vec4_tris, std::vector<int32_t>& out_face_map) const {
	out_vec4_tris.clear();
	out_face_map.clear();
	const int32_t f_count = static_cast<int32_t>(faces.size());
	for (int32_t fi = 0; fi < f_count; ++fi) {
		const std::vector<int32_t> fv = get_face_verts(fi);
		const int32_t n = static_cast<int32_t>(fv.size());
		for (int32_t i = 1; i + 1 < n; ++i) {
			const Vec3& a = positions[fv[0]];
			const Vec3& b = positions[fv[i]];
			const Vec3& c = positions[fv[i + 1]];
			out_vec4_tris.push_back(a.x); out_vec4_tris.push_back(a.y); out_vec4_tris.push_back(a.z); out_vec4_tris.push_back(0.0f);
			out_vec4_tris.push_back(b.x); out_vec4_tris.push_back(b.y); out_vec4_tris.push_back(b.z); out_vec4_tris.push_back(0.0f);
			out_vec4_tris.push_back(c.x); out_vec4_tris.push_back(c.y); out_vec4_tris.push_back(c.z); out_vec4_tris.push_back(0.0f);
			out_face_map.push_back(fi);
		}
	}
}

int32_t BMesh::triangle_count() const {
	int32_t tris = 0;
	for (const BMFace& f : faces) {
		if (f.vert_count >= 3) tris += (f.vert_count - 2);
	}
	return tris;
}

size_t BMesh::memory_bytes() const {
	return positions.capacity() * sizeof(Vec3)
		+ uvs.capacity() * sizeof(Vec2)
		+ verts.capacity() * sizeof(BMVert)
		+ half_edges.capacity() * sizeof(BMHalfEdge)
		+ faces.capacity() * sizeof(BMFace);
}

} // namespace studio
