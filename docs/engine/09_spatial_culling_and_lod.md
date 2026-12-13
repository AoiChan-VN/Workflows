# Engine 09: 3-Tier Spatial Culling, Visibility Range & Altitude Culling

**Document ID:** `ENG-09`  
**Module Path:** `res://source/engine/spatial/spatial_culling_subsystem.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-01`

---

## 1. Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng + Altitude Culling

1. **Tầng 1 — Lưới Không Gian `32.0m x 32.0m` (`SpatialCullingSubsystem`) & C++ `visibility_range`:**
   * Cảnh tĩnh: gắn `GeometryInstance3D.visibility_range_begin / end` để `RenderingServer` C++ tự loại bỏ theo khoảng cách mà không tốn chu kỳ GDScript.
   * Cảnh động & chi tiết nhỏ (`micro_detail`): chia vào ô lưới ảo `32m x 32m`, bán kính hiển thị `1 -> 16` Chunks (`512m` tối đa).
   * **Altitude Culling (`altitude > 25.0m`):** Khi nhân vật bay cao trên 25m, tắt ngay toàn bộ cụm cỏ/đá nhỏ dưới mặt đất để giữ ổn định 60–120 FPS trên `gl_compatibility`.
2. **Tầng 2 — Frustum & Back-Camera Culling (`VisibleOnScreenNotifier3D`):**
   * Quái vật/cụm cảnh ra ngoài góc nhìn Camera -> tắt `AnimationTree.active = false`, hạ AI tick từ `60Hz` xuống `5Hz`.
3. **Tầng 3 — Occlusion Culling (`OccluderInstance3D`):**
   * Đặt `BoxOccluder3D` / `PolygonOccluder3D` trong vách núi và tường thành lớn, bật `use_occlusion_culling = true` trong `project.godot`.

---

## 2. Mã Nguồn Chuẩn Production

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
		if _buckets[old_cell].is_empty():
			_buckets.erase(old_cell)
	if not _buckets.has(new_cell):
		var list: Array = []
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
	elif node.has_method(&"on_culling_visibility_changed"):
		node.call(&"on_culling_visibility_changed", final_visible)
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
