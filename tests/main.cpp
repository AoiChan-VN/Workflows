#include "engine/accel.h"
#include "engine/api.h"
#include "engine/io.h"
#include "engine/scene.h"

#include <cmath>
#include <cstdio>
#include <vector>

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			std::fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, #cond); \
			return 1; \
		} \
	} while (0)

using namespace engine;

static Armature make_test_armature() {
	Armature arm;
	arm.name = "HeroRig";

	Bone root;
	root.name = "Root";
	root.parent = -1;
	root.length = 1.0f;
	root.rest_local.position = Vec3(0.0f, 0.0f, 0.0f);

	Bone mid;
	mid.name = "Mid";
	mid.parent = 0;
	mid.length = 1.0f;
	mid.rest_local.position = Vec3(0.0f, 1.0f, 0.0f);

	Bone tip;
	tip.name = "Tip";
	tip.parent = 1;
	tip.length = 0.8f;
	tip.rest_local.position = Vec3(0.0f, 1.0f, 0.0f);

	arm.bones = {root, mid, tip};
	arm.compute_inverse_bind_matrices();
	return arm;
}

static Clip make_test_clip() {
	Clip clip;
	clip.name = "Wave";
	Channel ch;
	ch.target = "Mid";
	ch.path = ChannelPath::Rotation;
	ch.interp = Interpolation::Linear;
	ch.quat_keys.push_back({0.0f, Quat::identity(), Quat(0,0,0,0), Quat(0,0,0,0)});
	ch.quat_keys.push_back({1.0f, quat_from_axis_angle(Vec3(0.0f, 0.0f, 1.0f), 1.0f), Quat(0,0,0,0), Quat(0,0,0,0)});
	clip.channels.push_back(ch);
	clip.sort_and_update_duration();
	return clip;
}

