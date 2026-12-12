# TDD-03: 3-TIER SMART CULLING, MULTIMESH, SHADERS & SHADER PACKS
**DOCUMENT ID:** `TDD-03` | **MODULE PATHS:** `res://source/engine/spatial/`, `source/engine/rendering/`, `assets/shaders/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Mọi thực thể, địa hình, thực vật và hiệu ứng phải vận hành qua **Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng + Culling Độ Cao Khi Bay** kết hợp **C++ RenderingServer (`visibility_range`, `MultiMesh`, `OcclusionCulling`)** và **Biên Dịch Trước Shader (`PsoPrewarmer`)**.

---

## 1. HỆ THỐNG ẨN/HIỆN THÔNG MINH 3 TẦNG + ALTITUDE CULLING

### 1.1. Tầng 1 — Lọc Bán Kính Lưới Tọa Độ (`SpatialCullingSubsystem` — Ô lưới `32.0m x 32.0m`)
* **Cảnh tĩnh:** Ưu tiên gắn **`GeometryInstance3D.visibility_range_begin / end`** để C++ `RenderingServer` tự lọc hiển thị theo khoảng cách mà không tốn vòng lặp GDScript.
* **Cảnh động & Micro-detail (`32.0m x 32.0m`):** Ô lưới ảo chỉ lọc Bật/Tắt hiển thị quanh Player từ **`1` Chunk (`32m`)** đến trần phần cứng **`16` Chunks (`512m` bán kính)**.
* **HLOD Chân Trời (`Distant Landmark Proxy`):** Núi/tháp xa hơn `512m` dùng mô hình `< 300` đa giác luôn hiển thị ở chân trời.
* **Culling Độ Cao Khi Bay (`altitude > 25.0m`):** Khi bay cao hơn `25.0m` so với mặt đất, tự động ẩn các cụm `MultiMesh` cỏ/đá nhỏ dưới đất để giữ vững `60/90/120 FPS`.

### 1.2. Tầng 2 — Tự Động Ẩn Vật Thể Nằm Sau Lưng Camera (`Frustum & Back-Camera Culling`)
* Gắn **`VisibleOnScreenNotifier3D`** khớp AABB lên cụm cảnh động và Quái vật:
  * Khi `screen_exited`: tắt `AnimationTree.active = false`, hạ AI từ `60Hz` xuống **`5Hz`**, tắt hạt phụ trợ.
  * Khi `screen_entered`: khôi phục ngay `AnimationTree.active = true` và AI `60Hz`.

### 1.3. Tầng 3 — Tự Động Ẩn Vật Thể Bị Che Khuất Phía Trước (`Occlusion Culling`)
* Bật `rendering/occlusion_culling/use_occlusion_culling = true` trong `project.godot` và đặt **`OccluderInstance3D`** (`BoxOccluder3D` / `PolygonOccluder3D`) bên trong vách núi, tường thành, tòa nhà lớn.

---

## 2. HỆ THỐNG QUẢN LÝ `MULTIMESH` TỰ ĐỘNG (`GPU INSTANCING`)

1. **`MultiMeshScatter` (`res://source/engine/rendering/multimesh_scatter.gd`):** Gom cây cối, bụi cỏ, đá vụn vào `MultiMeshInstance3D` theo ô `32m x 32m` (`RenderingServer.multimesh_instance_set_transform()`), gắn thẻ micro-detail để hỗ trợ Altitude Culling.
2. **`SwarmMultiMesh` (`res://source/gameplay/actors/swarm_multimesh.gd`):** Quản lý bầy sinh vật 50–200 con bằng `MultiMeshInstance3D` + **Vertex Animation Texture (VAT)** truyền `frame_offset`, `anim_state` qua `instance_custom` (chỉ tốn **1 Draw Call**).

---

## 3. MÃ NGUỒN PRODUCTION: `SpatialCullingSubsystem`, `PsoPrewarmer` & 3 SHADERS MOBILE

