# TDD-03: 3-TIER SMART CULLING, MULTIMESH & MOBILE SHADERS
**DOCUMENT ID:** `TDD-03` | **MODULE PATHS:** `res://source/engine/spatial/`, `source/engine/rendering/`, `content/shaders/` | **DEPENDENCIES:** `TDD-01`, `TDD-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc tối ưu hóa kết xuất (Rendering Optimization) cho GPU di động (Adreno, Mali, Apple GPU). Mọi thực thể, địa hình, thực vật và hiệu ứng phải vận hành qua **Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng + Culling Độ Cao Khi Bay** để không bao giờ lãng phí sức mạnh GPU/CPU vẽ các vật thể nằm sau lưng Camera hoặc bị che khuất sau núi/tường, kết hợp **Quản Lý MultiMesh Tự Động (GPU Instancing)** và **Biên Dịch Trước Shader (`PSOPrewarmer`)**.

---

## 1. HỆ THỐNG ẨN/HIỆN THÔNG MINH 3 TẦNG + ALTITUDE CULLING

### 1.1. Tầng 1 — Lọc Bán Kính Lưới Tọa Độ (`SpatialCullingSubsystem` — Ô lưới `32.0m x 32.0m`)
* **Bản Chất Chunk (Tuyệt đối không phải Map `.tscn`):**
  * Ô lưới `32.0m x 32.0m` (`Vector2i(chunk_x, chunk_z)`) chỉ là vùng không gian ảo lọc Bật/Tắt hiển thị quanh Player, **không có quyền thay đổi dữ liệu thế giới**.
* **Giới Hạn Bán Kính Động Theo Thế Giới (`Dynamic Max Render Distance`):**
  * Giá trị thấp nhất: **`1` Chunk (`32m`)** dành cho máy cấu hình yếu.
  * Giá trị tối đa: Tự động tính theo bán kính thực tế của Vùng bản đồ hiện tại (`ceil(region_radius / 32.0)`), với **trần an toàn phần cứng tối đa là `16` Chunks (`512m` bán kính / hơn `1km` đường kính)** để không gây tràn RAM (OOM) trên điện thoại.
  * **HLOD Chân Trời (`Distant Landmark Proxy`):** Các ngọn núi khổng lồ hoặc tháp cao nằm xa hơn `512m` (ngoài tầm của Chunk) dùng mô hình siêu nhẹ (`HLOD` dưới 300 đa giác) luôn hiển thị ở đường chân trời để tạo cảm giác thế giới rộng vô tận.
* **Culling Độ Cao Khi Bay (`Dynamic Altitude Culling`):**
  * Khi người chơi kích hoạt **Hệ thống Bay / Ngự Kiếm** và bay lên độ cao lớn (`altitude_above_ground > 25.0m`), hệ thống tự động ẩn các lớp `MultiMesh` chi tiết nhỏ sát mặt đất (thảm cỏ li ti, đá vụn nhỏ) vì từ trên cao không nhìn thấy, giúp giữ vững `60/90/120 FPS` khi nhìn toàn cảnh từ trên trời.

### 1.2. Tầng 2 — Tự Động Ẩn Vật Thể Nằm Sau Lưng Camera (`Frustum & Back-Camera Culling`)
* Các cụm cảnh vật động, Props và Quái vật gắn **`VisibleOnScreenNotifier3D`** (kèm hộp bao `AABB` khớp kích thước thực).
* **Khi trượt ra sau lưng Camera (`screen_exited`):**
  * Tắt cập nhật xương hoạt ảnh (`AnimationTree.active = false`).
  * Giảm tần suất cập nhật AI từ `60Hz` xuống **`5Hz`** (chỉ kiểm tra khoảng cách di chuyển cơ bản).
  * Tắt các hiệu ứng hạt phụ trợ trên người thực thể đó.
* **Khi quay lại góc nhìn Camera (`screen_entered`):** Khôi phục ngay lập tức `AnimationTree.active = true` và AI `60Hz`.

### 1.3. Tầng 3 — Tự Động Ẩn Vật Thể Bị Che Khuất Phía Trước (`Occlusion Culling`)
* Kích hoạt `rendering/occlusion_culling/use_occlusion_culling = true` trong `project.godot`.
* Lồng ghép các nút **`OccluderInstance3D`** (`BoxOccluder3D` / `PolygonOccluder3D`) bên trong các vách núi, tường thành, tòa nhà lớn để GPU loại bỏ 100% Draw Calls của các đối tượng nằm phía sau vật cản.

---

## 2. HỆ THỐNG QUẢN LÝ `MULTIMESH` TỰ ĐỘNG (`GPU INSTANCING`)

1. **Rải Cảnh Quan & Địa Hình Tự Động (`ProceduralMultiMeshScatter`):**
   * Gom toàn bộ cây cối, bụi cỏ, đá vụn cùng loại vào các **`MultiMeshInstance3D`** phân theo từng ô lưới `32.0m x 32.0m` và gắn thẻ loại chi tiết (`DETAIL_GRASS`, `DETAIL_ROCK`, `DETAIL_TREE`) để hỗ trợ Altitude Culling khi bay.
   * Dựa trên độ cao `Y` và pháp tuyến địa hình (`Normal`), tự động rải cỏ ở đất bằng (`normal.y > 0.85`), rải đá ở vách dốc (`normal.y <= 0.85`), xoay ngẫu nhiên quanh trục `Y` và biến thiên tỷ lệ (`0.8x` – `1.25x`), chỉ tốn **1 Draw Call** cho hàng ngàn vật thể.
2. **Quản Lý Đàn Quái Số Lượng Lớn Bằng `MultiMesh` (`SwarmMultiMeshController`):**
   * Các bầy sinh vật số lượng lớn (50–200 con) dùng `MultiMeshInstance3D` kết hợp **Vertex Animation Texture (VAT)** trong Shader; toàn bộ chuyển động được tính trên GPU qua `instance_custom` (`frame_offset`, `anim_state`), chỉ tốn **1 Draw Call duy nhất**.

---

## 3. MÃ NGUỒN PRODUCTION: `SpatialCullingSubsystem` & `PSOPrewarmer`

### 3.1. `res://source/engine/spatial/spatial_culling_subsystem.gd`
```gdscript
class_name SpatialCullingSubsystem
extends EngineSubsystem

const CHUNK_SIZE: float = 32.0
const HARD_MAX_CHUNKS: int = 16

var _buckets: Dictionary[Vector2i, Array] = {}
var _micro_detail_nodes: Array[Node3D] = []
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
		_micro_detail_nodes.append(visual_node)
	_apply_node_state(visual_node, _visible_cells.has(cell), is_micro_ground_detail)
	return cell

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
	_apply_node_state(visual_node, _visible_cells.has(new_cell), false)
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
	for node: Node3D in nodes:
		if is_instance_valid(node):
			var is_micro: bool = _micro_detail_nodes.has(node)
			_apply_node_state(node, active, is_micro)

func _apply_node_state(node: Node3D, in_range: bool, is_micro: bool) -> void:
	var final_visible: bool = in_range
	if is_micro and _micro_details_hidden_by_altitude:
		final_visible = false
	if node.visible == final_visible:
		return
	node.visible = final_visible
	node.process_mode = Node.PROCESS_MODE_INHERIT if final_visible else Node.PROCESS_MODE_DISABLED

func clear_region_buckets() -> void:
	_buckets.clear()
	_micro_detail_nodes.clear()
	_visible_cells.clear()
	_last_center_cell = Vector2i(999999, 999999)
```

