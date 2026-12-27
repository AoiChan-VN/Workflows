#include "engine/rig.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace engine {

namespace {

Quat get_parent_world_rot(const Armature& arm, const Pose& pose, int32_t bone_idx) {
	const int32_t p = arm.bones[bone_idx].parent;
	if (p < 0 || static_cast<size_t>(p) >= pose.world.size()) return Quat::identity();
	return quat_from_mat4(pose.world[p]);
}

void clamp_bone_rotation(const Bone& bone, Quat& local_rot) {
	if (!bone.use_limits) return;
	Vec3 euler = quat_to_euler_xyz(local_rot);
	euler.x = clampf(euler.x, bone.min_euler_rad.x, bone.max_euler_rad.x);
	euler.y = clampf(euler.y, bone.min_euler_rad.y, bone.max_euler_rad.y);
	euler.z = clampf(euler.z, bone.min_euler_rad.z, bone.max_euler_rad.z);
	local_rot = quat_from_euler_xyz(euler);
}

void set_world_rotation(const Armature& arm, Pose& pose, int32_t bone_idx, const Quat& world_rot) {
	const Quat parent_rot = get_parent_world_rot(arm, pose, bone_idx);
	Quat local_rot = quat_normalize(quat_mul(quat_conjugate(parent_rot), world_rot));
	clamp_bone_rotation(arm.bones[bone_idx], local_rot);
	pose.local[bone_idx].rotation = local_rot;
}

Vec3 bone_tip_world(const Armature& arm, const Pose& pose, int32_t bone_idx, const Vec3& aim_axis) {
	const Vec3 axis = normalize_safe(aim_axis, Vec3(0.0f, 1.0f, 0.0f));
	return mat4_transform_point(pose.world[bone_idx], axis * arm.bones[bone_idx].length);
}

void solve_two_bone(const Armature& arm, Pose& pose, const IKConstraint& c) {
	if (c.chain.size() < 2u) return;
	const int32_t b0 = c.chain[0];
	const int32_t b1 = c.chain[1];
	if (b0 < 0 || b1 < 0 || static_cast<size_t>(b0) >= arm.bones.size() || static_cast<size_t>(b1) >= arm.bones.size()) {
		return;
	}

	const Vec3 a = mat4_get_translation(pose.world[b0]);
	const Vec3 b = mat4_get_translation(pose.world[b1]);
	const Vec3 tip = bone_tip_world(arm, pose, b1, c.aim_axis);

	const float l1 = std::max(length(b - a), 1e-4f);
	const float l2 = std::max(length(tip - b), 1e-4f);

	const Vec3 to_target = c.target_world - a;
	const float raw_dist = length(to_target);
	const Vec3 target_dir = normalize_safe(to_target, Vec3(0.0f, 1.0f, 0.0f));
	const float min_d = std::fabs(l1 - l2) + 1e-4f;
	const float max_d = (l1 + l2) - 1e-4f;
	const float d = clampf(raw_dist, min_d, max_d);

	const float cos_alpha = clampf((l1 * l1 + d * d - l2 * l2) / (2.0f * l1 * d), -1.0f, 1.0f);
	const float alpha = std::acos(cos_alpha);

	Vec3 pole_hint = c.has_pole ? (c.pole_world - a) : (b - a);
	Vec3 bend_axis = cross(target_dir, pole_hint);
	if (length_sq(bend_axis) < 1e-8f) {
		bend_axis = cross(target_dir, Vec3(0.0f, 0.0f, 1.0f));
		if (length_sq(bend_axis) < 1e-8f) {
			bend_axis = cross(target_dir, Vec3(1.0f, 0.0f, 0.0f));
		}
	}
	bend_axis = normalize_safe(bend_axis, Vec3(1.0f, 0.0f, 0.0f));

	const Vec3 desired_b_dir = normalize_safe(quat_rotate(quat_from_axis_angle(bend_axis, alpha), target_dir));
	const Vec3 cur_ab_dir = normalize_safe(b - a, target_dir);
	const Quat delta0 = quat_from_to(cur_ab_dir, desired_b_dir);
	const Quat new_w0 = quat_normalize(quat_mul(delta0, quat_from_mat4(pose.world[b0])));
	set_world_rotation(arm, pose, b0, new_w0);
	arm.evaluate_fk(pose);

	const Vec3 b_new = mat4_get_translation(pose.world[b1]);
	const Vec3 tip_new = bone_tip_world(arm, pose, b1, c.aim_axis);
	const Vec3 cur_bc_dir = normalize_safe(tip_new - b_new, target_dir);
	const Vec3 desired_bc_dir = normalize_safe(c.target_world - b_new, target_dir);
	const Quat delta1 = quat_from_to(cur_bc_dir, desired_bc_dir);
	const Quat new_w1 = quat_normalize(quat_mul(delta1, quat_from_mat4(pose.world[b1])));
	set_world_rotation(arm, pose, b1, new_w1);
	arm.evaluate_fk(pose);
}

void solve_fabrik(const Armature& arm, Pose& pose, const IKConstraint& c) {
	const size_t n = c.chain.size();
	if (n < 2u) return;
	for (int32_t bi : c.chain) {
		if (bi < 0 || static_cast<size_t>(bi) >= arm.bones.size()) return;
	}

	std::vector<Vec3> pts(n + 1u);
	std::vector<float> lens(n);
	float total_len = 0.0f;
	for (size_t i = 0; i < n; ++i) {
		pts[i] = mat4_get_translation(pose.world[c.chain[i]]);
	}
	pts[n] = bone_tip_world(arm, pose, c.chain.back(), c.aim_axis);
	for (size_t i = 0; i < n; ++i) {
		lens[i] = std::max(length(pts[i + 1u] - pts[i]), 1e-4f);
		total_len += lens[i];
	}

	const Vec3 root = pts[0];
	const float dist_to_target = length(c.target_world - root);
	if (dist_to_target >= total_len) {
		const Vec3 dir = normalize_safe(c.target_world - root, Vec3(0.0f, 1.0f, 0.0f));
		for (size_t i = 0; i < n; ++i) {
			pts[i + 1u] = pts[i] + dir * lens[i];
		}
	} else {
		const uint32_t iters = std::max(c.iterations, 1u);
		for (uint32_t it = 0; it < iters; ++it) {
			if (length(pts[n] - c.target_world) <= c.tolerance) break;
			// Backward pass
			pts[n] = c.target_world;
			for (size_t i = n; i > 0u; --i) {
				const Vec3 dir = normalize_safe(pts[i - 1u] - pts[i], Vec3(0.0f, -1.0f, 0.0f));
				pts[i - 1u] = pts[i] + dir * lens[i - 1u];
			}
			// Forward pass
			pts[0] = root;
			for (size_t i = 0; i < n; ++i) {
				const Vec3 dir = normalize_safe(pts[i + 1u] - pts[i], Vec3(0.0f, 1.0f, 0.0f));
				pts[i + 1u] = pts[i] + dir * lens[i];
			}
		}
	}

	for (size_t i = 0; i < n; ++i) {
		const int32_t bi = c.chain[i];
		const Vec3 cur_head = mat4_get_translation(pose.world[bi]);
		const Vec3 cur_tail = (i + 1u < n)
			? mat4_get_translation(pose.world[c.chain[i + 1u]])
			: bone_tip_world(arm, pose, bi, c.aim_axis);
		const Vec3 cur_dir = normalize_safe(cur_tail - cur_head);
		const Vec3 want_dir = normalize_safe(pts[i + 1u] - pts[i], cur_dir);
		const Quat delta = quat_from_to(cur_dir, want_dir);
		const Quat new_w = quat_normalize(quat_mul(delta, quat_from_mat4(pose.world[bi])));
		set_world_rotation(arm, pose, bi, new_w);
		arm.evaluate_fk(pose);
	}
}

void solve_ccd(const Armature& arm, Pose& pose, const IKConstraint& c) {
	if (c.chain.empty()) return;
	for (int32_t bi : c.chain) {
		if (bi < 0 || static_cast<size_t>(bi) >= arm.bones.size()) return;
	}
	const int32_t tip_bone = c.chain.back();
	const uint32_t iters = std::max(c.iterations, 1u);

	for (uint32_t it = 0; it < iters; ++it) {
		const Vec3 tip = bone_tip_world(arm, pose, tip_bone, c.aim_axis);
		if (length(tip - c.target_world) <= c.tolerance) break;
		for (size_t k = c.chain.size(); k > 0u; --k) {
			const int32_t bi = c.chain[k - 1u];
			const Vec3 origin = mat4_get_translation(pose.world[bi]);
			const Vec3 cur_tip = bone_tip_world(arm, pose, tip_bone, c.aim_axis);
			const Vec3 to_tip = normalize_safe(cur_tip - origin);
			const Vec3 to_target = normalize_safe(c.target_world - origin, to_tip);
			const Quat delta = quat_from_to(to_tip, to_target);
			const Quat new_w = quat_normalize(quat_mul(delta, quat_from_mat4(pose.world[bi])));
			set_world_rotation(arm, pose, bi, new_w);
			arm.evaluate_fk(pose);
		}
	}
}

void solve_aim(const Armature& arm, Pose& pose, const IKConstraint& c) {
	if (c.chain.empty()) return;
	const int32_t bi = c.chain.back();
	if (bi < 0 || static_cast<size_t>(bi) >= arm.bones.size()) return;
	const Vec3 origin = mat4_get_translation(pose.world[bi]);
	const Vec3 desired_dir = normalize_safe(c.target_world - origin);
	const Quat cur_w = quat_from_mat4(pose.world[bi]);
	const Vec3 cur_dir = normalize_safe(quat_rotate(cur_w, c.aim_axis));
	const Quat delta = quat_from_to(cur_dir, desired_dir);
	set_world_rotation(arm, pose, bi, quat_normalize(quat_mul(delta, cur_w)));
	arm.evaluate_fk(pose);
}

float point_segment_dist(const Vec3& p, const Vec3& a, const Vec3& b) {
	const Vec3 ab = b - a;
	const float ls = length_sq(ab);
	if (ls <= 1e-8f) return length(p - a);
	const float t = clampf(dot(p - a, ab) / ls, 0.0f, 1.0f);
	return length(p - (a + ab * t));
}

} // namespace

