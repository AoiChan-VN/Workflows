#include "engine/scene.h"

namespace engine {

void Scene::clear() {
	meshes.clear();
	armatures.clear();
	clips.clear();
	materials.clear();
	objects.clear();
}

int32_t Scene::add_material(Material mat) {
	materials.push_back(std::move(mat));
	return static_cast<int32_t>(materials.size() - 1u);
}

int32_t Scene::add_mesh(Mesh mesh) {
	meshes.push_back(std::move(mesh));
	return static_cast<int32_t>(meshes.size() - 1u);
}

int32_t Scene::add_armature(Armature armature) {
	armatures.push_back(std::move(armature));
	return static_cast<int32_t>(armatures.size() - 1u);
}

int32_t Scene::add_clip(Clip clip) {
	clips.push_back(std::move(clip));
	return static_cast<int32_t>(clips.size() - 1u);
}

int32_t Scene::add_object(Object obj) {
	objects.push_back(std::move(obj));
	return static_cast<int32_t>(objects.size() - 1u);
}

int32_t Scene::find_object(const std::string& name) const {
	for (size_t i = 0; i < objects.size(); ++i) {
		if (objects[i].name == name) return static_cast<int32_t>(i);
	}
	return -1;
}

int32_t Scene::find_mesh(const std::string& name) const {
	for (size_t i = 0; i < meshes.size(); ++i) {
		if (meshes[i].name == name) return static_cast<int32_t>(i);
	}
	return -1;
}

int32_t Scene::find_armature(const std::string& name) const {
	for (size_t i = 0; i < armatures.size(); ++i) {
		if (armatures[i].name == name) return static_cast<int32_t>(i);
	}
	return -1;
}

int32_t Scene::find_clip(const std::string& name) const {
	for (size_t i = 0; i < clips.size(); ++i) {
		if (clips[i].name == name) return static_cast<int32_t>(i);
	}
	return -1;
}

void Scene::update_transforms() {
	const size_t n = objects.size();
	std::vector<uint8_t> done(n, 0u);
	auto eval_obj = [&](auto& self, size_t idx, int depth) -> void {
		if (done[idx]) return;
		const Mat4 lm = mat4_from_transform(objects[idx].local);
		const int32_t p = objects[idx].parent;
		if (p >= 0 && static_cast<size_t>(p) < n && depth < static_cast<int>(n)) {
			self(self, static_cast<size_t>(p), depth + 1);
			objects[idx].world = mat4_mul(objects[p].world, lm);
		} else {
			objects[idx].world = lm;
		}
		done[idx] = 1u;
	};
	for (size_t i = 0; i < n; ++i) eval_obj(eval_obj, i, 0);
}

void Scene::apply_shape_keys(const Mesh& mesh, std::vector<Vec3>& out_positions) const {
	out_positions = mesh.positions;
	for (const ShapeKey& sk : mesh.shape_keys) {
		if (std::fabs(sk.weight) <= k_eps || sk.deltas.size() != out_positions.size()) continue;
		for (size_t i = 0; i < out_positions.size(); ++i) {
			out_positions[i] += sk.deltas[i] * sk.weight;
		}
	}
}

} // namespace engine