### 3.1. `res://source/engine/spatial/spatial_culling_subsystem.gd` ($O(1)$ Set + Pool Safe Unregister)
```gdscript
# res://source/engine/spatial/spatial_culling_subsystem.gd
class_name SpatialCullingSubsystem
extends SubsystemContract

const CHUNK_SIZE: float = 32.0
const HARD_MAX_CHUNKS: int = 16

var _buckets: Dictionary[Vector2i, Array] = {}
var _micro_detail_set: Dictionary[Node3D, bool] = {}
var _visible_cells: Dictionary[Vector2i, bool] = {}
var _last_center_cell: Vector2i = Vector2i(999999, 999999)
var _region_max_chunks: int = 8
var _micro_details_hidden_by_altitude: bool = false

func set_region_world_radius(world_radius_meters: float) -> void:
	var calculated: int = int(ceilf(world_radius_meters / CHUNK_SIZE))
	_region_max_chunks = clampi(calculated, 1, HARD_MAX_CHUNKS)

func get_effective_max_chunks() -> int:
	return _region_max_chunks

func register_visual(visual_node: Node3D, world_pos: Vector3, is_micro_ground_detail: bool = false) -> Vector2i:
	var cell: Vector2i = world_to_cell(world_pos)
	if not _buckets.has(cell):
		var list: Array[Node3D] = []
		_buckets[cell] = list
	_buckets[cell].append(visual_node)
	if is_micro_ground_detail:
		_micro_detail_set[visual_node] = true
	_apply_node_state(visual_node, _visible_cells.has(cell), is_micro_ground_detail)
	return cell

func unregister_visual(visual_node: Node3D, cell: Vector2i) -> void:
	if _buckets.has(cell):
		_buckets[cell].erase(visual_node)
		if _buckets[cell].is_empty():
			_buckets.erase(cell)
	_micro_detail_set.erase(visual_node)

func relocate_dynamic_visual(visual_node: Node3D, old_cell: Vector2i, new_pos: Vector3) -> Vector2i:
	var new_cell: Vector2i = world_to_cell(new_pos)
	if old_cell == new_cell:
		return old_cell
	if _buckets.has(old_cell):
		_buckets[old_cell].erase(visual_node)
	if not _buckets.has(new_cell):
		var list: Array[Node3D] = []
		_buckets[new_cell] = list
	_buckets[new_cell].append(visual_node)
	var is_micro: bool = _micro_detail_set.has(visual_node)
	_apply_node_state(visual_node, _visible_cells.has(new_cell), is_micro)
	return new_cell

func update_culling_window(player_pos: Vector3, requested_chunks: int, altitude_above_ground: float = 0.0, force_refresh: bool = false) -> void:
	var hide_micro: bool = altitude_above_ground > 25.0
	if hide_micro != _micro_details_hidden_by_altitude:
		_micro_details_hidden_by_altitude = hide_micro
		force_refresh = true

	var center: Vector2i = world_to_cell(player_pos)
	if center == _last_center_cell and not force_refresh:
		return
	_last_center_cell = center

	var radius: int = clampi(requested_chunks, 1, _region_max_chunks)
	var radius_sq: int = radius * radius + 1
	var target_cells: Dictionary[Vector2i, bool] = {}

	for dx: int in range(-radius, radius + 1):
		for dz: int in range(-radius, radius + 1):
			if (dx * dx + dz * dz) <= radius_sq:
				target_cells[Vector2i(center.x + dx, center.y + dz)] = true

	for old_cell: Vector2i in _visible_cells.keys():
		if not target_cells.has(old_cell):
			_set_cell_active(old_cell, false)
			_visible_cells.erase(old_cell)

	for new_cell: Vector2i in target_cells.keys():
		if not _visible_cells.has(new_cell) or force_refresh:
			_set_cell_active(new_cell, true)
			_visible_cells[new_cell] = true

func world_to_cell(world_pos: Vector3) -> Vector2i:
	return Vector2i(
		int(floorf(world_pos.x / CHUNK_SIZE)),
		int(floorf(world_pos.z / CHUNK_SIZE))
	)

func _set_cell_active(cell: Vector2i, active: bool) -> void:
	if not _buckets.has(cell):
		return
	var nodes: Array = _buckets[cell]
	for item: Variant in nodes:
		var node: Node3D = item as Node3D
		if is_instance_valid(node):
			var is_micro: bool = _micro_detail_set.has(node)
			_apply_node_state(node, active, is_micro)

func _apply_node_state(node: Node3D, in_range: bool, is_micro: bool) -> void:
	var final_visible: bool = in_range
	if is_micro and _micro_details_hidden_by_altitude:
		final_visible = false
	if node is CullableContract:
		(node as CullableContract).on_culling_visibility_changed(final_visible)
	if node.visible == final_visible:
		return
	node.visible = final_visible
	node.process_mode = Node.PROCESS_MODE_INHERIT if final_visible else Node.PROCESS_MODE_DISABLED

func clear_region_buckets() -> void:
	_buckets.clear()
	_micro_detail_set.clear()
	_visible_cells.clear()
	_last_center_cell = Vector2i(999999, 999999)
```

