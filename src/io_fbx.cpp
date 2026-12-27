#include "ufbx.h"
#include "ufbx_write.h"
#include "engine/io.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <unordered_map>
#include <utility>
#include <vector>

namespace engine {

namespace {

std::string str_from_ufbx(ufbx_string s) {
	return (s.data && s.length > 0u) ? std::string(s.data, s.length) : std::string();
}

Mat4 mat4_from_ufbx(const ufbx_matrix& m) {
	Mat4 r;
	for (int col = 0; col < 3; ++col) {
		r.at(col, 0) = static_cast<float>(m.cols[col].x);
		r.at(col, 1) = static_cast<float>(m.cols[col].y);
		r.at(col, 2) = static_cast<float>(m.cols[col].z);
		r.at(col, 3) = 0.0f;
	}
	r.at(3, 0) = static_cast<float>(m.cols[3].x);
	r.at(3, 1) = static_cast<float>(m.cols[3].y);
	r.at(3, 2) = static_cast<float>(m.cols[3].z);
	r.at(3, 3) = 1.0f;
	return r;
}

std::string lower_ext(const std::string& path) {
	const size_t dot_pos = path.find_last_of('.');
	if (dot_pos == std::string::npos) return {};
	std::string ext = path.substr(dot_pos + 1u);
	for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return ext;
}

Format detect_format_bytes(const uint8_t* data, size_t size) {
	if (size >= 4u && data[0] == 'g' && data[1] == 'l' && data[2] == 'T' && data[3] == 'F') return Format::Glb;
	if (size >= 18u && std::memcmp(data, "Kaydara FBX Binary", 18) == 0) return Format::Fbx;
	size_t i = 0;
	while (i < size && std::isspace(data[i])) ++i;
	if (i < size && data[i] == '{') return Format::Gltf;
	return Format::Obj;
}

Format resolve_format(const std::string& path, Format requested) {
	if (requested != Format::Auto) return requested;
	const std::string ext = lower_ext(path);
	if (ext == "obj") return Format::Obj;
	if (ext == "gltf") return Format::Gltf;
	if (ext == "glb") return Format::Glb;
	if (ext == "fbx") return Format::Fbx;
	return Format::Glb;
}

} // namespace

IOResult import_fbx(const uint8_t* data, size_t size, Scene& out) {
	IOResult res;
	if (!data || size == 0u) {
		res.error = "Empty FBX buffer.";
		return res;
	}

	ufbx_load_opts opts{};
	opts.load_external_files = false;
	opts.ignore_missing_external_files = true;
	opts.clean_skin_weights = true;

	ufbx_error err{};
	ufbx_scene* fs = ufbx_load_memory(data, size, &opts, &err);
	if (!fs) {
		char msg[256] = {};
		ufbx_format_error(msg, sizeof(msg), &err);
		res.error = msg[0] ? msg : "ufbx_load_memory failed.";
		return res;
	}

	// Collect skeleton bones (any node flagged as bone or referenced by a skin cluster)
	std::unordered_map<const ufbx_node*, int32_t> bone_map;
	Armature arm;
	arm.name = "Armature";
	auto ensure_bone = [&](const ufbx_node* node) -> int32_t {
		if (!node) return -1;
		auto it = bone_map.find(node);
		if (it != bone_map.end()) return it->second;
		const int32_t idx = static_cast<int32_t>(arm.bones.size());
		Bone b;
		b.name = str_from_ufbx(node->name);
		if (b.name.empty()) b.name = "Bone_" + std::to_string(idx);
		b.rest_local.position = Vec3(
			static_cast<float>(node->local_transform.translation.x),
			static_cast<float>(node->local_transform.translation.y),
			static_cast<float>(node->local_transform.translation.z)
		);
		b.rest_local.rotation = Quat(
			static_cast<float>(node->local_transform.rotation.x),
			static_cast<float>(node->local_transform.rotation.y),
			static_cast<float>(node->local_transform.rotation.z),
			static_cast<float>(node->local_transform.rotation.w)
		);
		b.rest_local.scale = Vec3(
			static_cast<float>(node->local_transform.scale.x),
			static_cast<float>(node->local_transform.scale.y),
			static_cast<float>(node->local_transform.scale.z)
		);
		arm.bones.push_back(std::move(b));
		bone_map[node] = idx;
		return idx;
	};

	for (size_t ni = 0; ni < fs->nodes.count; ++ni) {
		const ufbx_node* node = fs->nodes.data[ni];
		if (node->bone) ensure_bone(node);
	}
	for (size_t si = 0; si < fs->skin_deformers.count; ++si) {
		const ufbx_skin_deformer* sd = fs->skin_deformers.data[si];
		for (size_t ci = 0; ci < sd->clusters.count; ++ci) {
			const ufbx_skin_cluster* cl = sd->clusters.data[ci];
			if (cl->bone_node) {
				const int32_t bi = ensure_bone(cl->bone_node);
				arm.bones[bi].inverse_bind = mat4_from_ufbx(cl->geometry_to_bone);
			}
		}
	}
	for (const auto& kv : bone_map) {
		if (kv.first->parent && bone_map.count(kv.first->parent)) {
			arm.bones[kv.second].parent = bone_map[kv.first->parent];
		}
	}
	int32_t arm_idx = -1;
	if (!arm.bones.empty()) {
		arm_idx = out.add_armature(std::move(arm));
	}

	// Meshes + Nodes
	std::unordered_map<const ufbx_mesh*, int32_t> mesh_map;
	for (size_t mi = 0; mi < fs->meshes.count; ++mi) {
		const ufbx_mesh* um = fs->meshes.data[mi];
		if (!um || um->faces.count == 0u) continue;
		Mesh mesh;
		mesh.name = str_from_ufbx(um->name);
		if (mesh.name.empty()) mesh.name = "Mesh_" + std::to_string(mi);

		const ufbx_skin_deformer* skin = um->skin_deformers.count > 0u ? um->skin_deformers.data[0] : nullptr;
		std::vector<int32_t> cluster_to_bone;
		if (skin) {
			cluster_to_bone.assign(skin->clusters.count, -1);
			for (size_t ci = 0; ci < skin->clusters.count; ++ci) {
				const ufbx_node* bn = skin->clusters.data[ci]->bone_node;
				if (bn && bone_map.count(bn)) cluster_to_bone[ci] = bone_map[bn];
			}
		}

		std::vector<uint32_t> tri_indices(static_cast<size_t>(um->max_face_triangles) * 3u);
		for (size_t fi = 0; fi < um->faces.count; ++fi) {
			const ufbx_face face = um->faces.data[fi];
			if (face.num_indices < 3u) continue;
			const uint32_t num_tris = ufbx_triangulate_face(tri_indices.data(), tri_indices.size(), um, face);
			for (uint32_t t = 0; t < num_tris; ++t) {
				std::vector<uint32_t> tri(3u);
				for (uint32_t k = 0; k < 3u; ++k) {
					const uint32_t corner = tri_indices[t * 3u + k];
					const ufbx_vec3 p = ufbx_get_vertex_vec3(&um->vertex_position, corner);
					const uint32_t out_vi = static_cast<uint32_t>(mesh.positions.size());
					mesh.positions.emplace_back(static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z));

					if (um->vertex_normal.exists) {
						const ufbx_vec3 n = ufbx_get_vertex_vec3(&um->vertex_normal, corner);
						mesh.normals.emplace_back(static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z));
					} else {
						mesh.normals.emplace_back(0.0f, 1.0f, 0.0f);
					}
					if (um->vertex_uv.exists) {
						const ufbx_vec2 uv = ufbx_get_vertex_vec2(&um->vertex_uv, corner);
						mesh.uvs.emplace_back(static_cast<float>(uv.x), 1.0f - static_cast<float>(uv.y));
					} else {
						mesh.uvs.emplace_back(0.0f, 0.0f);
					}
					mesh.colors.emplace_back(1.0f, 1.0f, 1.0f, 1.0f);

					if (skin) {
						const uint32_t raw_v = um->vertex_indices.data[corner];
						SkinInfluence inf;
						if (raw_v < skin->vertices.count) {
							const ufbx_skin_vertex sv = skin->vertices.data[raw_v];
							const uint32_t take = std::min<uint32_t>(4u, sv.num_weights);
							for (uint32_t w = 0; w < take; ++w) {
								const ufbx_skin_weight sw = skin->weights.data[sv.weight_begin + w];
								if (sw.cluster_index < cluster_to_bone.size() && cluster_to_bone[sw.cluster_index] >= 0) {
									inf.joints[w] = static_cast<uint32_t>(cluster_to_bone[sw.cluster_index]);
									inf.weights[w] = static_cast<float>(sw.weight);
								}
							}
						}
						inf.normalize();
						mesh.influences.push_back(inf);
					}
					tri[k] = out_vi;
				}
				mesh.add_face(tri);
			}
		}
		if (mesh.is_valid()) {
			mesh_map[um] = out.add_mesh(std::move(mesh));
		}
	}

	std::unordered_map<const ufbx_node*, int32_t> obj_map;
	for (size_t ni = 0; ni < fs->nodes.count; ++ni) {
		const ufbx_node* node = fs->nodes.data[ni];
		Object obj;
		obj.name = str_from_ufbx(node->name);
		if (obj.name.empty()) obj.name = "Node_" + std::to_string(ni);
		obj.local.position = Vec3(
			static_cast<float>(node->local_transform.translation.x),
			static_cast<float>(node->local_transform.translation.y),
			static_cast<float>(node->local_transform.translation.z)
		);
		obj.local.rotation = Quat(
			static_cast<float>(node->local_transform.rotation.x),
			static_cast<float>(node->local_transform.rotation.y),
			static_cast<float>(node->local_transform.rotation.z),
			static_cast<float>(node->local_transform.rotation.w)
		);
		obj.local.scale = Vec3(
			static_cast<float>(node->local_transform.scale.x),
			static_cast<float>(node->local_transform.scale.y),
			static_cast<float>(node->local_transform.scale.z)
		);
		if (node->mesh && mesh_map.count(node->mesh)) {
			obj.mesh_index = mesh_map[node->mesh];
			if (arm_idx >= 0) obj.armature_index = arm_idx;
		}
		obj_map[node] = out.add_object(std::move(obj));
	}
	for (const auto& kv : obj_map) {
		if (kv.first->parent && obj_map.count(kv.first->parent)) {
			out.objects[kv.second].parent = obj_map[kv.first->parent];
		}
	}

	// Animation stacks -> Clips (baked cleanly via ufbx)
	for (size_t si = 0; si < fs->anim_stacks.count; ++si) {
		const ufbx_anim_stack* stack = fs->anim_stacks.data[si];
		ufbx_baked_anim* baked = ufbx_bake_anim(fs, stack->anim, nullptr, nullptr);
		if (!baked) continue;
		Clip clip;
		clip.name = str_from_ufbx(stack->name);
		if (clip.name.empty()) clip.name = "Take_" + std::to_string(si);

		for (size_t ni = 0; ni < fs->nodes.count; ++ni) {
			ufbx_node* node = fs->nodes.data[ni];
			ufbx_baked_node* bn = ufbx_find_baked_node(baked, node);
			if (!bn) continue;
			const std::string tname = str_from_ufbx(node->name);
			if (tname.empty()) continue;

			if (bn->translation_keys.count > 0u) {
				Channel ch;
				ch.target = tname;
				ch.path = ChannelPath::Translation;
				for (size_t k = 0; k < bn->translation_keys.count; ++k) {
					const auto& tk = bn->translation_keys.data[k];
					ch.vec3_keys.push_back({static_cast<float>(tk.time), Vec3(static_cast<float>(tk.value.x), static_cast<float>(tk.value.y), static_cast<float>(tk.value.z)), Vec3(), Vec3()});
				}
				clip.channels.push_back(std::move(ch));
			}
			if (bn->rotation_keys.count > 0u) {
				Channel ch;
				ch.target = tname;
				ch.path = ChannelPath::Rotation;
				for (size_t k = 0; k < bn->rotation_keys.count; ++k) {
					const auto& rk = bn->rotation_keys.data[k];
					ch.quat_keys.push_back({static_cast<float>(rk.time), Quat(static_cast<float>(rk.value.x), static_cast<float>(rk.value.y), static_cast<float>(rk.value.z), static_cast<float>(rk.value.w)), Quat(0,0,0,0), Quat(0,0,0,0)});
				}
				clip.channels.push_back(std::move(ch));
			}
			if (bn->scale_keys.count > 0u) {
				Channel ch;
				ch.target = tname;
				ch.path = ChannelPath::Scale;
				for (size_t k = 0; k < bn->scale_keys.count; ++k) {
					const auto& sk = bn->scale_keys.data[k];
					ch.vec3_keys.push_back({static_cast<float>(sk.time), Vec3(static_cast<float>(sk.value.x), static_cast<float>(sk.value.y), static_cast<float>(sk.value.z)), Vec3(), Vec3()});
				}
				clip.channels.push_back(std::move(ch));
			}
		}
		ufbx_free_baked_anim(baked);
		if (!clip.channels.empty()) {
			clip.sort_and_update_duration();
			out.add_clip(std::move(clip));
		}
	}

	ufbx_free_scene(fs);
	out.update_transforms();
	res.ok = !out.meshes.empty() || !out.armatures.empty() || !out.objects.empty();
	if (!res.ok) res.error = "FBX contains no usable data.";
	return res;
}