int main() {
	// 1. Mesh + MeshOptimizer pipeline
	Mesh sphere = Mesh::make_sphere(1.0f, 16u, 12u);
	CHECK(sphere.is_valid());
	CHECK(sphere.optimize());
	CHECK(sphere.spatial_sort());
	const size_t faces_before = sphere.face_count();
	CHECK(sphere.simplify(0.5f, 0.05f));
	CHECK(sphere.face_count() < faces_before);

	// 2. BVH raycast (TinyBVH v1.9.2)
	Accel accel;
	accel.build(sphere.triangulate());
	CHECK(accel.triangle_count() > 0u);
	const RayHit hit = accel.raycast(Vec3(0.0f, 0.0f, 5.0f), Vec3(0.0f, 0.0f, -1.0f));
	CHECK(hit.hit && hit.distance > 3.5f && hit.distance < 4.5f);
	const RayHit miss = accel.raycast(Vec3(10.0f, 10.0f, 5.0f), Vec3(0.0f, 0.0f, -1.0f));
	CHECK(!miss.hit);

	// 3. Armature, Animation, ALL 4 IK solvers & LBS/DQS Skinning
	Armature arm = make_test_armature();
	Clip clip = make_test_clip();
	CHECK(std::fabs(clip.duration - 1.0f) < 1e-4f);

	// TwoBone + Pole
	{
		Armature a = arm;
		IKConstraint ik;
		ik.name = "TwoBone";
		ik.mode = IKMode::TwoBone;
		ik.chain = {0, 1};
		ik.target_world = Vec3(0.8f, 1.2f, 0.0f);
		ik.pole_world = Vec3(0.0f, 1.0f, 1.0f);
		ik.has_pole = true;
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose();
		a.solve_ik(p);
		const Vec3 end_pos = mat4_transform_point(p.world[1], Vec3(0.0f, a.bones[1].length, 0.0f));
		CHECK(length(end_pos - ik.target_world) < 0.05f);
	}
	// FABRIK
	{
		Armature a = arm;
		IKConstraint ik;
		ik.name = "Fabrik";
		ik.mode = IKMode::Fabrik;
		ik.chain = {0, 1, 2};
		ik.target_world = Vec3(1.2f, 1.6f, 0.2f);
		ik.iterations = 24u;
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose();
		a.solve_ik(p);
		const Vec3 end_pos = mat4_transform_point(p.world[2], Vec3(0.0f, a.bones[2].length, 0.0f));
		CHECK(length(end_pos - ik.target_world) < 0.05f);
	}
	// CCD + Joint Euler limits
	{
		Armature a = arm;
		a.bones[1].use_limits = true;
		a.bones[1].min_euler_rad = Vec3(-1.5f, -0.5f, -1.5f);
		a.bones[1].max_euler_rad = Vec3(1.5f, 0.5f, 1.5f);
		IKConstraint ik;
		ik.name = "Ccd";
		ik.mode = IKMode::Ccd;
		ik.chain = {0, 1, 2};
		ik.target_world = Vec3(1.0f, 1.7f, 0.3f);
		ik.iterations = 32u;
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose();
		a.solve_ik(p);
		const Vec3 end_pos = mat4_transform_point(p.world[2], Vec3(0.0f, a.bones[2].length, 0.0f));
		CHECK(length(end_pos - ik.target_world) < 0.1f);
	}
	// Aim / LookAt
	{
		Armature a = arm;
		IKConstraint ik;
		ik.name = "Aim";
		ik.mode = IKMode::Aim;
		ik.chain = {2};
		ik.target_world = Vec3(5.0f, 2.0f, 0.0f);
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose();
		a.solve_ik(p);
		const Vec3 fwd = normalize_safe(mat4_transform_vector(p.world[2], Vec3(0.0f, 1.0f, 0.0f)));
		const Vec3 want = normalize_safe(ik.target_world - mat4_get_translation(p.world[2]));
		CHECK(dot(fwd, want) > 0.99f);
	}

	// Build rigged scene
	Scene scene;
	Mesh rigged_cube = Mesh::make_cube(1.0f);
	rigged_cube.name = "RiggedCube";
	skin::bind_automatic_weights(rigged_cube, arm, 2.0f);
	CHECK(rigged_cube.influences.size() == rigged_cube.positions.size());

	Pose pose = arm.create_rest_pose();
	arm.apply_clip(pose, clip, 0.5f, 1.0f, false);
	arm.evaluate_fk(pose);
	arm.update_skin_matrices(pose);

	std::vector<Vec3> lbs_p, lbs_n, dqs_p, dqs_n;
	skin::deform(rigged_cube, pose, SkinMode::LinearBlend, 0.0f, lbs_p, lbs_n);
	skin::deform(rigged_cube, pose, SkinMode::DualQuaternion, 1.0f, dqs_p, dqs_n);
	CHECK(lbs_p.size() == rigged_cube.positions.size());
	CHECK(dqs_p.size() == rigged_cube.positions.size());
	CHECK(std::isfinite(lbs_p[0].x) && std::isfinite(dqs_p[0].x));

	Object obj;
	obj.name = "Character";
	obj.mesh_index = scene.add_mesh(rigged_cube);
	obj.armature_index = scene.add_armature(arm);
	scene.add_clip(clip);
	scene.add_object(obj);
	scene.update_transforms();

	// 4. OBJ round-trip
	std::string obj_txt;
	CHECK(export_obj(scene, obj_txt).ok);
	Scene s_obj;
	CHECK(import_obj(obj_txt, s_obj).ok);
	CHECK(s_obj.meshes.size() == 1u);

	// 5. glTF 2.0 JSON round-trip (Mesh + Skin + Skeleton + Clip)
	std::vector<uint8_t> gltf_bytes;
	CHECK(export_gltf(scene, false, gltf_bytes).ok);
	Scene s_gltf;
	CHECK(import_gltf(gltf_bytes.data(), gltf_bytes.size(), s_gltf).ok);
	CHECK(s_gltf.meshes.size() == 1u);
	CHECK(s_gltf.armatures.size() == 1u && s_gltf.armatures[0].bones.size() == 3u);
	CHECK(s_gltf.clips.size() == 1u);

	// 6. GLB binary round-trip (Mesh + Skin + Skeleton + Clip)
	std::vector<uint8_t> glb_bytes;
	CHECK(export_gltf(scene, true, glb_bytes).ok);
	Scene s_glb;
	CHECK(import_gltf(glb_bytes.data(), glb_bytes.size(), s_glb).ok);
	CHECK(s_glb.meshes.size() == 1u);
	CHECK(s_glb.armatures.size() == 1u && s_glb.armatures[0].bones.size() == 3u);
	CHECK(s_glb.clips.size() == 1u);

	// 7. FBX binary round-trip (ufbx_write export -> ufbx import)
	std::vector<uint8_t> fbx_bytes;
	CHECK(export_fbx(scene, fbx_bytes).ok);
	Scene s_fbx;
	CHECK(import_fbx(fbx_bytes.data(), fbx_bytes.size(), s_fbx).ok);
	CHECK(s_fbx.meshes.size() == 1u);

	// 8. Pure C ABI check
	EngineScene* cs = scene_create();
	CHECK(cs != nullptr);
	CHECK(scene_import_memory(cs, glb_bytes.data(), glb_bytes.size(), 3) == 1);
	CHECK(scene_mesh_count(cs) == 1);
	CHECK(scene_armature_bone_count(cs, 0) == 3);
	CHECK(scene_clip_duration(cs, 0) > 0.9f);
	uint8_t* out_ptr = nullptr;
	size_t out_sz = 0;
	CHECK(scene_export_memory(cs, 3, &out_ptr, &out_sz) == 1 && out_ptr && out_sz > 12u);
	engine_free_buffer(out_ptr);
	scene_destroy(cs);

	std::printf("ALL ENGINE TESTS PASSED (version %s)\n", engine_version());
	return 0;
}