int32_t Armature::find_bone(const std::string& bone_name) const {
	for (size_t i = 0; i < bones.size(); ++i) {
		if (bones[i].name == bone_name) return static_cast<int32_t>(i);
	}
	return -1;
}

Pose Armature::create_rest_pose() const {
	Pose p;
	p.local.resize(bones.size());
	p.world.resize(bones.size(), Mat4::identity());
	p.skin_matrices.resize(bones.size(), Mat4::identity());
	p.skin_dual_quats.resize(bones.size(), DualQuat::identity());
	for (size_t i = 0; i < bones.size(); ++i) {
		p.local[i] = bones[i].rest_local;
	}
	evaluate_fk(p);
	update_skin_matrices(p);
	return p;
}

void Armature::compute_inverse_bind_matrices() {
	Pose rest = create_rest_pose();
	for (size_t i = 0; i < bones.size(); ++i) {
		bones[i].inverse_bind = mat4_inverse(rest.world[i]);
	}
}

void Armature::evaluate_fk(Pose& pose) const {
	const size_t n = bones.size();
	pose.world.resize(n, Mat4::identity());
	std::vector<uint8_t> done(n, 0u);

	auto eval_bone = [&](auto& self, size_t idx, int depth) -> void {
		if (done[idx]) return;
		if (depth > static_cast<int>(n)) {
			pose.world[idx] = mat4_from_transform(pose.local[idx]);
			done[idx] = 1u;
			return;
		}
		const Mat4 local_m = mat4_from_transform(pose.local[idx]);
		const int32_t p = bones[idx].parent;
		if (p >= 0 && static_cast<size_t>(p) < n) {
			self(self, static_cast<size_t>(p), depth + 1);
			pose.world[idx] = mat4_mul(pose.world[p], local_m);
		} else {
			pose.world[idx] = local_m;
		}
		done[idx] = 1u;
	};

	for (size_t i = 0; i < n; ++i) eval_bone(eval_bone, i, 0);
}

