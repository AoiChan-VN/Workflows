# Gameplay 11: ActionCamera, Mobile HUD, TouchPad & Floating UI Pool

**Document ID:** `GDD-11`  
**Module Paths:** `res://source/gameplay/actors/action_camera.gd`, `res://source/gameplay/ui/combat_hud.gd`, `touch_pad.gd`, `floating_ui_pool.gd`, `emote_wheel.gd`  
**Dependencies:** `STD-03`, `ENG-02`, `ENG-04`, `ENG-06`

---

## 1. `ActionCamera` (`res://source/gameplay/actors/action_camera.gd`)

* Dùng `SpringArm3D` lọc theo Layer `8` (`CameraOccluder = 1 << 7`) để tránh xuyên tường.
* Tự động mở rộng FOV (`62.0 -> 75.0`) khi `FlightAbility.is_flying == true` và hỗ trợ `combat_camera_assist_speed`.

```gdscript
# res://source/gameplay/actors/action_camera.gd
class_name ActionCamera
extends Node3D

@export var target_node: Node3D
@export var spring_arm: SpringArm3D
@export var camera: Camera3D
@export var base_fov: float = 62.0
@export var flight_fov: float = 75.0

var _yaw: float = 0.0
var _pitch: float = -0.35

func _ready() -> void:
	if spring_arm != null:
		spring_arm.collision_mask = 1 << 7 # Layer 8: CameraOccluder

func apply_look_delta(delta_px: Vector2) -> void:
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var sens: float = (cfg.camera_sensitivity if cfg != null else 1.0) * 0.004
	_yaw -= delta_px.x * sens
	_pitch = clampf(_pitch - delta_px.y * sens, -1.1, 0.65)

func set_flight_fov(is_flying: bool) -> void:
	if camera == null:
		return
	var tw: Tween = create_tween()
	tw.tween_property(camera, "fov", flight_fov if is_flying else base_fov, 0.35)

func get_camera_yaw() -> float:
	return _yaw

func _physics_process(delta: float) -> void:
	if target_node == null:
		return
	global_position = global_position.lerp(target_node.global_position + Vector3(0.0, 1.5, 0.0), 14.0 * delta)
	rotation.y = _yaw
	if spring_arm != null:
		spring_arm.rotation.x = _pitch
```

---

## 2. `TouchPad` & Directional Auto Lock-on (`res://source/gameplay/ui/touch_pad.gd`)

```gdscript
# res://source/gameplay/ui/touch_pad.gd
class_name TouchPad
extends Control

signal action_pressed(action_id: StringName)
signal look_dragged(delta: Vector2)

const MAX_JOYSTICK_RADIUS: float = 72.0

var move_vector: Vector2 = Vector2.ZERO
var is_sprint_locked: bool = false
var _joy_touch_idx: int = -1
var _cam_touch_idx: int = -1
var _joy_origin: Vector2 = Vector2.ZERO
var _sprint_hold_sec: float = 0.0

func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		var t: InputEventScreenTouch = event as InputEventScreenTouch
		var half_w: float = get_viewport_rect().size.x * 0.5
		if t.pressed:
			if t.position.x < half_w and _joy_touch_idx == -1:
				_joy_touch_idx = t.index
				_joy_origin = t.position
			elif t.position.x >= half_w and _cam_touch_idx == -1:
				_cam_touch_idx = t.index
		else:
			if t.index == _joy_touch_idx:
				_joy_touch_idx = -1
				move_vector = Vector2.ZERO
				is_sprint_locked = false
				_sprint_hold_sec = 0.0
			elif t.index == _cam_touch_idx:
				_cam_touch_idx = -1
	elif event is InputEventScreenDrag:
		var d: InputEventScreenDrag = event as InputEventScreenDrag
		if d.index == _joy_touch_idx:
			var offset: Vector2 = (d.position - _joy_origin).limit_length(MAX_JOYSTICK_RADIUS)
			move_vector = offset / MAX_JOYSTICK_RADIUS
		elif d.index == _cam_touch_idx:
			look_dragged.emit(d.relative)

func _process(delta: float) -> void:
	if _joy_touch_idx != -1 and move_vector.y < -0.92:
		_sprint_hold_sec += delta
		if _sprint_hold_sec >= 1.0:
			is_sprint_locked = true
	else:
		_sprint_hold_sec = 0.0

static func score_lock_on_candidate(joy_dir_3d: Vector3, to_enemy: Vector3, max_range: float) -> float:
	var dist: float = to_enemy.length()
	if dist <= 0.001 or dist > max_range:
		return -1.0
	var dir_norm: Vector3 = to_enemy / dist
	return (joy_dir_3d.dot(dir_norm) * 0.7) + ((1.0 - (dist / max_range)) * 0.3)
```

---

## 3. `FloatingUiPool` (`res://source/gameplay/ui/floating_ui_pool.gd`), `CombatHud` & `EmoteWheel`

