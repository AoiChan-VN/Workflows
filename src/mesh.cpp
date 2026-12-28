#include "engine/mesh.h"
#include "meshoptimizer.h"

#include <algorithm>
#include <cmath>

namespace engine {

namespace {

struct PackedVertex {
	Vec3 pos;
	Vec3 nrm;
	Vec2 uv;
	Vec4 color;
	float mask = 0.0f;
	SkinInfluence inf;
};

void pack_trimesh(const TriMesh& tri, const std::vector<float>& masks, std::vector<PackedVertex>& out) {
	const size_t n = tri.positions.size();
	out.resize(n);
	for (size_t i = 0; i < n; ++i) {
		out[i].pos = tri.positions[i];
		out[i].nrm = (i < tri.normals.size()) ? tri.normals[i] : Vec3(0.0f, 1.0f, 0.0f);
		out[i].uv = (i < tri.uvs.size()) ? tri.uvs[i] : Vec2(0.0f, 0.0f);
		out[i].color = (i < tri.colors.size()) ? tri.colors[i] : Vec4(1.0f, 1.0f, 1.0f, 1.0f);
		out[i].mask = (i < masks.size()) ? masks[i] : 0.0f;
		out[i].inf = (i < tri.influences.size()) ? tri.influences[i] : SkinInfluence{};
	}
}

void write_back_mesh(Mesh& mesh, const std::vector<PackedVertex>& verts, const std::vector<unsigned int>& indices) {
	const size_t vc = verts.size();
	mesh.positions.resize(vc);
	mesh.normals.resize(vc);
	mesh.uvs.resize(vc);
	mesh.colors.resize(vc);
	const bool had_mask = !mesh.masks.empty();
	const bool had_skin = !mesh.influences.empty();
	if (had_mask) mesh.masks.resize(vc);
	if (had_skin) mesh.influences.resize(vc);

	for (size_t i = 0; i < vc; ++i) {
		mesh.positions[i] = verts[i].pos;
		mesh.normals[i] = verts[i].nrm;
		mesh.uvs[i] = verts[i].uv;
		mesh.colors[i] = verts[i].color;
		if (had_mask) mesh.masks[i] = verts[i].mask;
		if (had_skin) mesh.influences[i] = verts[i].inf;
	}

	mesh.face_indices.clear();
	mesh.face_offsets.clear();
	mesh.face_offsets.push_back(0u);
	mesh.face_indices.reserve(indices.size());
	for (size_t i = 0; i + 2u < indices.size(); i += 3u) {
		mesh.face_indices.push_back(static_cast<uint32_t>(indices[i]));
		mesh.face_indices.push_back(static_cast<uint32_t>(indices[i + 1u]));
		mesh.face_indices.push_back(static_cast<uint32_t>(indices[i + 2u]));
		mesh.face_offsets.push_back(static_cast<uint32_t>(mesh.face_indices.size()));
	}
}

} // namespace

void SkinInfluence::normalize() {
	float sum = 0.0f;
	for (int i = 0; i < 4; ++i) {
		if (weights[i] < 0.0f || !std::isfinite(weights[i])) weights[i] = 0.0f;
		sum += weights[i];
	}
	if (sum > k_eps) {
		const float inv = 1.0f / sum;
		for (int i = 0; i < 4; ++i) weights[i] *= inv;
	} else {
		weights[0] = 1.0f;
		weights[1] = weights[2] = weights[3] = 0.0f;
	}
}

void Mesh::clear() {
	positions.clear();
	normals.clear();
	uvs.clear();
	colors.clear();
	masks.clear();
	influences.clear();
	face_indices.clear();
	face_offsets.clear();
	shape_keys.clear();
}

void Mesh::add_face(const std::vector<uint32_t>& verts) {
	if (verts.size() < 3u) return;
	if (face_offsets.empty()) face_offsets.push_back(0u);
	for (uint32_t v : verts) face_indices.push_back(v);
	face_offsets.push_back(static_cast<uint32_t>(face_indices.size()));
}

void Mesh::recompute_normals() {
	normals.assign(positions.size(), Vec3(0.0f, 0.0f, 0.0f));
	const size_t fc = face_count();
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t start = face_offsets[fi];
		const uint32_t end = face_offsets[fi + 1u];
		if (end < start + 3u) continue;
		const uint32_t i0 = face_indices[start];
		if (i0 >= positions.size()) continue;
		for (uint32_t k = start + 1u; k + 1u < end; ++k) {
			const uint32_t i1 = face_indices[k];
			const uint32_t i2 = face_indices[k + 1u];
			if (i1 >= positions.size() || i2 >= positions.size()) continue;
			const Vec3 n = cross(positions[i1] - positions[i0], positions[i2] - positions[i0]);
			normals[i0] += n;
			normals[i1] += n;
			normals[i2] += n;
		}
	}
	for (Vec3& n : normals) n = normalize_safe(n);
}

