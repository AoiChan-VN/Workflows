#include "engine/accel.h"
#include "engine/api.h"
#include "engine/io.h"
#include "engine/modeling.h"
#include "engine/scene.h"
#include "engine/sculpt.h"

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
	Bone root; root.name = "Root"; root.parent = -1; root.length = 1.0f;
	Bone mid;  mid.name  = "Mid";  mid.parent  = 0;  mid.length  = 1.0f; mid.rest_local.position = Vec3(0.0f, 1.0f, 0.0f);
	Bone tip;  tip.name  = "Tip";  tip.parent  = 1;  tip.length  = 0.8f; tip.rest_local.position = Vec3(0.0f, 1.0f, 0.0f);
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

	// 3. Blender-class Modeling Ops (Extrude, Inset, Bevel, LoopCut, Mirror, Taubin Smooth, Recalc Normals, Catmull-Clark)
	{
		Mesh box = Mesh::make_cube(2.0f);
		CHECK(modeling::extrude_faces(box, {0}, 0.5f));
		CHECK(box.face_count() == 10u);
		CHECK(modeling::inset_faces(box, {0}, 0.25f, 0.1f));
		CHECK(modeling::bevel_faces(box, {0}, 0.1f, 2u));
		CHECK(modeling::loop_cut(box, box.face_indices[0], box.face_indices[1], 1u));
		CHECK(modeling::subdivide_catmull_clark(box, 1u));
		CHECK(modeling::smooth_laplacian(box, 0.4f, 1u));
		CHECK(modeling::recalculate_normals_outside(box));
		CHECK(modeling::mirror_mesh(box, 1u, 1e-4f));
		CHECK(box.is_valid());
	}

	// 4. Watertight Surface-Nets Voxel Remesh (All-Quads)
	{
		Mesh vox = Mesh::make_sphere(1.0f, 12u, 10u);
		CHECK(modeling::remesh_voxel(vox, 0.22f));
		CHECK(vox.is_valid() && vox.face_count() > 20u);
		for (size_t fi = 0; fi < vox.face_count(); ++fi) {
			CHECK((vox.face_offsets[fi + 1u] - vox.face_offsets[fi]) == 4u);
		}
	}

	// 5. xatlas UV Unwrap
	{
		Mesh uv_cube = Mesh::make_cube(1.0f);
		CHECK(modeling::unwrap_uv(uv_cube));
		CHECK(uv_cube.uvs.size() == uv_cube.positions.size());
		for (const Vec2& uv : uv_cube.uvs) {
			CHECK(uv.x >= -1e-4f && uv.x <= 1.0001f && uv.y >= -1e-4f && uv.y <= 1.0001f);
		}
	}

	// 6. Sculpting (8 Brushes, Mask Lock, 3-Axis Symmetry, Incremental Delta Undo/Redo)
	{
		Mesh sc = Mesh::make_sphere(1.0f, 16u, 12u);
		const Vec3 orig_p0 = sc.positions[0];
		sculpt::HistoryStack hist;
		// Paint mask on top pole (+Y)
		sculpt::BrushParams mask_bp;
		mask_bp.mode = sculpt::BrushMode::Mask;
		mask_bp.radius = 0.5f;
		mask_bp.strength = 1.0f;
		CHECK(sculpt::apply_brush(sc, &hist, mask_bp, Vec3(0.0f, 1.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f), Vec3()));
		CHECK(sc.masks[0] > 0.9f);
		// Draw with Symmetry X at (+0.7, 0.0, 0.7): masked pole must stay untouched, side moves
		sculpt::BrushParams draw_bp;
		draw_bp.mode = sculpt::BrushMode::Draw;
		draw_bp.radius = 0.45f;
		draw_bp.strength = 0.8f;
		draw_bp.sym_x = true;
		CHECK(sculpt::apply_brush(sc, &hist, draw_bp, Vec3(0.707f, 0.0f, 0.707f), Vec3(0.707f, 0.0f, 0.707f), Vec3()));
		CHECK(length(sc.positions[0] - orig_p0) < 1e-5f);
		// Undo both sculpt & mask
		CHECK(hist.undo(sc));
		CHECK(hist.undo(sc));
		CHECK(sc.masks[0] < 1e-5f);
		CHECK(hist.redo(sc));
		CHECK(sc.masks[0] > 0.9f);
	}

	// 7. Image PNG round-trip (stb_image / stb_image_write)
	{
		ImageData src;
		src.width = 4u; src.height = 4u; src.channels = 4u;
		src.rgba.assign(64u, 200u);
		src.rgba[0] = 42u; src.rgba[1] = 99u; src.rgba[2] = 177u; src.rgba[3] = 255u;
		std::vector<uint8_t> png;
		CHECK(encode_png(src, png).ok);
		ImageData dst;
		CHECK(decode_image(png.data(), png.size(), dst).ok);
		CHECK(dst.width == 4u && dst.height == 4u && dst.rgba[0] == 42u && dst.rgba[1] == 99u && dst.rgba[2] == 177u);
	}

	// 8. Armature, Animation, ALL 4 IK solvers & LBS/DQS Skinning
	Armature arm = make_test_armature();
	Clip clip = make_test_clip();
	{
		Armature a = arm;
		IKConstraint ik; ik.mode = IKMode::TwoBone; ik.chain = {0, 1};
		ik.target_world = Vec3(0.8f, 1.2f, 0.0f); ik.pole_world = Vec3(0.0f, 1.0f, 1.0f); ik.has_pole = true;
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose(); a.solve_ik(p);
		CHECK(length(mat4_transform_point(p.world[1], Vec3(0.0f, a.bones[1].length, 0.0f)) - ik.target_world) < 0.05f);
	}
	{
		Armature a = arm;
		IKConstraint ik; ik.mode = IKMode::Fabrik; ik.chain = {0, 1, 2};
		ik.target_world = Vec3(1.2f, 1.6f, 0.2f); ik.iterations = 24u;
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose(); a.solve_ik(p);
		CHECK(length(mat4_transform_point(p.world[2], Vec3(0.0f, a.bones[2].length, 0.0f)) - ik.target_world) < 0.05f);
	}
	{
		Armature a = arm;
		a.bones[1].use_limits = true; a.bones[1].min_euler_rad = Vec3(-1.5f, -0.5f, -1.5f); a.bones[1].max_euler_rad = Vec3(1.5f, 0.5f, 1.5f);
		IKConstraint ik; ik.mode = IKMode::Ccd; ik.chain = {0, 1, 2};
		ik.target_world = Vec3(1.0f, 1.7f, 0.3f); ik.iterations = 32u;
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose(); a.solve_ik(p);
		CHECK(length(mat4_transform_point(p.world[2], Vec3(0.0f, a.bones[2].length, 0.0f)) - ik.target_world) < 0.1f);
	}
	{
		Armature a = arm;
		IKConstraint ik; ik.mode = IKMode::Aim; ik.chain = {2};
		ik.target_world = Vec3(5.0f, 2.0f, 0.0f);
		a.constraints.push_back(ik);
		Pose p = a.create_rest_pose(); a.solve_ik(p);
		const Vec3 fwd = normalize_safe(mat4_transform_vector(p.world[2], Vec3(0.0f, 1.0f, 0.0f)));
		const Vec3 want = normalize_safe(ik.target_world - mat4_get_translation(p.world[2]));
		CHECK(dot(fwd, want) > 0.99f);
	}

	Scene scene;
	Mesh rigged_cube = Mesh::make_cube(1.0f);
	rigged_cube.name = "RiggedCube";
	skin::bind_automatic_weights(rigged_cube, arm, 2.0f);
	Pose pose = arm.create_rest_pose();
	arm.apply_clip(pose, clip, 0.5f, 1.0f, false);
	arm.evaluate_fk(pose); arm.update_skin_matrices(pose);
	std::vector<Vec3> lbs_p, lbs_n, dqs_p, dqs_n;
	skin::deform(rigged_cube, pose, SkinMode::LinearBlend, 0.0f, lbs_p, lbs_n);
	skin::deform(rigged_cube, pose, SkinMode::DualQuaternion, 1.0f, dqs_p, dqs_n);
	CHECK(lbs_p.size() == rigged_cube.positions.size() && dqs_p.size() == rigged_cube.positions.size());

	Object obj; obj.name = "Character"; obj.mesh_index = scene.add_mesh(rigged_cube); obj.armature_index = scene.add_armature(arm);
	scene.add_clip(clip); scene.add_object(obj); scene.update_transforms();

	// 9. OBJ / glTF / GLB / FBX Round-Trips + Pure C ABI
	std::string obj_txt; CHECK(export_obj(scene, obj_txt).ok);
	Scene s_obj; CHECK(import_obj(obj_txt, s_obj).ok && s_obj.meshes.size() == 1u);

	std::vector<uint8_t> gltf_b; CHECK(export_gltf(scene, false, gltf_b).ok);
	Scene s_gltf; CHECK(import_gltf(gltf_b.data(), gltf_b.size(), s_gltf).ok && s_gltf.armatures.size() == 1u && s_gltf.clips.size() == 1u);

	std::vector<uint8_t> glb_b; CHECK(export_gltf(scene, true, glb_b).ok);
	Scene s_glb; CHECK(import_gltf(glb_b.data(), glb_b.size(), s_glb).ok && s_glb.armatures.size() == 1u && s_glb.clips.size() == 1u);

	std::vector<uint8_t> fbx_b; CHECK(export_fbx(scene, fbx_b).ok);
	Scene s_fbx; CHECK(import_fbx(fbx_b.data(), fbx_b.size(), s_fbx).ok && s_fbx.meshes.size() == 1u);

	EngineScene* cs = scene_create(); CHECK(cs != nullptr);
	const int32_t c_mi = scene_add_cube(cs, "C", 1.0f); CHECK(c_mi == 0);
	const int32_t f0 = 0;
	CHECK(scene_mesh_inset(cs, c_mi, &f0, 1u, 0.25f, 0.1f) == 1);
	CHECK(scene_mesh_unwrap_uv(cs, c_mi) == 1);
	CHECK(scene_mesh_remesh_voxel(cs, c_mi, 0.25f) == 1);
	uint8_t* out_ptr = nullptr; size_t out_sz = 0;
	CHECK(scene_export_memory(cs, 3, &out_ptr, &out_sz) == 1 && out_ptr && out_sz > 12u);
	engine_free_buffer(out_ptr);
	scene_destroy(cs);

	std::printf("ALL ENGINE TESTS PASSED (version %s)\n", engine_version());
	return 0;
}