### 3.2. `res://source/engine/rendering/pso_prewarmer.gd`
```gdscript
# res://source/engine/rendering/pso_prewarmer.gd
class_name PsoPrewarmer
extends SubsystemContract

func prewarm_materials(materials: Array[Material]) -> void:
	if materials.is_empty():
		return
	var staging_root: Node3D = Node3D.new()
	staging_root.name = &"ShaderPrewarmStaging"
	add_child(staging_root)

	var quad: QuadMesh = QuadMesh.new()
	quad.size = Vector2(0.1, 0.1)

	for i: int in range(materials.size()):
		var mat: Material = materials[i]
		if mat == null:
			continue
		var mesh_inst: MeshInstance3D = MeshInstance3D.new()
		mesh_inst.mesh = quad
		mesh_inst.material_override = mat
		mesh_inst.position = Vector3(float(i) * 0.2, -500.0, 0.0)
		staging_root.add_child(mesh_inst)

	await get_tree().process_frame
	await get_tree().process_frame
	staging_root.queue_free()
```

### 3.3. `res://assets/shaders/toon_mobile.gdshader`
```glsl
shader_type spatial;
render_mode cull_back, diffuse_toon, specular_toon;

uniform sampler2D albedo_tex : source_color, filter_linear_mipmap;
uniform vec4 tint_color : source_color = vec4(1.0, 1.0, 1.0, 1.0);
uniform vec4 rim_color : source_color = vec4(0.85, 0.92, 1.0, 1.0);
uniform float rim_power : hint_range(1.0, 8.0) = 3.5;

instance uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;
instance uniform float freeze_amount : hint_range(0.0, 1.0) = 0.0;

void fragment() {
	vec4 tex = texture(albedo_tex, UV) * tint_color;
	vec3 base_col = tex.rgb;

	float ndotv = 1.0 - max(dot(NORMAL, VIEW), 0.0);
	float rim = pow(ndotv, rim_power);
	base_col += rim_color.rgb * rim * 0.35;

	vec3 ice_tint = vec3(0.45, 0.82, 1.0);
	base_col = mix(base_col, mix(base_col, ice_tint, 0.65) + vec3(0.15), freeze_amount);
	base_col = mix(base_col, vec3(1.0, 0.96, 0.9), hit_flash);

	ALBEDO = base_col;
	ROUGHNESS = mix(0.75, 0.2, freeze_amount);
}

void light() {
	float ndotl = dot(NORMAL, LIGHT);
	float toon_step = smoothstep(0.42, 0.52, ndotl);
	DIFFUSE_LIGHT += ALBEDO * LIGHT_COLOR * ATTENUATION * mix(0.45, 1.0, toon_step);
}
```

### 3.4. `res://assets/shaders/vegetation_wind.gdshader`
```glsl
shader_type spatial;
render_mode cull_disabled, diffuse_toon;

uniform sampler2D leaf_tex : source_color, filter_linear_mipmap;
uniform float alpha_cutoff : hint_range(0.0, 1.0) = 0.45;
uniform float sway_speed : hint_range(0.5, 6.0) = 2.4;

global uniform float wind_strength;
global uniform vec2 wind_direction;

void vertex() {
	vec3 world_origin = MODEL_MATRIX[3].xyz;
	float weight = clamp(1.0 - UV.y, 0.0, 1.0);
	float phase = TIME * sway_speed + world_origin.x * 0.45 + world_origin.z * 0.45;
	float wave = sin(phase) * wind_strength * weight * 0.35;
	VERTEX.x += wind_direction.x * wave;
	VERTEX.z += wind_direction.y * wave;
}

void fragment() {
	vec4 tex = texture(leaf_tex, UV);
	if (tex.a < alpha_cutoff) {
		discard;
	}
	ALBEDO = tex.rgb;
	ROUGHNESS = 0.85;
}
```