void Armature::apply_clip(Pose& pose, const Clip& clip, float time, float weight, bool additive) const {
	const float w = clampf(weight, 0.0f, 1.0f);
	if (w <= k_eps) return;
	const float t = clip.wrap_time(time);

	for (const Channel& ch : clip.channels) {
		const int32_t bi = find_bone(ch.target);
		if (bi < 0) continue;
		Transform& tf = pose.local[bi];
		const Transform& rest = bones[bi].rest_local;

		if (ch.path == ChannelPath::Translation) {
			const Vec3 v = ch.sample_vec3(t, rest.position);
			tf.position = additive ? (tf.position + (v - rest.position) * w) : lerp(tf.position, v, w);
		} else if (ch.path == ChannelPath::Rotation) {
			const Quat q = ch.sample_quat(t, rest.rotation);
			if (additive) {
				const Quat delta = quat_mul(q, quat_conjugate(rest.rotation));
				tf.rotation = quat_normalize(quat_mul(quat_slerp(Quat::identity(), delta, w), tf.rotation));
			} else {
				tf.rotation = quat_slerp(tf.rotation, q, w);
			}
		} else if (ch.path == ChannelPath::Scale) {
			const Vec3 s = ch.sample_vec3(t, rest.scale);
			tf.scale = additive ? (tf.scale + (s - rest.scale) * w) : lerp(tf.scale, s, w);
		}
	}
}