```gdscript
# res://source/gameplay/ui/floating_ui_pool.gd
class_name FloatingUiPool
extends SubsystemContract

const MAX_DAMAGE_LABELS: int = 35
const MAX_HP_BARS: int = 20
const MAX_SPEECH_BUBBLES: int = 8

var _dmg_labels: Array[Label] = []
var _dmg_tweens: Array[Tween] = []
var _dmg_cursor: int = 0
var _speech_labels: Array[Label] = []
var _speech_tweens: Array[Tween] = []
var _speech_cursor: int = 0

func on_subsystem_init() -> void:
	for _i: int in range(MAX_DAMAGE_LABELS):
		var lbl: Label = Label.new()
		lbl.visible = false
		add_child(lbl)
		_dmg_labels.append(lbl)
		_dmg_tweens.append(null)
	for _j: int in range(MAX_SPEECH_BUBBLES):
		var sb: Label = Label.new()
		sb.visible = false
		add_child(sb)
		_speech_labels.append(sb)
		_speech_tweens.append(null)

func on_subsystem_ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.damage_number_requested.connect(_spawn_damage_number)
		sig.speech_bubble_requested.connect(_spawn_speech_bubble)

func _spawn_damage_number(world_pos: Vector3, amount: int, is_crit: bool, _tag_key: StringName) -> void:
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam == null or cam.is_position_behind(world_pos):
		return
	var slot: int = _dmg_cursor
	_dmg_cursor = (_dmg_cursor + 1) % MAX_DAMAGE_LABELS
	var prev_tw: Tween = _dmg_tweens[slot]
	if prev_tw != null and prev_tw.is_valid():
		prev_tw.kill()

	var lbl: Label = _dmg_labels[slot]
	lbl.text = str(amount) + ("!" if is_crit else "")
	lbl.modulate = Color(1.0, 0.82, 0.2, 1.0) if is_crit else Color.WHITE
	lbl.position = cam.unproject_position(world_pos)
	lbl.visible = true

	var tw: Tween = create_tween()
	tw.tween_property(lbl, "position:y", lbl.position.y - 42.0, 0.55)
	tw.parallel().tween_property(lbl, "modulate:a", 0.0, 0.55)
	tw.tween_callback(func() -> void: lbl.visible = false)
	_dmg_tweens[slot] = tw

func _spawn_speech_bubble(target_node: Node3D, text_key: StringName, duration_sec: float) -> void:
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam == null or target_node == null or cam.is_position_behind(target_node.global_position):
		return
	var slot: int = _speech_cursor
	_speech_cursor = (_speech_cursor + 1) % MAX_SPEECH_BUBBLES
	var prev_tw: Tween = _speech_tweens[slot]
	if prev_tw != null and prev_tw.is_valid():
		prev_tw.kill()

	var lbl: Label = _speech_labels[slot]
	lbl.text = tr(text_key)
	lbl.position = cam.unproject_position(target_node.global_position + Vector3(0.0, 2.3, 0.0))
	lbl.visible = true
	var tw: Tween = create_tween()
	tw.tween_interval(maxf(0.5, duration_sec))
	tw.tween_callback(func() -> void: lbl.visible = false)
	_speech_tweens[slot] = tw
```

```gdscript
# res://source/gameplay/ui/combat_hud.gd
class_name CombatHud
extends CanvasLayer

@export var safe_margin: MarginContainer
@export var hp_bar: ProgressBar
@export var stamina_bar: ProgressBar
@export var boss_bar_root: Control
@export var emote_wheel: EmoteWheel

func _ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.ui_safe_area_updated.connect(_on_safe_area_updated)
		_on_safe_area_updated(DisplayServer.get_display_safe_area())

func _on_safe_area_updated(rect: Rect2i) -> void:
	if safe_margin == null:
		return
	var screen_size: Vector2 = Vector2(DisplayServer.window_get_size())
	var vp_size: Vector2 = get_viewport().get_visible_rect().size
	var scale_x: float = vp_size.x / maxf(1.0, screen_size.x)
	var scale_y: float = vp_size.y / maxf(1.0, screen_size.y)

	var left_px: int = int(roundf(float(rect.position.x) * scale_x))
	var top_px: int = int(roundf(float(rect.position.y) * scale_y))
	var right_px: int = int(roundf((screen_size.x - float(rect.end.x)) * scale_x))
	var bottom_px: int = int(roundf((screen_size.y - float(rect.end.y)) * scale_y))

	safe_margin.add_theme_constant_override("margin_left", maxi(16, left_px))
	safe_margin.add_theme_constant_override("margin_top", maxi(12, top_px))
	safe_margin.add_theme_constant_override("margin_right", maxi(16, right_px))
	safe_margin.add_theme_constant_override("margin_bottom", maxi(12, bottom_px))
```

```gdscript
# res://source/gameplay/ui/emote_wheel.gd
class_name EmoteWheel
extends Control

signal emote_selected(emote_id: StringName)

const EMOTE_IDS: Array[StringName] = [&"wave", &"cheer", &"bow", &"laugh", &"alert", &"sit"]

func open_wheel() -> void:
	visible = true

func close_wheel() -> void:
	visible = false

func select_by_index(idx: int) -> void:
	if idx >= 0 and idx < EMOTE_IDS.size():
		emote_selected.emit(EMOTE_IDS[idx])
	close_wheel()
```