---

## 4. MÃ NGUỒN PRODUCTION: `PSOPrewarmer` & 3 SHADERS MOBILE

### 4.1. `res://source/engine/rendering/pso_prewarmer.gd` (Biên Dịch Trước 100% Shaders Lúc Boot)
```gdscript
class_name PSOPrewarmer
extends EngineSubsystem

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

### 4.2. `res://content/shaders/toon_mobile.gdshader` (Cel-Shading 2 Nấc + Hit Flash + Trạng Thái Băng)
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

	// Hiệu ứng đóng băng toàn thân
	vec3 ice_tint = vec3(0.45, 0.82, 1.0);
	base_col = mix(base_col, mix(base_col, ice_tint, 0.65) + vec3(0.15), freeze_amount);

	// Hiệu ứng nháy trắng khi trúng đòn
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

### 4.3. `res://content/shaders/vegetation_wind.gdshader` (Gió Thực Vật MultiMesh 1 Draw Call)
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

### 4.4. `res://content/shaders/stylized_water.gdshader` (Mặt Nước & Bọt Bờ Tối Ưu Mobile)
```glsl
shader_type spatial;
render_mode cull_back, blend_mix;

uniform sampler2D DEPTH_TEXTURE : hint_depth_texture, filter_linear_mipmap;
uniform sampler2D normal_map_a : hint_normal, filter_linear_mipmap;
uniform sampler2D normal_map_b : hint_normal, filter_linear_mipmap;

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

	float raw_depth = texture(DEPTH_TEXTURE, SCREEN_UV).r;
	vec3 ndc = vec3(SCREEN_UV * 2.0 - 1.0, raw_depth);
	vec4 view_pos = INV_PROJECTION_MATRIX * vec4(ndc, 1.0);
	view_pos.xyz /= view_pos.w;
	float water_depth = max(0.0, VERTEX.z - view_pos.z);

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

## 5. HỆ THỐNG GÓI SHADER CỘNG ĐỒNG (`ShaderPackSubsystem`)

### 5.1. Cấu Trúc Thư Mục `user://shader_packs/` (Hỗ Trợ Song Song Folder & `.zip`)
Người chơi có thể tải các gói Shader (`.zip`) từ cổng Wiki của trò chơi hoặc tạo trực tiếp thư mục giải nén trong `user://shader_packs/` để tùy biến đồ họa từ siêu nhẹ đến siêu thực:

