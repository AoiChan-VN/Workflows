#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "engine/anim.h"
#include "engine/mesh.h"

namespace engine {

struct Bone {
	std::string name;
	int32_t parent = -1;
	float length = 0.25f;
	Transform rest_local;
	Mat4 inverse_bind = Mat4::identity();

	// Joint angular limits (used by CCD / FABRIK constraints)
	bool use_limits = false;
	Vec3 min_euler_rad = Vec3(-k_pi, -k_pi, -k_pi);
	Vec3 max_euler_rad = Vec3(k_pi, k_pi, k_pi);
};

enum class IKMode : uint8_t {
	TwoBone = 0, // Analytic law-of-cosines + Pole Target
	Fabrik = 1,  // Multi-bone Forward And Backward Reaching IK
	Ccd = 2,     // Cyclic Coordinate Descent + Joint Euler Limits
	Aim = 3      // LookAt / Track-To constraint
};

struct IKConstraint {
	std::string name;
	IKMode mode = IKMode::TwoBone;
	std::vector<int32_t> chain; // ordered root -> tip bone indices
	Vec3 target_world;
	Vec3 pole_world;
	bool has_pole = false;
	Vec3 aim_axis = Vec3(0.0f, 1.0f, 0.0f);
	Vec3 up_axis = Vec3(0.0f, 0.0f, 1.0f);
	uint32_t iterations = 16u;
	float tolerance = 1e-4f;
	float weight = 1.0f;
};

struct Pose {
	std::vector<Transform> local;
	std::vector<Mat4> world;
	std::vector<Mat4> skin_matrices;
	std::vector<DualQuat> skin_dual_quats;
};

enum class SkinMode : uint8_t {
	LinearBlend = 0,
	DualQuaternion = 1,
	Blended = 2
};

struct Armature {
	std::string name;
	std::vector<Bone> bones;
	std::vector<IKConstraint> constraints;

	int32_t find_bone(const std::string& bone_name) const;
	Pose create_rest_pose() const;
	void compute_inverse_bind_matrices();
	void evaluate_fk(Pose& pose) const;
	void apply_clip(Pose& pose, const Clip& clip, float time, float weight = 1.0f, bool additive = false) const;
	void evaluate_layers(Pose& pose, const std::vector<Clip>& clips, const std::vector<Layer>& layers) const;
	void solve_ik(Pose& pose) const;
	void update_skin_matrices(Pose& pose) const;
};

namespace skin {

void bind_automatic_weights(Mesh& mesh, const Armature& armature, float falloff = 2.0f);
void deform(
	const Mesh& rest,
	const Pose& pose,
	SkinMode mode,
	float dq_blend,
	std::vector<Vec3>& out_positions,
	std::vector<Vec3>& out_normals
);

} // namespace skin

} // namespace engine
