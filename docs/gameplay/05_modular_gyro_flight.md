# Gameplay 05: Modular Gyroscope Flight (`FlightAbility`)

**Document ID:** `GDD-05`  
**Module Path:** `res://source/gameplay/movement/flight_ability.gd`  
**Dependencies:** `STD-01`, `ENG-03`, `ENG-09`

---

## 1. Kiến Trúc Thành Phần Bay Độc Lập (Plug-and-Play)

`FlightAbility` là node năng lực gắn rời — **không gắn chết vào Player**, dùng chung cho:
* **Phi Kiếm (`SWORD_MOUNT`):** Tháo kiếm từ `BackSocket`, phóng to theo `mount_scale`, gắn vào `FootMountSocket`.
* **Pháp Khí (`ARTIFACT_MOUNT`):** Đài sen, hồ lô, quạt thần từ `CompanionPool`.
* **Linh Sủng Bay (`BEAST_MOUNT`):** Thú cưỡi có `"can_fly": true` trong `companions.json`.
* **Phi Thuyền (`AIRSHIP_MOUNT`):** Mở rộng FOV `ActionCamera` lên `75.0`.
* **Sinh Vật Tự Nhiên Hệ Phi Hành (`AERIAL`):** Chim ưng, Rồng, Yêu linh bay lượn tuần tra.

### Sensor Fusion Chống Trôi Gyro (Complementary Filter)
1. Khi bấm `TAKE_OFF`, gọi `calibrate_neutral_pose()` lấy góc trọng lực `Input.get_gravity()` làm gốc `_neutral_pitch_ref` (đứng, ngồi hay nằm đều bay thoải mái).
2. Mỗi tick `60Hz`: lấy 96% tích phân `Input.get_gyroscope()` + 4% `Input.get_gravity()` chuẩn hóa để triệt tiêu hoàn toàn hiện tượng trôi góc.
3. Nếu tắt `flight_gyro_enabled` -> tự động dùng góc xoay `ActionCamera`.
4. Cạn năng lượng bay -> chuyển sang `Safe Glide` hạ cánh an toàn. Bay cao `> 25.0m` -> kích hoạt Altitude Culling trong `SpatialCullingSubsystem`.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/movement/flight_ability.gd
class_name FlightAbility
extends Node

signal flight_state_changed(is_flying: bool)
signal flight_energy_updated(current: float, max_val: float)

@export var base_flight_speed: float = 18.0
@export var boost_speed_multiplier: float = 1.85
@export var turn_responsiveness: float = 4.5
@export var max_flight_energy: float = 100.0
@export var energy_drain_per_sec: float = 3.0
@export var boost_drain_per_sec: float = 14.0
@export var energy_regen_per_sec: float = 18.0

var is_flying: bool = false
var is_boosting: bool = false
var current_energy: float = 100.0
var _neutral_pitch_ref: float = 0.0
var _current_pitch_rad: float = 0.0
var _current_yaw_rad: float = 0.0

func calibrate_neutral_pose() -> void:
	var grav: Vector3 = Input.get_gravity()
	if grav.length_squared() > 0.01:
		var norm_g: Vector3 = grav.normalized()
		_neutral_pitch_ref = clampf(asin(clampf(-norm_g.z, -1.0, 1.0)), -1.1, 1.1)

func toggle_flight(initial_yaw: float) -> bool:
	if not is_flying and current_energy < 15.0:
		return false
	is_flying = not is_flying
	is_boosting = false
	if is_flying:
		_current_yaw_rad = initial_yaw
		_current_pitch_rad = 0.15
		calibrate_neutral_pose()
	flight_state_changed.emit(is_flying)
	return is_flying

func compute_flight_velocity(delta: float, move_input: Vector2, camera_yaw: float) -> Vector3:
	if not is_flying:
		var prev_energy: float = current_energy
		current_energy = minf(max_flight_energy, current_energy + energy_regen_per_sec * delta)
		if not is_equal_approx(prev_energy, current_energy):
			flight_energy_updated.emit(current_energy, max_flight_energy)
		return Vector3.ZERO

	var drain: float = boost_drain_per_sec if is_boosting else energy_drain_per_sec
	var prev_active_energy: float = current_energy
	current_energy = maxf(0.0, current_energy - drain * delta)
	if not is_equal_approx(prev_active_energy, current_energy):
		flight_energy_updated.emit(current_energy, max_flight_energy)

	if current_energy <= 0.0:
		is_boosting = false
		var glide_forward: Vector3 = Vector3(-sin(_current_yaw_rad), -0.35, -cos(_current_yaw_rad)).normalized()
		return glide_forward * (base_flight_speed * 0.65)

	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var use_gyro: bool = cfg.flight_gyro_enabled if cfg != null else true
	var gyro_sens: float = cfg.flight_gyro_sensitivity if cfg != null else 1.0

	if use_gyro:
		var raw_gyro: Vector3 = Input.get_gyroscope()
		var gyro_pitch: float = clampf(_current_pitch_rad + raw_gyro.x * gyro_sens * delta, -1.15, 1.15)
		var grav: Vector3 = Input.get_gravity()
		if grav.length_squared() > 0.01:
			var norm_g: Vector3 = grav.normalized()
			var grav_pitch: float = clampf(asin(clampf(-norm_g.z, -1.0, 1.0)) - _neutral_pitch_ref, -1.15, 1.15)
			_current_pitch_rad = lerpf(gyro_pitch, grav_pitch, 0.04)
		else:
			_current_pitch_rad = gyro_pitch
		_current_yaw_rad += raw_gyro.y * gyro_sens * delta
	else:
		_current_yaw_rad = lerp_angle(_current_yaw_rad, camera_yaw, turn_responsiveness * delta)

	var forward_dir: Vector3 = Vector3(
		-sin(_current_yaw_rad) * cos(_current_pitch_rad),
		sin(_current_pitch_rad),
		-cos(_current_yaw_rad) * cos(_current_pitch_rad)
	).normalized()

	var right_dir: Vector3 = Vector3(cos(_current_yaw_rad), 0.0, -sin(_current_yaw_rad))
	var wish_raw: Vector3 = forward_dir * maxf(0.25, -move_input.y) + right_dir * move_input.x
	var wish_dir: Vector3 = wish_raw.normalized() if wish_raw.length_squared() > 0.001 else forward_dir
	var final_speed: float = base_flight_speed * (boost_speed_multiplier if is_boosting else 1.0)
	return wish_dir * final_speed
```
