# Gameplay 07: Dual-Layer Status Effects & Species Domain Rules (`StatusEffect`)

**Document ID:** `GDD-07`  
**Module Path:** `res://source/gameplay/combat/status_effect.gd`  
**Dependencies:** `STD-01`, `ENG-10`, `ENG-11`, `GDD-01`

---

## 1. Hiển Thị Trạng Thái Bất Lợi Kép (`StatusEffect`)

* **Lớp 1 — Toàn Thân (Shader Uniform + Socket VFX từ `VfxPool`):**
  * `STUN`: Gắn vòng sao từ `VfxPool` vào `HeadTopSocket` + kích hoạt state choáng trên `AnimationTree`.
  * `FREEZE`: Gọi `mesh.set_instance_shader_parameter(&"freeze_amount", 1.0)` trên `toon_mobile.gdshader` + tạm dừng `AnimationTree.active = false`.
  * `BURN` / `POISON`: Gắn hạt lửa/khói độc từ `VfxPool` vào `ChestSocket`, tích sát thương theo tick `1.0s` (không dùng `_process` mỗi frame).
* **Lớp 2 — Icon 2D Trên HUD:** Chỉ hiển thị biểu tượng đếm ngược dưới thanh máu Boss/Mục tiêu đang khóa để tránh rối mắt trên màn hình điện thoại.

---

## 2. Ma Trận Phân Loại Sinh Vật Theo Loài (`res://data/schemas/species.json`)

| Mã Loài (`SpeciesType`) | Miền Vận Động (`LocomotionDomain`) | Quy Tắc Vật Lý & Năng Lực Bắt Buộc |
| :--- | :--- | :--- |
| `BEAST` / `HUMANOID` / `CONSTRUCT` | `TERRESTRIAL` (Mặt đất) | Chịu trọng lực (`is_on_floor()`), cấm gắn `FlightAbility`, kiểm tra mép vực qua `PhysicsServer3D` raycast. |
| `AVIAN` / `DRAGON` / `SKY_SPIRIT` | `AERIAL` (Phi hành) | Gắn `FlightAbility` độc lập, tuần tra ở `preferred_altitude`, ép hạ cánh khi trúng `STUN` hoặc `FREEZE`. |
| `AQUATIC` / `AMPHIBIAN` | `AMPHIBIOUS` (Lưỡng cư) | Di chuyển bình thường cả trên cạn lẫn dưới vùng mặt nước `stylized_water`. |
| `WRAITH` / `ELEMENTAL` | `ETHEREAL` (Phi vật thể) | Lơ lửng cố định `0.8m` (`hover_offset`), miễn nhiễm bẫy mặt đất. |

---

## 3. Mã Nguồn Chuẩn Production (`status_effect.gd`)

```gdscript
# res://source/gameplay/combat/status_effect.gd
class_name StatusEffect
extends Node

signal status_applied(status_id: StringName, duration_sec: float)
signal status_removed(status_id: StringName)
signal dot_damage_tick(amount: int, status_id: StringName)

@export var target_mesh: MeshInstance3D
@export var target_anim_tree: AnimationTree
@export var head_socket: Node3D
@export var chest_socket: Node3D

var _active_timers: Dictionary[StringName, float] = {}
var _dot_accum: float = 0.0

func apply_status(status_id: StringName) -> void:
	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog == null:
		return
	var data: Dictionary = catalog.get_record(&"status_effects", status_id)
	if data.is_empty():
		return

	var duration: float = maxf(0.2, float(data.get("duration_sec", 3.0)))
	_active_timers[status_id] = maxf(_active_timers.get(status_id, 0.0), duration)
	_apply_visual_layer(status_id, data, true)
	status_applied.emit(status_id, duration)

func has_status(status_id: StringName) -> bool:
	return _active_timers.has(status_id)

func is_movement_locked() -> bool:
	return _active_timers.has(&"status_stun") or _active_timers.has(&"status_freeze")

func clear_all() -> void:
	for sid: StringName in _active_timers.keys():
		_apply_visual_layer(sid, {}, false)
		status_removed.emit(sid)
	_active_timers.clear()
	_dot_accum = 0.0

func _physics_process(delta: float) -> void:
	if _active_timers.is_empty():
		return

	var expired: Array[StringName] = []
	for sid: StringName in _active_timers.keys():
		var left: float = _active_timers[sid] - delta
		if left <= 0.0:
			expired.append(sid)
		else:
			_active_timers[sid] = left

	for sid: StringName in expired:
		_active_timers.erase(sid)
		_apply_visual_layer(sid, {}, false)
		status_removed.emit(sid)

	_dot_accum += delta
	if _dot_accum >= 1.0:
		_dot_accum = 0.0
		_process_dot_ticks()

func _process_dot_ticks() -> void:
	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog == null:
		return
	for sid: StringName in _active_timers.keys():
		var data: Dictionary = catalog.get_record(&"status_effects", sid)
		var tick_dmg: int = int(data.get("dot_damage_per_sec", 0))
		if tick_dmg > 0:
			dot_damage_tick.emit(tick_dmg, sid)

func _apply_visual_layer(status_id: StringName, data: Dictionary, active: bool) -> void:
	if status_id == &"status_freeze":
		if target_mesh != null:
			target_mesh.set_instance_shader_parameter(&"freeze_amount", 1.0 if active else 0.0)
		if target_anim_tree != null:
			target_anim_tree.active = not active
	elif active:
		var vfx_id: StringName = StringName(str(data.get("vfx_id", "")))
		var vfx_pool: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
		if vfx_pool != null and not vfx_id.is_empty():
			var anchor: Node3D = head_socket if status_id == &"status_stun" else chest_socket
			var pos: Vector3 = anchor.global_position if anchor != null else (get_parent() as Node3D).global_position
			vfx_pool.spawn_vfx(vfx_id, pos)
```