IOResult export_fbx(const Scene& scene, std::vector<uint8_t>& out_bytes) {
	IOResult res;
	out_bytes.clear();
	if (scene.meshes.empty()) {
		res.error = "Scene contains no meshes for FBX export.";
		return res;
	}

	ufbxw_scene_opts scene_opts{};
	ufbxw_scene* ws = ufbxw_create_scene(&scene_opts);
	if (!ws) {
		res.error = "ufbxw_create_scene failed.";
		return res;
	}

	// Keep backing arrays alive through ufbxw_save_memory()
	std::vector<std::vector<ufbxw_vec3>> kept_verts;
	std::vector<std::vector<int32_t>> kept_indices;
	std::vector<std::vector<int32_t>> kept_offsets;
	kept_verts.reserve(scene.meshes.size());
	kept_indices.reserve(scene.meshes.size());
	kept_offsets.reserve(scene.meshes.size());

	for (size_t mi = 0; mi < scene.meshes.size(); ++mi) {
		const Mesh& mesh = scene.meshes[mi];
		if (!mesh.is_valid()) continue;

		ufbxw_node node = ufbxw_create_node(ws);
		const std::string name = mesh.name.empty() ? ("Mesh_" + std::to_string(mi)) : mesh.name;
		ufbxw_set_name(ws, node.id, name.c_str());

		for (const Object& obj : scene.objects) {
			if (obj.mesh_index == static_cast<int32_t>(mi)) {
				ufbxw_vec3 pos = {obj.local.position.x, obj.local.position.y, obj.local.position.z};
				ufbxw_node_set_translation(ws, node, pos);
				break;
			}
		}

		std::vector<ufbxw_vec3> verts(mesh.positions.size());
		for (size_t vi = 0; vi < mesh.positions.size(); ++vi) {
			verts[vi] = {mesh.positions[vi].x, mesh.positions[vi].y, mesh.positions[vi].z};
		}
		std::vector<int32_t> indices(mesh.face_indices.size());
		for (size_t k = 0; k < mesh.face_indices.size(); ++k) {
			indices[k] = static_cast<int32_t>(mesh.face_indices[k]);
		}
		std::vector<int32_t> offsets(mesh.face_offsets.size());
		for (size_t k = 0; k < mesh.face_offsets.size(); ++k) {
			offsets[k] = static_cast<int32_t>(mesh.face_offsets[k]);
		}

		kept_verts.push_back(std::move(verts));
		kept_indices.push_back(std::move(indices));
		kept_offsets.push_back(std::move(offsets));

		ufbxw_mesh wm = ufbxw_create_mesh(ws);
		ufbxw_mesh_add_instance(ws, wm, node);
		ufbxw_mesh_set_vertices(ws, wm, ufbxw_view_vec3_array(ws, kept_verts.back().data(), kept_verts.back().size()));
		ufbxw_mesh_set_polygons(
			ws,
			wm,
			ufbxw_view_int_array(ws, kept_indices.back().data(), kept_indices.back().size()),
			ufbxw_view_int_array(ws, kept_offsets.back().data(), kept_offsets.back().size())
		);
	}

	ufbxw_prepare_scene(ws, &ufbxw_default_prepare_opts);

	ufbxw_save_opts save_opts{};
	save_opts.format = UFBXW_SAVE_FORMAT_BINARY;
	save_opts.version = 7500;
	ufbxw_write_buffer buf{};
	ufbxw_error err{};
	const bool ok = ufbxw_save_memory(ws, &buf, &save_opts, &err);
	if (ok && buf.data && buf.size > 0u) {
		const auto* ptr = static_cast<const uint8_t*>(buf.data);
		out_bytes.assign(ptr, ptr + buf.size);
		res.ok = true;
	} else {
		res.error = err.description[0] ? err.description : "ufbxw_save_memory failed.";
	}
	ufbxw_free_write_buffer(buf);
	ufbxw_free_scene(ws);
	return res;
}

