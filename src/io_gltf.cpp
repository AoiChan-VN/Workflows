#define CGLTF_IMPLEMENTATION
#define CGLTF_WRITE_IMPLEMENTATION
#include "cgltf_write.h"
#include "engine/io.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

namespace engine {

namespace {

constexpr size_t k_max_gltf_bytes = 256u * 1024u * 1024u;
constexpr uint32_t k_glb_magic = 0x46546C67u;
constexpr uint32_t k_glb_chunk_json = 0x4E4F534Au;
constexpr uint32_t k_glb_chunk_bin = 0x004E4942u;

size_t align_up_4(size_t n) {
	return (n + 3u) & ~static_cast<size_t>(3u);
}

void append_u32_le(std::vector<uint8_t>& out, uint32_t v) {
	out.push_back(static_cast<uint8_t>(v & 0xFFu));
	out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
	out.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
	out.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
}

size_t append_bin(std::vector<uint8_t>& bin, const void* data, size_t size) {
	while ((bin.size() & 3u) != 0u) bin.push_back(0u);
	const size_t offset = bin.size();
	const auto* bytes = static_cast<const uint8_t*>(data);
	bin.insert(bin.end(), bytes, bytes + size);
	return offset;
}

std::string base64_encode(const uint8_t* data, size_t len) {
	static const char k_tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string out;
	out.reserve(((len + 2u) / 3u) * 4u);
	for (size_t i = 0; i < len; i += 3u) {
		const uint32_t n0 = data[i];
		const uint32_t n1 = (i + 1u < len) ? data[i + 1u] : 0u;
		const uint32_t n2 = (i + 2u < len) ? data[i + 2u] : 0u;
		const uint32_t tr = (n0 << 16) | (n1 << 8) | n2;
		out.push_back(k_tbl[(tr >> 18) & 0x3Fu]);
		out.push_back(k_tbl[(tr >> 12) & 0x3Fu]);
		out.push_back((i + 1u < len) ? k_tbl[(tr >> 6) & 0x3Fu] : '=');
		out.push_back((i + 2u < len) ? k_tbl[tr & 0x3Fu] : '=');
	}
	return out;
}

size_t comp_size_bytes(cgltf_component_type t) {
	switch (t) {
		case cgltf_component_type_r_8:
		case cgltf_component_type_r_8u: return 1u;
		case cgltf_component_type_r_16:
		case cgltf_component_type_r_16u: return 2u;
		case cgltf_component_type_r_32u:
		case cgltf_component_type_r_32f: return 4u;
		default: return 0u;
	}
}

bool validate_buffers(const cgltf_data* doc) {
	size_t total = 0;
	for (cgltf_size i = 0; i < doc->buffers_count; ++i) {
		const cgltf_buffer& buf = doc->buffers[i];
		if (buf.size > k_max_gltf_bytes || buf.size > k_max_gltf_bytes - total) return false;
		total += static_cast<size_t>(buf.size);
		if (buf.uri == nullptr) continue;
		if (std::strncmp(buf.uri, "data:", 5) != 0) return false;
		const char* comma = std::strchr(buf.uri, ',');
		if (!comma) return false;
		const size_t max_decoded = (std::strlen(comma + 1) / 4u + 1u) * 3u;
		if (buf.size > max_decoded) return false;
	}
	return true;
}

bool validate_accessor(const cgltf_accessor* acc) {
	if (!acc || acc->is_sparse || !acc->buffer_view) return false;
	const cgltf_buffer_view* bv = acc->buffer_view;
	if (!bv->buffer || !bv->buffer->data) return false;
	const size_t cs = comp_size_bytes(acc->component_type);
	const size_t nc = cgltf_num_components(acc->type);
	if (cs == 0u || nc == 0u || nc > std::numeric_limits<size_t>::max() / cs) return false;
	const size_t es = cs * nc;
	const size_t stride = (bv->stride != 0u) ? static_cast<size_t>(bv->stride) : es;
	if (stride < es || (stride % cs) != 0u) return false;
	if (bv->offset > std::numeric_limits<size_t>::max() - acc->offset) return false;
	if (((bv->offset + acc->offset) % cs) != 0u) return false;
	if (acc->count > 0u) {
		const size_t steps = static_cast<size_t>(acc->count - 1u);
		if (steps > std::numeric_limits<size_t>::max() / stride) return false;
		const size_t span = steps * stride + es;
		if (acc->offset > bv->size || span > bv->size - acc->offset) return false;
	}
	return bv->offset <= bv->buffer->size && bv->size <= bv->buffer->size - bv->offset;
}

struct AccDesc {
	size_t byte_offset = 0;
	size_t byte_size = 0;
	size_t count = 0;
	cgltf_buffer_view_type view_type = cgltf_buffer_view_type_invalid;
	cgltf_component_type comp_type = cgltf_component_type_r_32f;
	cgltf_type type = cgltf_type_vec3;
	bool has_bounds = false;
	float min_v[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	float max_v[4] = {0.0f, 0.0f, 0.0f, 0.0f};
};

} // namespace

IOResult import_gltf(const uint8_t* data, size_t size, Scene& out) {
	IOResult res;
	if (!data || size == 0u || size > k_max_gltf_bytes) {
		res.error = "Invalid glTF/GLB buffer size.";
		return res;
	}

	cgltf_options opts{};
	cgltf_data* doc = nullptr;
	if (cgltf_parse(&opts, data, size, &doc) != cgltf_result_success || !doc) {
		res.error = "cgltf_parse failed.";
		return res;
	}
	if (!validate_buffers(doc)) {
		cgltf_free(doc);
		res.error = "glTF buffer validation failed.";
		return res;
	}
	if (cgltf_load_buffers(&opts, doc, nullptr) != cgltf_result_success) {
		cgltf_free(doc);
		res.error = "cgltf_load_buffers failed.";
		return res;
	}

	// Materials
	std::unordered_map<const cgltf_material*, int32_t> mat_map;
	for (cgltf_size i = 0; i < doc->materials_count; ++i) {
		const cgltf_material& gm = doc->materials[i];
		Material m;
		m.name = gm.name ? gm.name : ("Mat_" + std::to_string(i));
		if (gm.has_pbr_metallic_roughness) {
			const auto& pbr = gm.pbr_metallic_roughness;
			m.base_color = Vec4(pbr.base_color_factor[0], pbr.base_color_factor[1], pbr.base_color_factor[2], pbr.base_color_factor[3]);
			m.metallic = pbr.metallic_factor;
			m.roughness = pbr.roughness_factor;
		}
		mat_map[&gm] = out.add_material(std::move(m));
	}

	// Meshes
	std::unordered_map<const cgltf_mesh*, int32_t> mesh_map;
	for (cgltf_size mi = 0; mi < doc->meshes_count; ++mi) {
		const cgltf_mesh& gm = doc->meshes[mi];
		Mesh mesh;
		mesh.name = gm.name ? gm.name : ("Mesh_" + std::to_string(mi));
		bool any_skin = false;

		for (cgltf_size pi = 0; pi < gm.primitives_count; ++pi) {
			const cgltf_primitive& prim = gm.primitives[pi];
			if (prim.type != cgltf_primitive_type_triangles) continue;
			if (prim.material && mat_map.count(prim.material)) {
				mesh.material_index = mat_map[prim.material];
			}

			const cgltf_accessor* acc_pos = nullptr;
			const cgltf_accessor* acc_nrm = nullptr;
			const cgltf_accessor* acc_uv = nullptr;
			const cgltf_accessor* acc_col = nullptr;
			const cgltf_accessor* acc_jnt = nullptr;
			const cgltf_accessor* acc_wgt = nullptr;

			for (cgltf_size ai = 0; ai < prim.attributes_count; ++ai) {
				const cgltf_attribute& a = prim.attributes[ai];
				if (a.type == cgltf_attribute_type_position) acc_pos = a.data;
				else if (a.type == cgltf_attribute_type_normal) acc_nrm = a.data;
				else if (a.type == cgltf_attribute_type_texcoord && a.index == 0) acc_uv = a.data;
				else if (a.type == cgltf_attribute_type_color && a.index == 0) acc_col = a.data;
				else if (a.type == cgltf_attribute_type_joints && a.index == 0) acc_jnt = a.data;
				else if (a.type == cgltf_attribute_type_weights && a.index == 0) acc_wgt = a.data;
			}
			if (!validate_accessor(acc_pos) || acc_pos->type != cgltf_type_vec3) continue;

			const bool has_nrm = validate_accessor(acc_nrm) && acc_nrm->type == cgltf_type_vec3 && acc_nrm->count == acc_pos->count;
			const bool has_uv = validate_accessor(acc_uv) && acc_uv->type == cgltf_type_vec2 && acc_uv->count == acc_pos->count;
			const bool has_col = validate_accessor(acc_col) && (acc_col->type == cgltf_type_vec3 || acc_col->type == cgltf_type_vec4) && acc_col->count == acc_pos->count;
			const bool has_skin = validate_accessor(acc_jnt) && validate_accessor(acc_wgt)
				&& acc_jnt->type == cgltf_type_vec4 && acc_wgt->type == cgltf_type_vec4
				&& acc_jnt->count == acc_pos->count && acc_wgt->count == acc_pos->count;
			if (has_skin) any_skin = true;

			const uint32_t base_v = static_cast<uint32_t>(mesh.positions.size());
			for (cgltf_size vi = 0; vi < acc_pos->count; ++vi) {
				float p[3] = {0, 0, 0};
				cgltf_accessor_read_float(acc_pos, vi, p, 3);
				mesh.positions.emplace_back(p[0], p[1], p[2]);

				if (has_nrm) {
					float n[3] = {0, 1, 0};
					cgltf_accessor_read_float(acc_nrm, vi, n, 3);
					mesh.normals.emplace_back(n[0], n[1], n[2]);
				} else {
					mesh.normals.emplace_back(0.0f, 1.0f, 0.0f);
				}

				if (has_uv) {
					float uv[2] = {0, 0};
					cgltf_accessor_read_float(acc_uv, vi, uv, 2);
					mesh.uvs.emplace_back(uv[0], uv[1]);
				} else {
					mesh.uvs.emplace_back(0.0f, 0.0f);
				}

				if (has_col) {
					float col[4] = {1, 1, 1, 1};
					cgltf_accessor_read_float(acc_col, vi, col, acc_col->type == cgltf_type_vec4 ? 4 : 3);
					mesh.colors.emplace_back(col[0], col[1], col[2], col[3]);
				} else {
					mesh.colors.emplace_back(1.0f, 1.0f, 1.0f, 1.0f);
				}

				if (has_skin) {
					cgltf_uint j[4] = {0, 0, 0, 0};
					float w[4] = {0, 0, 0, 0};
					cgltf_accessor_read_uint(acc_jnt, vi, j, 4);
					cgltf_accessor_read_float(acc_wgt, vi, w, 4);
					SkinInfluence inf;
					for (int k = 0; k < 4; ++k) {
						inf.joints[k] = static_cast<uint32_t>(j[k]);
						inf.weights[k] = w[k];
					}
					inf.normalize();
					mesh.influences.push_back(inf);
				} else if (any_skin) {
					mesh.influences.push_back(SkinInfluence{});
				}
			}
			if (any_skin && mesh.influences.size() < mesh.positions.size()) {
				mesh.influences.resize(mesh.positions.size());
			}

			if (prim.indices) {
				if (!validate_accessor(prim.indices) || prim.indices->type != cgltf_type_scalar) continue;
				for (cgltf_size ii = 0; ii + 2u < prim.indices->count; ii += 3u) {
					const cgltf_size a = cgltf_accessor_read_index(prim.indices, ii);
					const cgltf_size b = cgltf_accessor_read_index(prim.indices, ii + 1u);
					const cgltf_size c = cgltf_accessor_read_index(prim.indices, ii + 2u);
					if (a < acc_pos->count && b < acc_pos->count && c < acc_pos->count) {
						mesh.add_face({
							base_v + static_cast<uint32_t>(a),
							base_v + static_cast<uint32_t>(b),
							base_v + static_cast<uint32_t>(c)
						});
					}
				}
			} else {
				for (cgltf_size vi = 0; vi + 2u < acc_pos->count; vi += 3u) {
					mesh.add_face({
						base_v + static_cast<uint32_t>(vi),
						base_v + static_cast<uint32_t>(vi + 1u),
						base_v + static_cast<uint32_t>(vi + 2u)
					});
				}
			}
		}

		if (mesh.is_valid()) {
			if (mesh.normals.size() != mesh.positions.size()) mesh.recompute_normals();
			mesh_map[&gm] = out.add_mesh(std::move(mesh));
		}
	}

	// Skins -> Armatures
	std::unordered_map<const cgltf_skin*, int32_t> skin_map;
	std::unordered_map<const cgltf_node*, std::string> joint_name_map;
	for (cgltf_size si = 0; si < doc->skins_count; ++si) {
		const cgltf_skin& gs = doc->skins[si];
		Armature arm;
		arm.name = gs.name ? gs.name : ("Armature_" + std::to_string(si));
		std::unordered_map<const cgltf_node*, int32_t> node_to_bone;
		for (cgltf_size ji = 0; ji < gs.joints_count; ++ji) {
			const cgltf_node* jn = gs.joints[ji];
			node_to_bone[jn] = static_cast<int32_t>(ji);
			Bone b;
			b.name = (jn && jn->name) ? jn->name : ("Bone_" + std::to_string(ji));
			joint_name_map[jn] = b.name;
			if (jn) {
				cgltf_float mat[16];
				cgltf_node_transform_local(jn, mat);
				Mat4 m;
				std::memcpy(m.m, mat, sizeof(m.m));
				b.rest_local = mat4_to_transform(m);
			}
			arm.bones.push_back(std::move(b));
		}
		for (cgltf_size ji = 0; ji < gs.joints_count; ++ji) {
			const cgltf_node* jn = gs.joints[ji];
			if (jn && jn->parent && node_to_bone.count(jn->parent)) {
				arm.bones[ji].parent = node_to_bone[jn->parent];
			}
		}
		if (validate_accessor(gs.inverse_bind_matrices) && gs.inverse_bind_matrices->type == cgltf_type_mat4
			&& gs.inverse_bind_matrices->count == gs.joints_count) {
			for (cgltf_size ji = 0; ji < gs.joints_count; ++ji) {
				cgltf_float ibm[16];
				cgltf_accessor_read_float(gs.inverse_bind_matrices, ji, ibm, 16);
				std::memcpy(arm.bones[ji].inverse_bind.m, ibm, sizeof(ibm));
			}
		} else {
			arm.compute_inverse_bind_matrices();
		}
		skin_map[&gs] = out.add_armature(std::move(arm));
	}

	// Nodes -> Objects
	std::unordered_map<const cgltf_node*, int32_t> obj_map;
	for (cgltf_size ni = 0; ni < doc->nodes_count; ++ni) {
		const cgltf_node& gn = doc->nodes[ni];
		Object obj;
		obj.name = gn.name ? gn.name : ("Node_" + std::to_string(ni));
		cgltf_float lm[16];
		cgltf_node_transform_local(&gn, lm);
		Mat4 m;
		std::memcpy(m.m, lm, sizeof(m.m));
		obj.local = mat4_to_transform(m);
		if (gn.mesh && mesh_map.count(gn.mesh)) obj.mesh_index = mesh_map[gn.mesh];
		if (gn.skin && skin_map.count(gn.skin)) obj.armature_index = skin_map[gn.skin];
		obj_map[&gn] = out.add_object(std::move(obj));
	}
	for (cgltf_size ni = 0; ni < doc->nodes_count; ++ni) {
		const cgltf_node& gn = doc->nodes[ni];
		if (gn.parent && obj_map.count(gn.parent)) {
			out.objects[obj_map[&gn]].parent = obj_map[gn.parent];
		}
	}

	// Animations -> Clips
	for (cgltf_size ai = 0; ai < doc->animations_count; ++ai) {
		const cgltf_animation& ga = doc->animations[ai];
		Clip clip;
		clip.name = ga.name ? ga.name : ("Clip_" + std::to_string(ai));
		for (cgltf_size ci = 0; ci < ga.channels_count; ++ci) {
			const cgltf_animation_channel& gc = ga.channels[ci];
			if (!gc.sampler || !gc.target_node) continue;
			const cgltf_accessor* in_acc = gc.sampler->input;
			const cgltf_accessor* out_acc = gc.sampler->output;
			if (!validate_accessor(in_acc) || !validate_accessor(out_acc) || in_acc->type != cgltf_type_scalar) continue;

			Channel ch;
			if (joint_name_map.count(gc.target_node)) ch.target = joint_name_map[gc.target_node];
			else ch.target = gc.target_node->name ? gc.target_node->name : "Node";

			if (gc.sampler->interpolation == cgltf_interpolation_type_step) ch.interp = Interpolation::Step;
			else if (gc.sampler->interpolation == cgltf_interpolation_type_cubic_spline) ch.interp = Interpolation::Cubic;
			else ch.interp = Interpolation::Linear;

			const bool cubic = (ch.interp == Interpolation::Cubic);
			const cgltf_size stride_k = cubic ? 3u : 1u;
			if (out_acc->count < in_acc->count * stride_k) continue;

			if (gc.target_path == cgltf_animation_path_type_translation || gc.target_path == cgltf_animation_path_type_scale) {
				ch.path = (gc.target_path == cgltf_animation_path_type_translation) ? ChannelPath::Translation : ChannelPath::Scale;
				if (out_acc->type != cgltf_type_vec3) continue;
				for (cgltf_size k = 0; k < in_acc->count; ++k) {
					float t = 0.0f;
					cgltf_accessor_read_float(in_acc, k, &t, 1);
					KeyVec3 kv;
					kv.time = t;
					if (cubic) {
						float it[3], v[3], ot[3];
						cgltf_accessor_read_float(out_acc, k * 3u, it, 3);
						cgltf_accessor_read_float(out_acc, k * 3u + 1u, v, 3);
						cgltf_accessor_read_float(out_acc, k * 3u + 2u, ot, 3);
						kv.in_tangent = Vec3(it[0], it[1], it[2]);
						kv.value = Vec3(v[0], v[1], v[2]);
						kv.out_tangent = Vec3(ot[0], ot[1], ot[2]);
					} else {
						float v[3];
						cgltf_accessor_read_float(out_acc, k, v, 3);
						kv.value = Vec3(v[0], v[1], v[2]);
					}
					ch.vec3_keys.push_back(kv);
				}
			} else if (gc.target_path == cgltf_animation_path_type_rotation) {
				ch.path = ChannelPath::Rotation;
				if (out_acc->type != cgltf_type_vec4) continue;
				for (cgltf_size k = 0; k < in_acc->count; ++k) {
					float t = 0.0f;
					cgltf_accessor_read_float(in_acc, k, &t, 1);
					KeyQuat kq;
					kq.time = t;
					if (cubic) {
						float it[4], v[4], ot[4];
						cgltf_accessor_read_float(out_acc, k * 3u, it, 4);
						cgltf_accessor_read_float(out_acc, k * 3u + 1u, v, 4);
						cgltf_accessor_read_float(out_acc, k * 3u + 2u, ot, 4);
						kq.in_tangent = Quat(it[0], it[1], it[2], it[3]);
						kq.value = Quat(v[0], v[1], v[2], v[3]);
						kq.out_tangent = Quat(ot[0], ot[1], ot[2], ot[3]);
					} else {
						float v[4];
						cgltf_accessor_read_float(out_acc, k, v, 4);
						kq.value = Quat(v[0], v[1], v[2], v[3]);
					}
					ch.quat_keys.push_back(kq);
				}
			} else {
				continue;
			}
			clip.channels.push_back(std::move(ch));
		}
		clip.sort_and_update_duration();
		out.add_clip(std::move(clip));
	}

	out.update_transforms();
	cgltf_free(doc);
	res.ok = !out.meshes.empty() || !out.armatures.empty() || !out.objects.empty();
	if (!res.ok) res.error = "glTF contains no usable data.";
	return res;
}

IOResult export_gltf(const Scene& scene, bool binary_glb, std::vector<uint8_t>& out_bytes) {
	IOResult res;
	out_bytes.clear();

	std::vector<uint8_t> bin;
	std::vector<AccDesc> acc_descs;

	auto push_acc = [&](AccDesc d) -> size_t {
		const size_t id = acc_descs.size();
		acc_descs.push_back(d);
		return id;
	};

	struct MeshExport {
		size_t pos_acc = 0, nrm_acc = 0, uv_acc = 0, idx_acc = 0;
		bool has_skin = false;
		size_t jnt_acc = 0, wgt_acc = 0;
		std::string name;
	};
	std::vector<MeshExport> mesh_exports;
	std::vector<int32_t> mesh_to_export(scene.meshes.size(), -1);

	for (size_t mi = 0; mi < scene.meshes.size(); ++mi) {
		const TriMesh tri = scene.meshes[mi].triangulate();
		if (tri.positions.empty() || tri.indices.empty()) continue;

		MeshExport me;
		me.name = scene.meshes[mi].name.empty() ? ("Mesh_" + std::to_string(mi)) : scene.meshes[mi].name;
		const size_t vc = tri.positions.size();

		Vec3 min_p = tri.positions[0], max_p = tri.positions[0];
		std::vector<float> pos_buf(vc * 3u), nrm_buf(vc * 3u), uv_buf(vc * 2u);
		for (size_t i = 0; i < vc; ++i) {
			const Vec3& p = tri.positions[i];
			const Vec3& n = tri.normals[i];
			const Vec2& uv = tri.uvs[i];
			min_p.x = std::min(min_p.x, p.x); min_p.y = std::min(min_p.y, p.y); min_p.z = std::min(min_p.z, p.z);
			max_p.x = std::max(max_p.x, p.x); max_p.y = std::max(max_p.y, p.y); max_p.z = std::max(max_p.z, p.z);
			pos_buf[i * 3u] = p.x; pos_buf[i * 3u + 1u] = p.y; pos_buf[i * 3u + 2u] = p.z;
			nrm_buf[i * 3u] = n.x; nrm_buf[i * 3u + 1u] = n.y; nrm_buf[i * 3u + 2u] = n.z;
			uv_buf[i * 2u] = uv.x; uv_buf[i * 2u + 1u] = uv.y;
		}

		{
			AccDesc d;
			d.byte_size = pos_buf.size() * sizeof(float);
			d.byte_offset = append_bin(bin, pos_buf.data(), d.byte_size);
			d.count = vc; d.view_type = cgltf_buffer_view_type_vertices;
			d.comp_type = cgltf_component_type_r_32f; d.type = cgltf_type_vec3;
			d.has_bounds = true;
			d.min_v[0] = min_p.x; d.min_v[1] = min_p.y; d.min_v[2] = min_p.z;
			d.max_v[0] = max_p.x; d.max_v[1] = max_p.y; d.max_v[2] = max_p.z;
			me.pos_acc = push_acc(d);
		}
		{
			AccDesc d;
			d.byte_size = nrm_buf.size() * sizeof(float);
			d.byte_offset = append_bin(bin, nrm_buf.data(), d.byte_size);
			d.count = vc; d.view_type = cgltf_buffer_view_type_vertices;
			d.comp_type = cgltf_component_type_r_32f; d.type = cgltf_type_vec3;
			me.nrm_acc = push_acc(d);
		}
		{
			AccDesc d;
			d.byte_size = uv_buf.size() * sizeof(float);
			d.byte_offset = append_bin(bin, uv_buf.data(), d.byte_size);
			d.count = vc; d.view_type = cgltf_buffer_view_type_vertices;
			d.comp_type = cgltf_component_type_r_32f; d.type = cgltf_type_vec2;
			me.uv_acc = push_acc(d);
		}
		if (tri.influences.size() == vc) {
			me.has_skin = true;
			std::vector<uint16_t> jnt_buf(vc * 4u);
			std::vector<float> wgt_buf(vc * 4u);
			for (size_t i = 0; i < vc; ++i) {
				for (int k = 0; k < 4; ++k) {
					jnt_buf[i * 4u + k] = static_cast<uint16_t>(tri.influences[i].joints[k]);
					wgt_buf[i * 4u + k] = tri.influences[i].weights[k];
				}
			}
			{
				AccDesc d;
				d.byte_size = jnt_buf.size() * sizeof(uint16_t);
				d.byte_offset = append_bin(bin, jnt_buf.data(), d.byte_size);
				d.count = vc; d.view_type = cgltf_buffer_view_type_vertices;
				d.comp_type = cgltf_component_type_r_16u; d.type = cgltf_type_vec4;
				me.jnt_acc = push_acc(d);
			}
			{
				AccDesc d;
				d.byte_size = wgt_buf.size() * sizeof(float);
				d.byte_offset = append_bin(bin, wgt_buf.data(), d.byte_size);
				d.count = vc; d.view_type = cgltf_buffer_view_type_vertices;
				d.comp_type = cgltf_component_type_r_32f; d.type = cgltf_type_vec4;
				me.wgt_acc = push_acc(d);
			}
		}
		{
			AccDesc d;
			d.byte_size = tri.indices.size() * sizeof(uint32_t);
			d.byte_offset = append_bin(bin, tri.indices.data(), d.byte_size);
			d.count = tri.indices.size(); d.view_type = cgltf_buffer_view_type_indices;
			d.comp_type = cgltf_component_type_r_32u; d.type = cgltf_type_scalar;
			me.idx_acc = push_acc(d);
		}
		mesh_to_export[mi] = static_cast<int32_t>(mesh_exports.size());
		mesh_exports.push_back(std::move(me));
	}

	// Armature IBM accessors
	std::vector<size_t> ibm_accs(scene.armatures.size(), 0u);
	for (size_t ai = 0; ai < scene.armatures.size(); ++ai) {
		const Armature& arm = scene.armatures[ai];
		if (arm.bones.empty()) continue;
		std::vector<float> ibm_buf(arm.bones.size() * 16u);
		for (size_t bi = 0; bi < arm.bones.size(); ++bi) {
			std::memcpy(ibm_buf.data() + bi * 16u, arm.bones[bi].inverse_bind.m, 16u * sizeof(float));
		}
		AccDesc d;
		d.byte_size = ibm_buf.size() * sizeof(float);
		d.byte_offset = append_bin(bin, ibm_buf.data(), d.byte_size);
		d.count = arm.bones.size(); d.view_type = cgltf_buffer_view_type_invalid;
		d.comp_type = cgltf_component_type_r_32f; d.type = cgltf_type_mat4;
		ibm_accs[ai] = push_acc(d);
	}

	// Node layout: [bone nodes per armature...] + [scene objects...]
	std::vector<size_t> arm_node_base(scene.armatures.size(), 0u);
	size_t total_nodes = 0u;
	std::unordered_map<std::string, size_t> target_node_map;
	for (size_t ai = 0; ai < scene.armatures.size(); ++ai) {
		arm_node_base[ai] = total_nodes;
		for (size_t bi = 0; bi < scene.armatures[ai].bones.size(); ++bi) {
			target_node_map[scene.armatures[ai].bones[bi].name] = total_nodes + bi;
		}
		total_nodes += scene.armatures[ai].bones.size();
	}
	const size_t obj_node_base = total_nodes;
	total_nodes += scene.objects.size();
	if (total_nodes == 0u && mesh_exports.empty()) {
		res.error = "Scene is empty.";
		return res;
	}

	// Animation sampler accessors (linear/step supported; cubic falls back to linear samples)
	struct AnimChannelExport {
		size_t input_acc = 0, output_acc = 0, target_node = 0;
		cgltf_animation_path_type path = cgltf_animation_path_type_translation;
		cgltf_interpolation_type interp = cgltf_interpolation_type_linear;
	};
	struct AnimExport {
		std::string name;
		std::vector<AnimChannelExport> channels;
	};
	std::vector<AnimExport> anim_exports;
	for (const Clip& clip : scene.clips) {
		AnimExport ae;
		ae.name = clip.name.empty() ? "Clip" : clip.name;
		for (const Channel& ch : clip.channels) {
			if (!target_node_map.count(ch.target)) continue;
			AnimChannelExport ace;
			ace.target_node = target_node_map[ch.target];
			ace.interp = (ch.interp == Interpolation::Step) ? cgltf_interpolation_type_step : cgltf_interpolation_type_linear;
			if (ch.path == ChannelPath::Translation || ch.path == ChannelPath::Scale) {
				if (ch.vec3_keys.empty()) continue;
				ace.path = (ch.path == ChannelPath::Translation) ? cgltf_animation_path_type_translation : cgltf_animation_path_type_scale;
				std::vector<float> times(ch.vec3_keys.size()), vals(ch.vec3_keys.size() * 3u);
				for (size_t k = 0; k < ch.vec3_keys.size(); ++k) {
					times[k] = ch.vec3_keys[k].time;
					vals[k * 3u] = ch.vec3_keys[k].value.x;
					vals[k * 3u + 1u] = ch.vec3_keys[k].value.y;
					vals[k * 3u + 2u] = ch.vec3_keys[k].value.z;
				}
				AccDesc td;
				td.byte_size = times.size() * sizeof(float);
				td.byte_offset = append_bin(bin, times.data(), td.byte_size);
				td.count = times.size(); td.comp_type = cgltf_component_type_r_32f; td.type = cgltf_type_scalar;
				td.has_bounds = true; td.min_v[0] = times.front(); td.max_v[0] = times.back();
				ace.input_acc = push_acc(td);

				AccDesc vd;
				vd.byte_size = vals.size() * sizeof(float);
				vd.byte_offset = append_bin(bin, vals.data(), vd.byte_size);
				vd.count = ch.vec3_keys.size(); vd.comp_type = cgltf_component_type_r_32f; vd.type = cgltf_type_vec3;
				ace.output_acc = push_acc(vd);
				ae.channels.push_back(ace);
			} else if (ch.path == ChannelPath::Rotation) {
				if (ch.quat_keys.empty()) continue;
				ace.path = cgltf_animation_path_type_rotation;
				std::vector<float> times(ch.quat_keys.size()), vals(ch.quat_keys.size() * 4u);
				for (size_t k = 0; k < ch.quat_keys.size(); ++k) {
					times[k] = ch.quat_keys[k].time;
					vals[k * 4u] = ch.quat_keys[k].value.x;
					vals[k * 4u + 1u] = ch.quat_keys[k].value.y;
					vals[k * 4u + 2u] = ch.quat_keys[k].value.z;
					vals[k * 4u + 3u] = ch.quat_keys[k].value.w;
				}
				AccDesc td;
				td.byte_size = times.size() * sizeof(float);
				td.byte_offset = append_bin(bin, times.data(), td.byte_size);
				td.count = times.size(); td.comp_type = cgltf_component_type_r_32f; td.type = cgltf_type_scalar;
				td.has_bounds = true; td.min_v[0] = times.front(); td.max_v[0] = times.back();
				ace.input_acc = push_acc(td);

				AccDesc vd;
				vd.byte_size = vals.size() * sizeof(float);
				vd.byte_offset = append_bin(bin, vals.data(), vd.byte_size);
				vd.count = ch.quat_keys.size(); vd.comp_type = cgltf_component_type_r_32f; vd.type = cgltf_type_vec4;
				ace.output_acc = push_acc(vd);
				ae.channels.push_back(ace);
			}
		}
		if (!ae.channels.empty()) anim_exports.push_back(std::move(ae));
	}

	while ((bin.size() & 3u) != 0u) bin.push_back(0u);
	std::string uri;
	cgltf_buffer buffer{};
	buffer.size = bin.size();
	if (!binary_glb && !bin.empty()) {
		uri = "data:application/octet-stream;base64," + base64_encode(bin.data(), bin.size());
		buffer.uri = uri.data();
	}

	// Build cgltf descriptor graph (all containers sized BEFORE taking internal pointers!)
	std::vector<cgltf_buffer_view> views(acc_descs.size());
	std::vector<cgltf_accessor> accessors(acc_descs.size());
	for (size_t i = 0; i < acc_descs.size(); ++i) {
		const AccDesc& d = acc_descs[i];
		views[i].buffer = &buffer;
		views[i].offset = d.byte_offset;
		views[i].size = d.byte_size;
		views[i].type = d.view_type;

		accessors[i].component_type = d.comp_type;
		accessors[i].type = d.type;
		accessors[i].count = d.count;
		accessors[i].buffer_view = &views[i];
		if (d.has_bounds) {
			accessors[i].has_min = 1;
			accessors[i].has_max = 1;
			for (int k = 0; k < 4; ++k) {
				accessors[i].min[k] = d.min_v[k];
				accessors[i].max[k] = d.max_v[k];
			}
		}
	}

	std::vector<cgltf_mesh> gmeshes(mesh_exports.size());
	std::vector<cgltf_primitive> gprims(mesh_exports.size());
	std::vector<std::vector<cgltf_attribute>> gattrs(mesh_exports.size());
	for (size_t i = 0; i < mesh_exports.size(); ++i) {
		const MeshExport& me = mesh_exports[i];
		gattrs[i].reserve(5u);
		auto add_attr = [&](const char* name, cgltf_attribute_type type, size_t acc_id) {
			cgltf_attribute a{};
			a.name = const_cast<char*>(name);
			a.type = type;
			a.index = 0;
			a.data = &accessors[acc_id];
			gattrs[i].push_back(a);
		};
		add_attr("POSITION", cgltf_attribute_type_position, me.pos_acc);
		add_attr("NORMAL", cgltf_attribute_type_normal, me.nrm_acc);
		add_attr("TEXCOORD_0", cgltf_attribute_type_texcoord, me.uv_acc);
		if (me.has_skin) {
			add_attr("JOINTS_0", cgltf_attribute_type_joints, me.jnt_acc);
			add_attr("WEIGHTS_0", cgltf_attribute_type_weights, me.wgt_acc);
		}
		gprims[i].type = cgltf_primitive_type_triangles;
		gprims[i].indices = &accessors[me.idx_acc];
		gprims[i].attributes = gattrs[i].data();
		gprims[i].attributes_count = gattrs[i].size();

		gmeshes[i].name = const_cast<char*>(mesh_exports[i].name.c_str());
		gmeshes[i].primitives = &gprims[i];
		gmeshes[i].primitives_count = 1u;
	}

	std::vector<cgltf_node> gnodes(total_nodes);
	std::vector<std::vector<cgltf_node*>> node_children(total_nodes);
	std::vector<cgltf_node*> root_nodes;

	std::vector<cgltf_skin> gskins(scene.armatures.size());
	std::vector<std::vector<cgltf_node*>> skin_joints(scene.armatures.size());
	for (size_t ai = 0; ai < scene.armatures.size(); ++ai) {
		const Armature& arm = scene.armatures[ai];
		const size_t base = arm_node_base[ai];
		for (size_t bi = 0; bi < arm.bones.size(); ++bi) {
			const Bone& b = arm.bones[bi];
			cgltf_node& n = gnodes[base + bi];
			n.name = const_cast<char*>(b.name.c_str());
			n.has_translation = 1; n.translation[0] = b.rest_local.position.x; n.translation[1] = b.rest_local.position.y; n.translation[2] = b.rest_local.position.z;
			n.has_rotation = 1; n.rotation[0] = b.rest_local.rotation.x; n.rotation[1] = b.rest_local.rotation.y; n.rotation[2] = b.rest_local.rotation.z; n.rotation[3] = b.rest_local.rotation.w;
			n.has_scale = 1; n.scale[0] = b.rest_local.scale.x; n.scale[1] = b.rest_local.scale.y; n.scale[2] = b.rest_local.scale.z;
			skin_joints[ai].push_back(&gnodes[base + bi]);
			if (b.parent >= 0 && static_cast<size_t>(b.parent) < arm.bones.size()) {
				node_children[base + static_cast<size_t>(b.parent)].push_back(&gnodes[base + bi]);
			} else {
				root_nodes.push_back(&gnodes[base + bi]);
			}
		}
		if (!arm.bones.empty()) {
			gskins[ai].name = const_cast<char*>(arm.name.c_str());
			gskins[ai].joints = skin_joints[ai].data();
			gskins[ai].joints_count = skin_joints[ai].size();
			gskins[ai].skeleton = &gnodes[base];
			gskins[ai].inverse_bind_matrices = &accessors[ibm_accs[ai]];
		}
	}

	for (size_t oi = 0; oi < scene.objects.size(); ++oi) {
		const Object& obj = scene.objects[oi];
		cgltf_node& n = gnodes[obj_node_base + oi];
		n.name = const_cast<char*>(obj.name.c_str());
		n.has_translation = 1; n.translation[0] = obj.local.position.x; n.translation[1] = obj.local.position.y; n.translation[2] = obj.local.position.z;
		n.has_rotation = 1; n.rotation[0] = obj.local.rotation.x; n.rotation[1] = obj.local.rotation.y; n.rotation[2] = obj.local.rotation.z; n.rotation[3] = obj.local.rotation.w;
		n.has_scale = 1; n.scale[0] = obj.local.scale.x; n.scale[1] = obj.local.scale.y; n.scale[2] = obj.local.scale.z;
		if (obj.mesh_index >= 0 && static_cast<size_t>(obj.mesh_index) < mesh_to_export.size()) {
			const int32_t ex = mesh_to_export[obj.mesh_index];
			if (ex >= 0) n.mesh = &gmeshes[ex];
		}
		if (obj.armature_index >= 0 && static_cast<size_t>(obj.armature_index) < gskins.size() && gskins[obj.armature_index].joints_count > 0u) {
			n.skin = &gskins[obj.armature_index];
		}
		if (obj.parent >= 0 && static_cast<size_t>(obj.parent) < scene.objects.size()) {
			node_children[obj_node_base + static_cast<size_t>(obj.parent)].push_back(&gnodes[obj_node_base + oi]);
		} else {
			root_nodes.push_back(&gnodes[obj_node_base + oi]);
		}
	}

	for (size_t i = 0; i < total_nodes; ++i) {
		if (!node_children[i].empty()) {
			gnodes[i].children = node_children[i].data();
			gnodes[i].children_count = node_children[i].size();
		}
	}

	std::vector<cgltf_animation> ganims(anim_exports.size());
	std::vector<std::vector<cgltf_animation_sampler>> gsamplers(anim_exports.size());
	std::vector<std::vector<cgltf_animation_channel>> gchannels(anim_exports.size());
	for (size_t i = 0; i < anim_exports.size(); ++i) {
		const AnimExport& ae = anim_exports[i];
		gsamplers[i].resize(ae.channels.size());
		gchannels[i].resize(ae.channels.size());
		for (size_t c = 0; c < ae.channels.size(); ++c) {
			const AnimChannelExport& ace = ae.channels[c];
			gsamplers[i][c].input = &accessors[ace.input_acc];
			gsamplers[i][c].output = &accessors[ace.output_acc];
			gsamplers[i][c].interpolation = ace.interp;
			gchannels[i][c].sampler = &gsamplers[i][c];
			gchannels[i][c].target_node = &gnodes[ace.target_node];
			gchannels[i][c].target_path = ace.path;
		}
		ganims[i].name = const_cast<char*>(ae.name.c_str());
		ganims[i].samplers = gsamplers[i].data();
		ganims[i].samplers_count = gsamplers[i].size();
		ganims[i].channels = gchannels[i].data();
		ganims[i].channels_count = gchannels[i].size();
	}

	cgltf_scene gscene{};
	gscene.name = const_cast<char*>("Scene");
	gscene.nodes = root_nodes.data();
	gscene.nodes_count = root_nodes.size();

	cgltf_data doc{};
	doc.asset.version = const_cast<char*>("2.0");
	doc.asset.generator = const_cast<char*>("Engine C++ Core");
	doc.buffers = bin.empty() ? nullptr : &buffer;
	doc.buffers_count = bin.empty() ? 0u : 1u;
	doc.buffer_views = views.empty() ? nullptr : views.data();
	doc.buffer_views_count = views.size();
	doc.accessors = accessors.empty() ? nullptr : accessors.data();
	doc.accessors_count = accessors.size();
	doc.meshes = gmeshes.empty() ? nullptr : gmeshes.data();
	doc.meshes_count = gmeshes.size();
	doc.skins = gskins.empty() ? nullptr : gskins.data();
	doc.skins_count = gskins.size();
	doc.nodes = gnodes.empty() ? nullptr : gnodes.data();
	doc.nodes_count = gnodes.size();
	doc.animations = ganims.empty() ? nullptr : ganims.data();
	doc.animations_count = ganims.size();
	doc.scenes = &gscene;
	doc.scenes_count = 1u;
	doc.scene = &gscene;

	cgltf_options opts{};
	const cgltf_size needed = cgltf_write(&opts, nullptr, 0, &doc);
	if (needed == 0u) {
		res.error = "cgltf_write returned 0 bytes.";
		return res;
	}
	std::string json(needed + 1u, '\0');
	const cgltf_size written = cgltf_write(&opts, json.data(), json.size(), &doc);
	if (written == 0u) {
		res.error = "cgltf_write failed.";
		return res;
	}
	json.resize(std::min(json.size(), static_cast<size_t>(written)));
	while (!json.empty() && json.back() == '\0') json.pop_back();

	if (!binary_glb) {
		out_bytes.assign(json.begin(), json.end());
		res.ok = true;
		return res;
	}

	const size_t json_pad = align_up_4(json.size());
	const size_t bin_pad = align_up_4(bin.size());
	const uint32_t total_len = static_cast<uint32_t>(12u + 8u + json_pad + (bin_pad > 0u ? (8u + bin_pad) : 0u));

	out_bytes.reserve(total_len);
	append_u32_le(out_bytes, k_glb_magic);
	append_u32_le(out_bytes, 2u);
	append_u32_le(out_bytes, total_len);

	append_u32_le(out_bytes, static_cast<uint32_t>(json_pad));
	append_u32_le(out_bytes, k_glb_chunk_json);
	out_bytes.insert(out_bytes.end(), json.begin(), json.end());
	out_bytes.resize(out_bytes.size() + (json_pad - json.size()), 0x20u);

	if (bin_pad > 0u) {
		append_u32_le(out_bytes, static_cast<uint32_t>(bin_pad));
		append_u32_le(out_bytes, k_glb_chunk_bin);
		out_bytes.insert(out_bytes.end(), bin.begin(), bin.end());
		out_bytes.resize(out_bytes.size() + (bin_pad - bin.size()), 0u);
	}

	res.ok = true;
	return res;
}

} // namespace engine