void Armature::evaluate_layers(Pose& pose, const std::vector<Clip>& clips, const std::vector<Layer>& layers) const {
	pose = create_rest_pose();
	for (const Layer& layer : layers) {
		if (layer.clip_index < clips.size()) {
			apply_clip(pose, clips[layer.clip_index], layer.time, layer.weight, layer.additive);
		}
	}
	evaluate_fk(pose);
	solve_ik(pose);
	update_skin_matrices(pose);
}

void Armature::solve_ik(Pose& pose) const {
	if (constraints.empty()) return;
	evaluate_fk(pose);
	for (const IKConstraint& c : constraints) {
		const float w = clampf(c.weight, 0.0f, 1.0f);
		if (w <= k_eps || c.chain.empty()) continue;

		std::vector<Quat> saved_rot(c.chain.size());
		for (size_t i = 0; i < c.chain.size(); ++i) {
			const int32_t bi = c.chain[i];
			if (bi >= 0 && static_cast<size_t>(bi) < pose.local.size()) {
				saved_rot[i] = pose.local[bi].rotation;
			}
		}

		switch (c.mode) {
			case IKMode::TwoBone: solve_two_bone(*this, pose, c); break;
			case IKMode::Fabrik:  solve_fabrik(*this, pose, c); break;
			case IKMode::Ccd:     solve_ccd(*this, pose, c); break;
			case IKMode::Aim:     solve_aim(*this, pose, c); break;
		}

		if (w < 1.0f - k_eps) {
			for (size_t i = 0; i < c.chain.size(); ++i) {
				const int32_t bi = c.chain[i];
				if (bi >= 0 && static_cast<size_t>(bi) < pose.local.size()) {
					pose.local[bi].rotation = quat_slerp(saved_rot[i], pose.local[bi].rotation, w);
				}
			}
			evaluate_fk(pose);
		}
	}
}

void Armature::update_skin_matrices(Pose& pose) const {
	const size_t n = bones.size();
	pose.skin_matrices.resize(n, Mat4::identity());
	pose.skin_dual_quats.resize(n, DualQuat::identity());
	for (size_t i = 0; i < n; ++i) {
		pose.skin_matrices[i] = mat4_mul(pose.world[i], bones[i].inverse_bind);
		pose.skin_dual_quats[i] = dual_quat_from_mat4(pose.skin_matrices[i]);
	}
}

