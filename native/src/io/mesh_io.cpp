#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"
#define CGLTF_IMPLEMENTATION
#define CGLTF_WRITE_IMPLEMENTATION
#include "cgltf_write.h"
#include "meshoptimizer.h"
#include "io/aoi_mesh_io.h"

#include <sstream>
#include <vector>

namespace aoi {

bool AoiMeshIO::parse_obj_from_memory(const std::string& obj_text, AoiBMesh& out_mesh) {
	tinyobj::ObjReaderConfig config;
	config.triangulate = false;
	config.vertex_color = false;
	tinyobj::ObjReader reader;
	if (!reader.ParseFromString(obj_text, "", config)) {
		return false;
	}

	const tinyobj::attrib_t& attrib = reader.GetAttrib();
	const auto& shapes = reader.GetShapes();
	if (attrib.vertices.empty() || shapes.empty()) return false;

	std::vector<glm::vec3> pos;
	pos.reserve(attrib.vertices.size() / 3);
	for (size_t i = 0; i + 2 < attrib.vertices.size(); i += 3) {
		pos.emplace_back(attrib.vertices[i], attrib.vertices[i + 1], attrib.vertices[i + 2]);
	}
	std::vector<glm::vec2> uvs(pos.size(), glm::vec2(0.0f));
	std::vector<std::vector<int32_t>> polys;

	for (const tinyobj::shape_t& shape : shapes) {
		size_t idx_offset = 0;
		for (size_t fv : shape.mesh.num_face_vertices) {
			if (fv >= 3) {
				std::vector<int32_t> face;
				face.reserve(fv);
				// Flip polygon winding to match Godot Clockwise front faces
				for (size_t v = fv; v > 0; --v) {
					const tinyobj::index_t idx = shape.mesh.indices[idx_offset + (v - 1)];
					if (idx.vertex_index >= 0 && idx.vertex_index < static_cast<int>(pos.size())) {
						face.push_back(idx.vertex_index);
						if (idx.texcoord_index >= 0 && static_cast<size_t>(idx.texcoord_index * 2 + 1) < attrib.texcoords.size()) {
							uvs[idx.vertex_index] = glm::vec2(
								attrib.texcoords[idx.texcoord_index * 2],
								1.0f - attrib.texcoords[idx.texcoord_index * 2 + 1]
							);
						}
					}
				}
				if (face.size() >= 3) polys.push_back(std::move(face));
			}
			idx_offset += fv;
		}
	}

	if (polys.empty()) return false;
	out_mesh.build_from_polygons(pos, uvs, polys);
	return true;
}

std::string AoiMeshIO::serialize_obj_to_memory(const AoiBMesh& mesh) {
	std::ostringstream ss;
	ss << "# AOI Studio Native OBJ Export\n";
	for (const glm::vec3& p : mesh.positions) {
		ss << "v " << p.x << " " << p.y << " " << p.z << "\n";
	}
	for (const glm::vec2& uv : mesh.uvs) {
		ss << "vt " << uv.x << " " << (1.0f - uv.y) << "\n";
	}
	for (size_t fi = 0; fi < mesh.faces.size(); ++fi) {
		const std::vector<int32_t> fv = mesh.get_face_verts(static_cast<int32_t>(fi));
		if (fv.size() < 3) continue;
		ss << "f";
		// Flip back from Godot CW to standard OBJ CCW
		for (size_t i = fv.size(); i > 0; --i) {
			const int32_t obj_idx = fv[i - 1] + 1;
			ss << " " << obj_idx << "/" << obj_idx;
		}
		ss << "\n";
	}
	return ss.str();
}

bool AoiMeshIO::optimize_mesh_topology(AoiBMesh& mesh) {
	const RenderBuffers raw = mesh.build_render_buffers(true, 42.0f);
	if (raw.indices.empty() || raw.vertices.empty()) return false;

	const size_t idx_count = raw.indices.size();
	std::vector<unsigned int> u_indices(idx_count);
	for (size_t i = 0; i < idx_count; ++i) {
		u_indices[i] = static_cast<unsigned int>(raw.indices[i]);
	}

	std::vector<unsigned int> opt_indices(idx_count);
	meshopt_optimizeVertexCache(opt_indices.data(), u_indices.data(), idx_count, raw.vertices.size());

	std::vector<std::vector<int32_t>> opt_tris;
	opt_tris.reserve(idx_count / 3);
	for (size_t i = 0; i + 2 < idx_count; i += 3) {
		opt_tris.push_back({
			static_cast<int32_t>(opt_indices[i]),
			static_cast<int32_t>(opt_indices[i + 1]),
			static_cast<int32_t>(opt_indices[i + 2])
		});
	}
	mesh.build_from_polygons(raw.vertices, raw.uvs, opt_tris);
	return true;
}

} // namespace aoi
