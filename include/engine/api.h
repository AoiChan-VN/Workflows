#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
  #if defined(ENGINE_EXPORTS)
    #define ENGINE_API __declspec(dllexport)
  #else
    #define ENGINE_API __declspec(dllimport)
  #endif
#else
  #define ENGINE_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EngineScene EngineScene;

ENGINE_API const char* engine_version(void);
ENGINE_API void engine_free_buffer(void* ptr);

ENGINE_API EngineScene* scene_create(void);
ENGINE_API void scene_destroy(EngineScene* scene);
ENGINE_API void scene_clear(EngineScene* scene);
ENGINE_API void scene_update(EngineScene* scene);

ENGINE_API int32_t scene_add_plane(EngineScene* scene, const char* name, float size);
ENGINE_API int32_t scene_add_cube(EngineScene* scene, const char* name, float size);
ENGINE_API int32_t scene_add_sphere(EngineScene* scene, const char* name, float radius, uint32_t segments, uint32_t rings);

ENGINE_API int32_t scene_mesh_count(const EngineScene* scene);
ENGINE_API int32_t scene_armature_count(const EngineScene* scene);
ENGINE_API int32_t scene_clip_count(const EngineScene* scene);
ENGINE_API int32_t scene_object_count(const EngineScene* scene);
ENGINE_API int32_t scene_mesh_vertex_count(const EngineScene* scene, int32_t mesh_index);
ENGINE_API int32_t scene_mesh_face_count(const EngineScene* scene, int32_t mesh_index);
ENGINE_API int32_t scene_armature_bone_count(const EngineScene* scene, int32_t armature_index);
ENGINE_API float scene_clip_duration(const EngineScene* scene, int32_t clip_index);

// Modeling & MeshOptimizer operators
ENGINE_API int32_t scene_mesh_optimize(EngineScene* scene, int32_t mesh_index);
ENGINE_API int32_t scene_mesh_simplify(EngineScene* scene, int32_t mesh_index, float target_ratio, float target_error);
ENGINE_API int32_t scene_mesh_spatial_sort(EngineScene* scene, int32_t mesh_index);
ENGINE_API int32_t scene_mesh_extrude(EngineScene* scene, int32_t mesh_index, const int32_t* faces, uint32_t face_count, float distance);
ENGINE_API int32_t scene_mesh_inset(EngineScene* scene, int32_t mesh_index, const int32_t* faces, uint32_t face_count, float thickness, float depth);
ENGINE_API int32_t scene_mesh_bevel(EngineScene* scene, int32_t mesh_index, const int32_t* faces, uint32_t face_count, float width, uint32_t segments);
ENGINE_API int32_t scene_mesh_subdivide(EngineScene* scene, int32_t mesh_index, uint32_t levels);
ENGINE_API int32_t scene_mesh_mirror(EngineScene* scene, int32_t mesh_index, uint32_t axis_mask, float merge_threshold);
ENGINE_API int32_t scene_mesh_remesh_voxel(EngineScene* scene, int32_t mesh_index, float voxel_size);
ENGINE_API int32_t scene_mesh_unwrap_uv(EngineScene* scene, int32_t mesh_index);

// BVH Raycast (returns 1 on hit, 0 on miss)
ENGINE_API int32_t scene_raycast_mesh(
	const EngineScene* scene,
	int32_t mesh_index,
	const float origin[3],
	const float dir[3],
	float* out_distance,
	float out_point[3],
	float out_normal[3],
	uint32_t* out_tri_index
);

// Auto-rig, Animation, IK & LBS/DQS Skinning
ENGINE_API int32_t scene_auto_rig_mesh(EngineScene* scene, int32_t mesh_index, int32_t armature_index, float falloff);
ENGINE_API int32_t scene_deform_skinned_mesh(
	const EngineScene* scene,
	int32_t mesh_index,
	int32_t armature_index,
	int32_t clip_index,
	float time,
	int32_t skin_mode,
	float dq_blend,
	float* out_positions_xyz,
	float* out_normals_xyz,
	uint32_t max_vertices
);

// I/O: fmt 0=Auto, 1=OBJ, 2=glTF, 3=GLB, 4=FBX
ENGINE_API int32_t scene_import_memory(EngineScene* scene, const uint8_t* data, size_t size, int32_t fmt);
ENGINE_API int32_t scene_export_memory(const EngineScene* scene, int32_t fmt, uint8_t** out_data, size_t* out_size);
ENGINE_API int32_t scene_import_file(EngineScene* scene, const char* path, int32_t fmt);
ENGINE_API int32_t scene_export_file(const EngineScene* scene, const char* path, int32_t fmt);

#ifdef __cplusplus
}
#endif