TriMesh Mesh::triangulate() const {
	TriMesh out;
	out.positions = positions;
	out.normals = normals;
	out.uvs = uvs;
	out.colors = colors;
	out.influences = influences;
	if (out.normals.size() != out.positions.size()) {
		Mesh copy = *this;
		copy.recompute_normals();
		out.normals = std::move(copy.normals);
	}
	if (out.uvs.size() != out.positions.size()) out.uvs.resize(out.positions.size(), Vec2(0.0f, 0.0f));
	if (out.colors.size() != out.positions.size()) out.colors.resize(out.positions.size(), Vec4(1.0f, 1.0f, 1.0f, 1.0f));

	const size_t fc = face_count();
	for (size_t fi = 0; fi < fc; ++fi) {
		const uint32_t start = face_offsets[fi];
		const uint32_t end = face_offsets[fi + 1u];
		if (end < start + 3u) continue;
		const uint32_t i0 = face_indices[start];
		if (i0 >= out.positions.size()) continue;
		for (uint32_t k = start + 1u; k + 1u < end; ++k) {
			const uint32_t i1 = face_indices[k];
			const uint32_t i2 = face_indices[k + 1u];
			if (i1 >= out.positions.size() || i2 >= out.positions.size()) continue;
			out.indices.push_back(i0);
			out.indices.push_back(i1);
			out.indices.push_back(i2);
		}
	}
	return out;
}

bool Mesh::optimize() {
	const TriMesh tri = triangulate();
	if (tri.positions.empty() || tri.indices.size() < 3u) return false;

	std::vector<PackedVertex> src_verts;
	pack_trimesh(tri, masks, src_verts);
	std::vector<unsigned int> src_idx(tri.indices.begin(), tri.indices.end());

	std::vector<unsigned int> remap(src_verts.size());
	const size_t unique = meshopt_generateVertexRemap(
		remap.data(), src_idx.data(), src_idx.size(),
		src_verts.data(), src_verts.size(), sizeof(PackedVertex)
	);

	std::vector<unsigned int> opt_idx(src_idx.size());
	std::vector<PackedVertex> opt_verts(unique);
	meshopt_remapIndexBuffer(opt_idx.data(), src_idx.data(), src_idx.size(), remap.data());
	meshopt_remapVertexBuffer(opt_verts.data(), src_verts.data(), src_verts.size(), sizeof(PackedVertex), remap.data());

	meshopt_optimizeVertexCache(opt_idx.data(), opt_idx.data(), opt_idx.size(), unique);
	meshopt_optimizeOverdraw(
		opt_idx.data(), opt_idx.data(), opt_idx.size(),
		&opt_verts[0].pos.x, unique, sizeof(PackedVertex), 1.05f
	);

	std::vector<unsigned int> fetch_remap(unique);
	const size_t final_v = meshopt_optimizeVertexFetchRemap(
		fetch_remap.data(), opt_idx.data(), opt_idx.size(), unique
	);
	meshopt_remapIndexBuffer(opt_idx.data(), opt_idx.data(), opt_idx.size(), fetch_remap.data());
	std::vector<PackedVertex> final_verts(final_v);
	meshopt_remapVertexBuffer(final_verts.data(), opt_verts.data(), unique, sizeof(PackedVertex), fetch_remap.data());

	write_back_mesh(*this, final_verts, opt_idx);
	return true;
}

bool Mesh::simplify(float target_ratio, float target_error) {
	const TriMesh tri = triangulate();
	if (tri.positions.empty() || tri.indices.size() < 3u) return false;

	std::vector<PackedVertex> verts;
	pack_trimesh(tri, masks, verts);
	std::vector<unsigned int> idx(tri.indices.begin(), tri.indices.end());

	const float ratio = clampf(target_ratio, 0.05f, 1.0f);
	const size_t target_tris = std::max<size_t>(1u, static_cast<size_t>(static_cast<float>(idx.size() / 3u) * ratio));
	std::vector<unsigned int> out_idx(idx.size());

	const size_t out_count = meshopt_simplify(
		out_idx.data(), idx.data(), idx.size(),
		&verts[0].pos.x, verts.size(), sizeof(PackedVertex),
		target_tris * 3u, std::max(0.0f, target_error), 0u, nullptr
	);
	if (out_count < 3u) return false;
	out_idx.resize(out_count);

	std::vector<unsigned int> fetch_remap(verts.size());
	const size_t compact = meshopt_optimizeVertexFetchRemap(
		fetch_remap.data(), out_idx.data(), out_idx.size(), verts.size()
	);
	meshopt_remapIndexBuffer(out_idx.data(), out_idx.data(), out_idx.size(), fetch_remap.data());
	std::vector<PackedVertex> compact_verts(compact);
	meshopt_remapVertexBuffer(compact_verts.data(), verts.data(), verts.size(), sizeof(PackedVertex), fetch_remap.data());

	write_back_mesh(*this, compact_verts, out_idx);
	return true;
}

