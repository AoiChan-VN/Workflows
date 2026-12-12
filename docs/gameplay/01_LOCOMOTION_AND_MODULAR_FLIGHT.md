# GDD-01: GROUND LOCOMOTION, MOBILITY SKILLS, MODULAR GYRO FLIGHT & REGION STREAMING
**DOCUMENT ID:** `GDD-01` | **MODULE PATHS:** `res://source/gameplay/movement/`, `source/gameplay/world/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `TDD-03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Hệ thống bay (`FlightAbility`) **KHÔNG ĐƯỢC GẮN CHẾT** vào nhân vật chính hay bất kỳ thực thể cố định nào; nó là thành phần độc lập gắn rời cho Phi kiếm, Phi thuyền, Pháp khí, Linh sủng hoặc sinh vật hệ Phi hành (`AERIAL`). Di chuyển mặt đất (`GroundLocomotion`) **KHÔNG** có khung hình bất tử miễn phí; né đòn dựa trên kỹ năng chủ động (`Mobility Skills`) hoặc phản xạ điều khiển thực chiến. Chuyển vùng qua `WorldState` bắt buộc dùng `ResourceLoader.load_threaded_request()`.

---

## 1. HỆ THỐNG DI CHUYỂN MẶT ĐẤT & KỸ NĂNG LƯỚT/LĂN (`GroundLocomotion`)

1. **Di Chuyển Thông Thường (`res://source/gameplay/movement/ground_locomotion.gd`):**
   * Xử lý chạy bộ (`Walk / Run`), chạy nhanh (`Sprint`), nhảy (`Jump`), trọng lực và xoay hướng mượt bằng nội suy góc (`lerp_angle()`).
   * **Không có khung hình bất tử (No Free I-Frames):** Người chơi né đòn bằng quan sát cảnh báo (`AI_TELEGRAPH`), hủy pha thu chiêu (`Recovery Cancel`) và di chuyển ra ngoài tầm Hitbox.
2. **Kỹ Năng Di Chuyển Chủ Động (`Mobility Skills` trong `res://data/schemas/skills.json`):**
   * Các động tác **Lướt nhanh (`Dash`)**, **Lăn lộn (`Roll`)**, **Nhảy lùi (`Backstep`)**, hoặc **Dịch chuyển (`Blink`)** là kỹ năng cấu hình qua JSON (`stamina_cost`, `cooldown_sec`, `invulnerability_sec`).
   * Chỉ cấp khung hình bất tử nếu dữ liệu kỹ năng có khai báo `invulnerability_sec > 0.0`.

---

## 2. HỆ THỐNG BAY ĐỘC LẬP (`FlightAbility` — Sensor Fusion Chống Trôi Gyro)

### 2.1. Kiến Trúc Thành Phần Cắm-Và-Chạy (`res://source/gameplay/movement/flight_ability.gd`)
Gắn được cho bất kỳ thực thể nào hỗ trợ bay trong `res://data/schemas/mounts.json` hoặc `species.json`:
* **Phi kiếm (`SWORD_MOUNT`):** Tháo kiếm từ `BackSocket`, phóng to theo `mount_scale`, gắn vào `FootMountSocket`.
* **Pháp khí (`ARTIFACT_MOUNT`):** Triệu hồi đài sen, hồ lô, quạt thần từ `CompanionPool` đặt dưới chân.
* **Thú cưng / Linh sủng (`BEAST_MOUNT`):** Phóng to mô hình có `can_fly: true` và gắn nhân vật vào `SaddleMountSocket`.
* **Phi thuyền (`AIRSHIP_MOUNT`):** Triệu hồi thuyền bay và mở rộng góc nhìn `ActionCamera` (`fov = 75.0`).
* **Sinh vật tự nhiên hệ Phi hành (`AERIAL` Species):** Dùng chung `FlightAbility` để điều khiển quỹ đạo bay của Chim ưng, Rồng, Yêu linh.

### 2.2. Điều Khiển Bay 3D Bằng Cảm Biến Con Quay (Complementary Filter Chống Trôi)
* Khi bấm **`TAKE_OFF`**, gọi `calibrate_neutral_pose()` ghi nhận tư thế cầm điện thoại hiện tại (`Input.get_gravity()`) làm góc chuẩn `_neutral_pitch_ref` (đứng, ngồi hay nằm đều bay thoải mái).
* **Chống trôi góc (Zero Gyro Drift):** Kết hợp `Input.get_gyroscope()` (phản hồi tức thì) với 4% trọng lực chuẩn hóa `Input.get_gravity()` mỗi bước mô phỏng để trục Pitch không bị trôi sau vài chục giây bay.
* **Fallback:** Nếu tắt `flight_gyro_enabled` trong `ConfigSubsystem` hoặc máy không có cảm biến, tự động chuyển sang điều khiển theo góc xoay `ActionCamera`.
* **Hạ Cánh An Toàn & Altitude Culling:** Cạn năng lượng bay chuyển sang `Safe Glide`. Bay cao `> 25.0m` báo `SpatialCullingSubsystem` (`TDD-03`) ẩn cỏ/đá nhỏ dưới đất.

---

## 3. MÃ NGUỒN PRODUCTION: `FlightAbility` & `WorldState`

### 3.1. `res://source/gameplay/movement/flight_ability.gd`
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
		current_energy = minf(max_flight_energy, current_energy + energy_regen_per_sec * delta)
		flight_energy_updated.emit(current_energy, max_flight_energy)
		return Vector3.ZERO

	var drain: float = boost_drain_per_sec if is_boosting else energy_drain_per_sec
	current_energy = maxf(0.0, current_energy - drain * delta)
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
	var wish_dir: Vector3 = (forward_dir * maxf(0.25, -move_input.y) + right_dir * move_input.x).normalized()
	var final_speed: float = base_flight_speed * (boost_speed_multiplier if is_boosting else 1.0)
	return wish_dir * final_speed
```

### 3.2. `res://source/gameplay/world/world_state.gd` (Region Streaming Bất Đồng Bộ Zero-Leak)
```gdscript
# res://source/gameplay/world/world_state.gd
class_name WorldState
extends SubsystemContract

var _active_region_id: StringName = &""
var _active_region_node: Node3D = null

func load_region_async(region_id: StringName, scene_path: String) -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.region_transition_started.emit(region_id)

	_unload_current_region()
	await get_tree().process_frame
	await get_tree().process_frame

	var err: Error = ResourceLoader.load_threaded_request(scene_path, "PackedScene")
	if err != OK:
		return

	while ResourceLoader.load_threaded_get_status(scene_path) == ResourceLoader.THREAD_LOAD_IN_PROGRESS:
		await get_tree().process_frame

	if ResourceLoader.load_threaded_get_status(scene_path) != ResourceLoader.THREAD_LOAD_LOADED:
		return

	var packed: PackedScene = ResourceLoader.load_threaded_get(scene_path) as PackedScene
	if packed != null:
		_active_region_node = packed.instantiate() as Node3D
		_active_region_id = region_id
		add_child(_active_region_node)

	if sig != null:
		sig.region_transition_finished.emit(region_id)

func _unload_current_region() -> void:
	var vfx_pool: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
	if vfx_pool != null:
		vfx_pool.release_all_vfx()
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		culling.clear_region_buckets()
	if is_instance_valid(_active_region_node):
		_active_region_node.queue_free()
		_active_region_node = null
	_active_region_id = &""
```
