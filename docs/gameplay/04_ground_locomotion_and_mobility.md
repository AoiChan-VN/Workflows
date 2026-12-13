# Gameplay 04: Ground Locomotion & Data-Driven Mobility Skills (`GroundLocomotion`)

**Document ID:** `GDD-04`  
**Module Path:** `res://source/gameplay/movement/ground_locomotion.gd`  
**Dependencies:** `STD-01`, `STD-03`, `GDD-01`

---

## 1. Quy Tắc Vận Động Mặt Đất

1. **Tách Bạch Di Chuyển Thường & Kỹ Năng Né Đòn:**
   * `GroundLocomotion` xử lý chạy bộ (`Walk`/`Run`), chạy nước rút (`Sprint`), nhảy (`Jump`), trọng lực và xoay hướng mượt qua `lerp_angle()`.
   * **Không có khung hình bất tử miễn phí (No Free I-Frames):** Né đòn thực chiến dựa vào quan sát cảnh báo đỏ (`AI_TELEGRAPH`), hủy pha thu chiêu (`Recovery Cancel`) hoặc kích hoạt kỹ năng chủ động.
2. **Kỹ Năng Di Chuyển (`Mobility Skills` trong `skills.json`):**
   * `Dash`, `Roll`, `Backstep`, `Blink` đọc thông số `stamina_cost`, `cooldown_sec`, `dash_speed`, `duration_sec`, `invulnerability_sec` trực tiếp từ `CatalogSubsystem`.
   * Chỉ cấp I-Frames khi `invulnerability_sec > 0.0` trong dữ liệu JSON.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/movement/ground_locomotion.gd
class_name GroundLocomotion
extends Node

@export var walk_speed: float = 4.2
@export var run_speed: float = 6.8
@export var sprint_speed: float = 9.4
@export var jump_velocity: float = 7.6
@export var gravity_accel: float = 22.0
@export var turn_speed: float = 12.0

var _mobility_timer: float = 0.0
var _mobility_velocity: Vector3 = Vector3.ZERO

func start_mobility_impulse(dir: Vector3, speed: float, duration_sec: float) -> void:
	if dir.length_squared() <= 0.001:
		return
	_mobility_velocity = dir.normalized() * speed
	_mobility_timer = maxf(0.05, duration_sec)

func step_movement(body: CharacterBody3D, delta: float, move_input: Vector2, cam_yaw: float, is_sprinting: bool, want_jump: bool) -> void:
	if not body.is_on_floor():
		body.velocity.y -= gravity_accel * delta
	elif want_jump:
		body.velocity.y = jump_velocity

	if _mobility_timer > 0.0:
		_mobility_timer -= delta
		body.velocity.x = _mobility_velocity.x
		body.velocity.z = _mobility_velocity.z
		body.move_and_slide()
		return

	var input_len: float = move_input.length()
	if input_len > 0.05:
		var wish_dir: Vector3 = (Vector3(move_input.x, 0.0, move_input.y).rotated(Vector3.UP, cam_yaw)).normalized()
		var target_speed: float = sprint_speed if is_sprinting else (run_speed if input_len > 0.65 else walk_speed)
		body.velocity.x = lerpf(body.velocity.x, wish_dir.x * target_speed, 14.0 * delta)
		body.velocity.z = lerpf(body.velocity.z, wish_dir.z * target_speed, 14.0 * delta)
		var target_yaw: float = atan2(-wish_dir.x, -wish_dir.z)
		body.rotation.y = lerp_angle(body.rotation.y, target_yaw, turn_speed * delta)
	else:
		body.velocity.x = lerpf(body.velocity.x, 0.0, 16.0 * delta)
		body.velocity.z = lerpf(body.velocity.z, 0.0, 16.0 * delta)

	body.move_and_slide()
```