IOResult import_memory(const uint8_t* data, size_t size, Format fmt, Scene& out) {
	if (!data || size == 0u) {
		return {false, "Empty input buffer."};
	}
	const Format resolved = (fmt == Format::Auto) ? detect_format_bytes(data, size) : fmt;
	switch (resolved) {
		case Format::Obj:
			return import_obj(std::string(reinterpret_cast<const char*>(data), size), out);
		case Format::Gltf:
		case Format::Glb:
			return import_gltf(data, size, out);
		case Format::Fbx:
			return import_fbx(data, size, out);
		default:
			return {false, "Unsupported import format."};
	}
}

IOResult export_memory(const Scene& scene, Format fmt, std::vector<uint8_t>& out_bytes) {
	out_bytes.clear();
	switch (fmt) {
		case Format::Obj: {
			std::string txt;
			IOResult r = export_obj(scene, txt);
			if (r.ok) out_bytes.assign(txt.begin(), txt.end());
			return r;
		}
		case Format::Gltf:
			return export_gltf(scene, false, out_bytes);
		case Format::Glb:
		case Format::Auto:
			return export_gltf(scene, true, out_bytes);
		case Format::Fbx:
			return export_fbx(scene, out_bytes);
		default:
			return {false, "Unsupported export format."};
	}
}

IOResult import_file(const std::string& path, Scene& out, Format fmt) {
	std::ifstream ifs(path, std::ios::binary | std::ios::ate);
	if (!ifs.is_open()) return {false, "Cannot open input file."};
	const std::streamsize sz = ifs.tellg();
	if (sz <= 0) return {false, "Input file is empty."};
	std::vector<uint8_t> buf(static_cast<size_t>(sz));
	ifs.seekg(0, std::ios::beg);
	if (!ifs.read(reinterpret_cast<char*>(buf.data()), sz)) {
		return {false, "Failed to read input file."};
	}
	return import_memory(buf.data(), buf.size(), resolve_format(path, fmt), out);
}

IOResult export_file(const std::string& path, const Scene& scene, Format fmt) {
	std::vector<uint8_t> buf;
	const IOResult er = export_memory(scene, resolve_format(path, fmt), buf);
	if (!er.ok) return er;
	std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
	if (!ofs.is_open()) return {false, "Cannot open output file."};
	ofs.write(reinterpret_cast<const char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
	if (!ofs.good()) return {false, "Failed to write output file."};
	return {true, {}};
}

} // namespace engine
