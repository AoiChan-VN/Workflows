#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "engine/rig.h"

namespace engine {

struct Material {
	std::string name;
	Vec4 base_color = Vec4(0.8f, 0.8f, 0.8f, 1.0f);
	float metallic = 0.0f;
	float roughness = 0.5f;
	std::string albedo_uri;
	std::string normal_uri;
};

struct Object {
	std::string name;
	int32_t parent = -1;
	Transform local;
	Mat4 world = Mat4::identity();
	int32_t mesh_index = -1;
	int32_t armature_index = -1;
	int32_t material_index = -1;
	bool visible = true;
};

// Data-block container
class Scene {
public:
	std::vector<Mesh> meshes;
	std::vector<Armature> armatures;
	std::vector<Clip> clips;
	std::vector<Material> materials;
	std::vector<Object> objects;

	void clear();
	int32_t add_material(Material mat);
	int32_t add_mesh(Mesh mesh);
	int32_t add_armature(Armature armature);
	int32_t add_clip(Clip clip);
	int32_t add_object(Object obj);

	int32_t find_object(const std::string& name) const;
	int32_t find_mesh(const std::string& name) const;
	int32_t find_armature(const std::string& name) const;
	int32_t find_clip(const std::string& name) const;

	void update_transforms();
	void apply_shape_keys(const Mesh& mesh, std::vector<Vec3>& out_positions) const;
};

} // namespace engine