### 3.5. `res://assets/shaders/stylized_water.gdshader` (Cross-Backend Depth + Fallback Không Depth)
```glsl
shader_type spatial;
render_mode cull_back, blend_mix;

uniform sampler2D DEPTH_TEXTURE : hint_depth_texture, filter_linear_mipmap;
uniform sampler2D normal_map_a : hint_normal, filter_linear_mipmap;
uniform sampler2D normal_map_b : hint_normal, filter_linear_mipmap;

uniform bool use_depth_foam = true;
uniform vec4 shallow_color : source_color = vec4(0.18, 0.68, 0.78, 0.78);
uniform vec4 deep_color : source_color = vec4(0.04, 0.24, 0.42, 0.94);
uniform vec4 foam_color : source_color = vec4(0.95, 0.98, 1.0, 0.92);
uniform float foam_depth_threshold : hint_range(0.1, 3.0) = 0.85;

void fragment() {
	vec2 uv_a = UV * 6.0 + vec2(TIME * 0.025, TIME * 0.018);
	vec2 uv_b = UV * 6.0 + vec2(-TIME * 0.018, TIME * 0.024);
	vec3 n_a = texture(normal_map_a, uv_a).rgb;
	vec3 n_b = texture(normal_map_b, uv_b).rgb;
	NORMAL_MAP = normalize(mix(n_a, n_b, 0.5));

	float water_depth = 2.0;
	if (use_depth_foam) {
		float raw_depth = texture(DEPTH_TEXTURE, SCREEN_UV).r;
#if CURRENT_RENDERER == RENDERER_COMPATIBILITY
		vec3 ndc = vec3(SCREEN_UV * 2.0 - 1.0, raw_depth * 2.0 - 1.0);
#else
		vec3 ndc = vec3(SCREEN_UV * 2.0 - 1.0, raw_depth);
#endif
		vec4 view_pos = INV_PROJECTION_MATRIX * vec4(ndc, 1.0);
		view_pos.xyz /= view_pos.w;
		water_depth = max(0.0, VERTEX.z - view_pos.z);
	} else {
		water_depth = clamp(COLOR.r * 4.0, 0.0, 4.0);
	}

	float depth_factor = clamp(water_depth / 4.0, 0.0, 1.0);
	vec4 water_col = mix(shallow_color, deep_color, depth_factor);
	float foam_mask = 1.0 - smoothstep(0.0, foam_depth_threshold, water_depth);

	ALBEDO = mix(water_col.rgb, foam_color.rgb, foam_mask * foam_color.a);
	ALPHA = clamp(water_col.a + foam_mask * 0.25, 0.0, 1.0);
	ROUGHNESS = 0.12;
	SPECULAR = 0.65;
}
```

---

## 4. HỆ THỐNG GÓI SHADER CỘNG ĐỒNG (`ShaderPackSubsystem`)

* **Vị trí code:** `res://source/engine/rendering/shader_pack_subsystem.gd` & `res://source/gameplay/ui/shader_pack_modal.tscn/.gd`.
* **Thư mục `user://shader_packs/`:** Hỗ trợ song song thư mục giải nén và tệp `.zip` (đọc trực tiếp qua `ZIPReader`).
* **Whitelist 7 Slots được phép ghi đè:** `character_toon.gdshader`, `environment_terrain.gdshader`, `vegetation_wind.gdshader`, `stylized_water.gdshader`, `sky_atmosphere.gdshader`, `vfx_particles.gdshader`, `post_process.gdshader`.
* **Bảo mật:** Từ chối ngay lập tức gói thiếu `pack.json` hoặc chứa `.gd`, `.cs`, `.pck`, `.so`, `.dll`, `.exe`, `.sh`.
* **Trải nghiệm (`ShaderPackModal`):** Chạm để xem thông tin -> Phải bấm **`Kích Hoạt (Apply)`** mới biên dịch. Gói lỗi tô đỏ + biểu tượng `!`, tự giữ nguyên gói mặc định.