```text
user://shader_packs/
├── active_pack.cfg                              (Lưu tên gói đang kích hoạt, mặc định: "default")
├── ultra_lite_potato/                           (Hỗ trợ đọc trực tiếp thư mục chưa nén)
│   ├── pack.json                                (Tên gói, tác giả, phiên bản, mức yêu cầu phần cứng)
│   ├── shaders/                                 (Chỉ nhận các tệp .gdshader nằm trong Whitelist)
│   └── textures/                                (Chỉ nhận ảnh phụ trợ .png, .jpg, .webp)
└── anime_cinematic.zip                          (Hỗ trợ đọc trực tiếp tệp .zip qua ZIPReader)
```

### 5.2. Quy Tắc Kiểm Duyệt An Toàn (`Whitelist & Security Guard`)
1. **Danh Sách Shader Được Phép Ghi Đè (7 Slots):**
   * `character_toon.gdshader` (Nhân vật, quái vật, trang bị)
   * `environment_terrain.gdshader` (Địa hình, đá, kiến trúc)
   * `vegetation_wind.gdshader` (Cây cối, thảm cỏ)
   * `stylized_water.gdshader` (Mặt nước, sông hồ)
   * `sky_atmosphere.gdshader` (Bầu trời, mây, ánh sáng môi trường)
   * `vfx_particles.gdshader` (Hiệu ứng kỹ năng, hạt ánh sáng)
   * `post_process.gdshader` (Màu sắc tổng thể, Bloom nhẹ, Tone Mapping)
2. **Nghiêm Cấm Tuyệt Đối:** Từ chối ngay lập tức mọi gói chứa tệp mã thực thi hoặc kịch bản (`.gd`, `.cs`, `.pck`, `.so`, `.dll`, `.exe`, `.sh`) hoặc thiếu `pack.json`.

### 5.3. Thiết Kế Trải Nghiệm Bảng Quản Lý (`ShaderPackModal` Trong `SettingsView`)
* **Chống Bấm Nhầm (2 Bước: Chọn Xem -> Bấm Kích Hoạt):**
  * Chạm vào một gói trong danh sách chỉ hiển thị thông tin tóm tắt ở khung bên phải, **không tự động nạp**. Người chơi phải bấm nút **`Kích Hoạt (Apply)`** thì hệ thống mới tiến hành biên dịch và áp dụng.
* **Đánh Dấu Trạng Thái Gọn Nhẹ:**
  * **Hợp lệ:** Hiển thị bình thường, sáng nút `Kích Hoạt`.
  * **Lỗi cấu trúc / Chứa tệp cấm / Sai biên dịch:** **Tô đỏ tên gói + gắn biểu tượng `!`** trong danh sách, vô hiệu hóa nút `Kích Hoạt`. Khi người chơi chạm hoặc trỏ vào gói đó, chỉ hiển thị thông báo ngắn gọn (*"Gói không hợp lệ hoặc lỗi biên dịch Shader"*), tự động giữ nguyên/khôi phục gói mặc định của game để đảm bảo không bao giờ crash.