namespace skin {

void bind_automatic_weights(Mesh& mesh, const Armature& armature, float falloff) {
	if (mesh.positions.empty() || armature.bones.empty()) return;
	const Pose rest = armature.create_rest_pose();
	const size_t bc = armature.bones.size();
	std::vector<Vec3> heads(bc), tails(bc);
	for (size_t b = 0; b < bc; ++b) {
		heads[b] = mat4_get_translation(rest.world[b]);
		tails[b] = mat4_transform_point(rest.world[b], Vec3(0.0f, armature.bones[b].length, 0.0f));
	}

	const float pwr = std::max(falloff, 0.5f);
	mesh.influences.resize(mesh.positions.size());
	for (size_t vi = 0; vi < mesh.positions.size(); ++vi) {
		std::vector<std::pair<float, uint32_t>> cand;
		cand.reserve(bc);
		for (size_t b = 0; b < bc; ++b) {
			const float d = std::max(point_segment_dist(mesh.positions[vi], heads[b], tails[b]), 1e-4f);
			cand.emplace_back(1.0f / std::pow(d, pwr), static_cast<uint32_t>(b));
		}
		std::sort(cand.begin(), cand.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
		SkinInfluence inf{};
		const size_t keep = std::min<size_t>(4u, cand.size());
		for (size_t k = 0; k < keep; ++k) {
			inf.joints[k] = cand[k].second;
			inf.weights[k] = cand[k].first;
		}
		inf.normalize();
		mesh.influences[vi] = inf;
	}
}

void deform(
	const Mesh& rest,
	const Pose& pose,
	SkinMode mode,
	float dq_blend,
	std::vector<Vec3>& out_positions,
	std::vector<Vec3>& out_normals
) {
	const size_t vc = rest.positions.size();
	out_positions.resize(vc);
	out_normals.resize(vc);
	const bool has_normals = rest.normals.size() == vc;
	const bool has_skin = rest.influences.size() == vc && !pose.skin_matrices.empty();
	const float blend = clampf(dq_blend, 0.0f, 1.0f);

	for (size_t i = 0; i < vc; ++i) {
		const Vec3& p = rest.positions[i];
		const Vec3 n = has_normals ? rest.normals[i] : Vec3(0.0f, 1.0f, 0.0f);
		if (!has_skin) {
			out_positions[i] = p;
			out_normals[i] = n;
			continue;
		}

		const SkinInfluence& inf = rest.influences[i];
		Vec3 lbs_p(0.0f, 0.0f, 0.0f), lbs_n(0.0f, 0.0f, 0.0f);
		if (mode != SkinMode::DualQuaternion) {
			for (int k = 0; k < 4; ++k) {
				const float w = inf.weights[k];
				if (w <= 0.0f || inf.joints[k] >= pose.skin_matrices.size()) continue;
				const Mat4& sm = pose.skin_matrices[inf.joints[k]];
				lbs_p += mat4_transform_point(sm, p) * w;
				lbs_n += mat4_transform_vector(sm, n) * w;
			}
			lbs_n = normalize_safe(lbs_n, n);
		}

		Vec3 dqs_p = lbs_p, dqs_n = lbs_n;
		if (mode != SkinMode::LinearBlend) {
			DualQuat accum{};
			accum.real = Quat(0.0f, 0.0f, 0.0f, 0.0f);
			accum.dual = Quat(0.0f, 0.0f, 0.0f, 0.0f);
			bool has_ref = false;
			Quat ref_r = Quat::identity();

			for (int k = 0; k < 4; ++k) {
				float w = inf.weights[k];
				if (w <= 0.0f || inf.joints[k] >= pose.skin_dual_quats.size()) continue;
				const DualQuat& dqj = pose.skin_dual_quats[inf.joints[k]];
				if (!has_ref) {
					ref_r = dqj.real;
					has_ref = true;
				} else if (quat_dot(ref_r, dqj.real) < 0.0f) {
					w = -w;
				}
				accum.real.x += dqj.real.x * w; accum.real.y += dqj.real.y * w;
				accum.real.z += dqj.real.z * w; accum.real.w += dqj.real.w * w;
				accum.dual.x += dqj.dual.x * w; accum.dual.y += dqj.dual.y * w;
				accum.dual.z += dqj.dual.z * w; accum.dual.w += dqj.dual.w * w;
			}
			const float rl = std::sqrt(quat_dot(accum.real, accum.real));
			if (rl > k_eps) {
				const float inv = 1.0f / rl;
				accum.real = Quat(accum.real.x * inv, accum.real.y * inv, accum.real.z * inv, accum.real.w * inv);
				accum.dual = Quat(accum.dual.x * inv, accum.dual.y * inv, accum.dual.z * inv, accum.dual.w * inv);
				dqs_p = dual_quat_transform_point(accum, p);
				dqs_n = normalize_safe(dual_quat_transform_vector(accum, n), n);
			} else {
				dqs_p = p;
				dqs_n = n;
			}
		}

		if (mode == SkinMode::LinearBlend) {
			out_positions[i] = lbs_p;
			out_normals[i] = lbs_n;
		} else if (mode == SkinMode::DualQuaternion) {
			out_positions[i] = dqs_p;
			out_normals[i] = dqs_n;
		} else {
			out_positions[i] = lerp(lbs_p, dqs_p, blend);
			out_normals[i] = normalize_safe(lerp(lbs_n, dqs_n, blend), n);
		}
	}
}

} // namespace skin

} // namespace engine
