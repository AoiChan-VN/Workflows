#define TINYOBJLOADER_DISABLE_FAST_FLOAT
#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"

#include "engine/io.h"

#include <cstring>
#include <sstream>
#include <vector>

namespace engine {

namespace {

void stb_write_vec_cb(void* ctx, void* data, int size) {
	if (!ctx || !data || size <= 0) return;
	auto* vec = static_cast<std::vector<uint8_t>*>(ctx);
	const auto* bytes = static_cast<const uint8_t*>(data);
	vec->insert(vec->end(), bytes, bytes + size);
}

} // namespace

IOResult import_obj(const std::string& text, Scene& out) {
	IOResult res;
	if (text.empty()) {
		res.error = "Empty OBJ buffer.";
		return res;
	}

	tinyobj::ObjReaderConfig cfg;
	cfg.triangulate = false;
	cfg.vertex_color = true;
	tinyobj::ObjReader reader;
	if (!reader.ParseFromString(text, "", cfg)) {
		res.error = reader.Error().empty() ? "Failed to parse OBJ." : reader.Error();
		return res;
	}

	const tinyobj::attrib_t& attrib = reader.GetAttrib();
	const auto& shapes = reader.GetShapes();
	if (attrib.vertices.empty() || shapes.empty()) {
		res.error = "OBJ contains no geometry.";
		return res;
	}

	for (const tinyobj::shape_t& shape : shapes) {
		Mesh mesh;
		mesh.name = shape.name.empty() ? "Mesh" : shape.name;
		const size_t vc = attrib.vertices.size() / 3u;
		mesh.positions.resize(vc);
		for (size_t i = 0; i < vc; ++i) {
			mesh.positions[i] = Vec3(
				attrib.vertices[i * 3u],
				attrib.vertices[i * 3u + 1u],
				attrib.vertices[i * 3u + 2u]
			);
		}
		mesh.uvs.assign(vc, Vec2(0.0f, 0.0f));
		mesh.colors.assign(vc, Vec4(1.0f, 1.0f, 1.0f, 1.0f));
		mesh.masks.assign(vc, 0.0f);
		if (attrib.colors.size() >= vc * 3u) {
			for (size_t i = 0; i < vc; ++i) {
				mesh.colors[i] = Vec4(attrib.colors[i * 3u], attrib.colors[i * 3u + 1u], attrib.colors[i * 3u + 2u], 1.0f);
			}
		}

		size_t offset = 0;
		for (size_t fv : shape.mesh.num_face_vertices) {
			if (fv >= 3u) {
				std::vector<uint32_t> face;
				face.reserve(fv);
				for (size_t k = 0; k < fv; ++k) {
					const tinyobj::index_t idx = shape.mesh.indices[offset + k];
					if (idx.vertex_index >= 0 && static_cast<size_t>(idx.vertex_index) < vc) {
						const uint32_t vi = static_cast<uint32_t>(idx.vertex_index);
						face.push_back(vi);
						if (idx.texcoord_index >= 0 && static_cast<size_t>(idx.texcoord_index * 2 + 1) < attrib.texcoords.size()) {
							mesh.uvs[vi] = Vec2(attrib.texcoords[idx.texcoord_index * 2], 1.0f - attrib.texcoords[idx.texcoord_index * 2 + 1]);
						}
					}
				}
				if (face.size() >= 3u) mesh.add_face(face);
			}
			offset += fv;
		}

		if (mesh.is_valid()) {
			mesh.recompute_normals();
			Object obj;
			obj.name = mesh.name;
			obj.mesh_index = out.add_mesh(std::move(mesh));
			out.add_object(std::move(obj));
		}
	}

	res.ok = !out.meshes.empty();
	if (!res.ok) res.error = "OBJ produced no valid faces.";
	return res;
}

IOResult export_obj(const Scene& scene, std::string& out_text) {
	IOResult res;
	std::ostringstream ss;
	ss << "# Engine OBJ Export\n";
	uint32_t v_base = 1u;

	for (const Mesh& mesh : scene.meshes) {
		if (!mesh.is_valid()) continue;
		ss << "o " << (mesh.name.empty() ? "Mesh" : mesh.name) << "\n";
		for (const Vec3& p : mesh.positions) ss << "v " << p.x << " " << p.y << " " << p.z << "\n";
		const bool has_uv = mesh.uvs.size() == mesh.positions.size();
		if (has_uv) {
			for (const Vec2& uv : mesh.uvs) ss << "vt " << uv.x << " " << (1.0f - uv.y) << "\n";
		}
		const size_t fc = mesh.face_count();
		for (size_t fi = 0; fi < fc; ++fi) {
			const uint32_t start = mesh.face_offsets[fi];
			const uint32_t end = mesh.face_offsets[fi + 1u];
			if (end < start + 3u) continue;
			ss << "f";
			for (uint32_t k = start; k < end; ++k) {
				const uint32_t idx = mesh.face_indices[k] + v_base;
				if (has_uv) ss << " " << idx << "/" << idx;
				else ss << " " << idx;
			}
			ss << "\n";
		}
		v_base += static_cast<uint32_t>(mesh.positions.size());
	}

	out_text = ss.str();
	res.ok = (v_base > 1u);
	if (!res.ok) res.error = "Scene has no valid meshes to export.";
	return res;
}

IOResult decode_image(const uint8_t* data, size_t size, ImageData& out_img) {
	if (!data || size == 0u || size > 64u * 1024u * 1024u) {
		return {false, "Invalid image buffer."};
	}
	int w = 0, h = 0, comp = 0;
	stbi_uc* pixels = stbi_load_from_memory(data, static_cast<int>(size), &w, &h, &comp, 4);
	if (!pixels || w <= 0 || h <= 0) {
		return {false, stbi_failure_reason() ? stbi_failure_reason() : "Failed to decode image."};
	}
	const size_t bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * 4u;
	out_img.width = static_cast<uint32_t>(w);
	out_img.height = static_cast<uint32_t>(h);
	out_img.channels = 4u;
	out_img.rgba.assign(pixels, pixels + bytes);
	stbi_image_free(pixels);
	return {true, {}};
}

IOResult encode_png(const ImageData& img, std::vector<uint8_t>& out_bytes) {
	out_bytes.clear();
	if (img.width == 0u || img.height == 0u || img.rgba.size() < static_cast<size_t>(img.width) * img.height * 4u) {
		return {false, "Invalid RGBA image data."};
	}
	const int ok = stbi_write_png_to_func(
		stb_write_vec_cb, &out_bytes,
		static_cast<int>(img.width), static_cast<int>(img.height), 4,
		img.rgba.data(), static_cast<int>(img.width * 4u)
	);
	return {ok != 0 && !out_bytes.empty(), ok ? std::string() : "Failed to encode PNG."};
}

} // namespace engine