bool Mesh::spatial_sort() {
	const TriMesh tri = triangulate();
	if (tri.positions.empty() || tri.indices.size() < 3u) return false;

	std::vector<PackedVertex> verts;
	pack_trimesh(tri, masks, verts);
	std::vector<unsigned int> idx(tri.indices.begin(), tri.indices.end());
	std::vector<unsigned int> sorted(idx.size());

	meshopt_spatialSortTriangles(
		sorted.data(), idx.data(), idx.size(),
		&verts[0].pos.x, verts.size(), sizeof(PackedVertex)
	);
	write_back_mesh(*this, verts, sorted);
	return true;
}

Mesh Mesh::make_plane(float size) {
	Mesh m;
	m.name = "Plane";
	const float h = size * 0.5f;
	m.positions = {Vec3(-h, 0.0f, -h), Vec3(h, 0.0f, -h), Vec3(h, 0.0f, h), Vec3(-h, 0.0f, h)};
	m.uvs = {Vec2(0.0f, 0.0f), Vec2(1.0f, 0.0f), Vec2(1.0f, 1.0f), Vec2(0.0f, 1.0f)};
	m.colors.assign(4, Vec4(1.0f, 1.0f, 1.0f, 1.0f));
	m.masks.assign(4, 0.0f);
	m.add_face({0u, 3u, 2u, 1u});
	m.recompute_normals();
	return m;
}

Mesh Mesh::make_cube(float size) {
	Mesh m;
	m.name = "Cube";
	const float h = size * 0.5f;
	m.positions = {
		Vec3(-h, -h,  h), Vec3( h, -h,  h), Vec3( h,  h,  h), Vec3(-h,  h,  h),
		Vec3(-h, -h, -h), Vec3( h, -h, -h), Vec3( h,  h, -h), Vec3(-h,  h, -h)
	};
	m.uvs = {
		Vec2(0,0), Vec2(1,0), Vec2(1,1), Vec2(0,1),
		Vec2(0,0), Vec2(1,0), Vec2(1,1), Vec2(0,1)
	};
	m.colors.assign(8, Vec4(1.0f, 1.0f, 1.0f, 1.0f));
	m.masks.assign(8, 0.0f);
	m.add_face({0u, 1u, 2u, 3u});
	m.add_face({5u, 4u, 7u, 6u});
	m.add_face({4u, 0u, 3u, 7u});
	m.add_face({1u, 5u, 6u, 2u});
	m.add_face({3u, 2u, 6u, 7u});
	m.add_face({4u, 5u, 1u, 0u});
	m.recompute_normals();
	return m;
}

Mesh Mesh::make_sphere(float radius, uint32_t segments, uint32_t rings) {
	Mesh m;
	m.name = "Sphere";
	segments = std::max(segments, 4u);
	rings = std::max(rings, 3u);
	for (uint32_t y = 0; y <= rings; ++y) {
		const float v = static_cast<float>(y) / static_cast<float>(rings);
		const float phi = v * k_pi;
		for (uint32_t x = 0; x <= segments; ++x) {
			const float u = static_cast<float>(x) / static_cast<float>(segments);
			const float theta = u * 2.0f * k_pi;
			const Vec3 n(
				std::sin(phi) * std::cos(theta),
				std::cos(phi),
				std::sin(phi) * std::sin(theta)
			);
			m.positions.push_back(n * radius);
			m.normals.push_back(n);
			m.uvs.push_back(Vec2(u, v));
			m.colors.push_back(Vec4(1.0f, 1.0f, 1.0f, 1.0f));
			m.masks.push_back(0.0f);
		}
	}
	const uint32_t stride = segments + 1u;
	for (uint32_t y = 0; y < rings; ++y) {
		for (uint32_t x = 0; x < segments; ++x) {
			const uint32_t a = y * stride + x;
			const uint32_t b = a + 1u;
			const uint32_t c = a + stride;
			const uint32_t d = c + 1u;
			m.add_face({a, c, d, b});
		}
	}
	return m;
}

} // namespace engine
