#include "core/aoi_bmesh.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <glm/geometric.hpp>

namespace aoi {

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

void AoiBMesh::clear() {
	positions.clear();
	uvs.clear();
	verts.clear();
	half_edges.clear();
	faces.clear();
	edge_count = 0;
}

void AoiBMesh::build_from_polygons(
	const std::vector<glm::vec3>& in_pos,
	const std::vector<glm::vec2>& in_uv,
	const std::vector<std::vector<int32_t>>& poly_faces
) {
	positions = in_pos;
	if (in_uv.size() == in_pos.size()) {
		uvs = in_uv;
	} else {
		uvs.assign(in_pos.size(), glm::vec2(0.0f, 0.0f));
	}
	rebuild_topology_from_faces(poly_faces);
}

void AoiBMesh::rebuild_topology_from_faces(const std::vector<std::vector<int32_t>>& poly_faces) {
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

std::vector<int32_t> AoiBMesh::get_face_verts(int32_t face_idx) const {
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

glm::vec3 AoiBMesh::compute_face_weighted_cw(int32_t face_idx) const {
	const std::vector<int32_t> fv = get_face_verts(face_idx);
	if (fv.size() < 3) return glm::vec3(0.0f, 1.0f, 0.0f);
	// Newell method with Godot Clockwise outward convention
	glm::vec3 n(0.0f);
	const size_t cnt = fv.size();
	for (size_t i = 0; i < cnt; ++i) {
		const glm::vec3& a = positions[fv[i]];
		const glm::vec3& b = positions[fv[(i + 1) % cnt]];
		n.x += (a.y - b.y) * (a.z + b.z);
		n.y += (a.z - b.z) * (a.x + b.x);
		n.z += (a.x - b.x) * (a.y + b.y);
	}
	return -n * 0.5f;
}

glm::vec3 AoiBMesh::compute_face_normal_cw(int32_t face_idx) const {
	const glm::vec3 wn = compute_face_weighted_cw(face_idx);
	const float len_sq = glm::dot(wn, wn);
	return len_sq > 1e-10f ? wn / std::sqrt(len_sq) : glm::vec3(0.0f, 1.0f, 0.0f);
}

RenderBuffers AoiBMesh::build_render_buffers(bool smooth, float crease_angle_deg) const {
	RenderBuffers buf;
	const int32_t f_count = static_cast<int32_t>(faces.size());
	if (f_count == 0 || positions.empty()) return buf;

	const float crease_cos = std::cos(crease_angle_deg * (3.14159265f / 180.0f));
	std::vector<glm::vec3> face_nrms(f_count);
	std::vector<glm::vec3> face_weights(f_count);
	std::vector<std::vector<int32_t>> vert_faces(positions.size());

	for (int32_t fi = 0; fi < f_count; ++fi) {
		const glm::vec3 w = compute_face_weighted_cw(fi);
		const float lsq = glm::dot(w, w);
		face_weights[fi] = w;
		face_nrms[fi] = lsq > 1e-10f ? w / std::sqrt(lsq) : glm::vec3(0.0f, 1.0f, 0.0f);
		if (smooth) {
			const std::vector<int32_t> fv = get_face_verts(fi);
			for (int32_t vi : fv) {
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
				const float u = (i == 1 || i == 2) ? 1.0f : 0.0f;
				const float v = (i >= 2) ? 1.0f : 0.0f;
				buf.uvs.push_back(glm::vec2(u, v));
			}

			if (smooth) {
				glm::vec3 accum(0.0f);
				const glm::vec3& ref_n = face_nrms[fi];
				for (int32_t adj_f : vert_faces[vid]) {
					if (glm::dot(ref_n, face_nrms[adj_f]) >= crease_cos) {
						accum += face_weights[adj_f];
					}
				}
				const float alen = glm::dot(accum, accum);
				buf.normals.push_back(alen > 1e-10f ? accum / std::sqrt(alen) : ref_n);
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

std::vector<glm::vec3> AoiBMesh::build_wire_segments() const {
	std::vector<glm::vec3> lines;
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

std::vector<glm::vec3> AoiBMesh::build_welded_outline_normals() const {
	std::vector<glm::vec3> accum(positions.size(), glm::vec3(0.0f));
	const int32_t f_count = static_cast<int32_t>(faces.size());
	for (int32_t fi = 0; fi < f_count; ++fi) {
		const glm::vec3 w = compute_face_weighted_cw(fi);
		const std::vector<int32_t> fv = get_face_verts(fi);
		for (int32_t vi : fv) {
			accum[vi] += w;
		}
	}
	for (glm::vec3& n : accum) {
		const float lsq = glm::dot(n, n);
		n = lsq > 1e-10f ? n / std::sqrt(lsq) : glm::vec3(0.0f, 1.0f, 0.0f);
	}
	return accum;
}

void AoiBMesh::extract_bvh_triangles(std::vector<float>& out_vec4_tris, std::vector<int32_t>& out_face_map) const {
	out_vec4_tris.clear();
	out_face_map.clear();
	const int32_t f_count = static_cast<int32_t>(faces.size());
	for (int32_t fi = 0; fi < f_count; ++fi) {
		const std::vector<int32_t> fv = get_face_verts(fi);
		const int32_t n = static_cast<int32_t>(fv.size());
		for (int32_t i = 1; i + 1 < n; ++i) {
			const glm::vec3& a = positions[fv[0]];
			const glm::vec3& b = positions[fv[i]];
			const glm::vec3& c = positions[fv[i + 1]];
			out_vec4_tris.push_back(a.x); out_vec4_tris.push_back(a.y); out_vec4_tris.push_back(a.z); out_vec4_tris.push_back(0.0f);
			out_vec4_tris.push_back(b.x); out_vec4_tris.push_back(b.y); out_vec4_tris.push_back(b.z); out_vec4_tris.push_back(0.0f);
			out_vec4_tris.push_back(c.x); out_vec4_tris.push_back(c.y); out_vec4_tris.push_back(c.z); out_vec4_tris.push_back(0.0f);
			out_face_map.push_back(fi);
		}
	}
}

int32_t AoiBMesh::triangle_count() const {
	int32_t tris = 0;
	for (const BMFace& f : faces) {
		if (f.vert_count >= 3) tris += (f.vert_count - 2);
	}
	return tris;
}

size_t AoiBMesh::memory_bytes() const {
	return positions.capacity() * sizeof(glm::vec3)
		+ uvs.capacity() * sizeof(glm::vec2)
		+ verts.capacity() * sizeof(BMVert)
		+ half_edges.capacity() * sizeof(BMHalfEdge)
		+ faces.capacity() * sizeof(BMFace);
}

} // namespace aoi
