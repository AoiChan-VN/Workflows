# GDD-01: GROUND LOCOMOTION, MOBILITY SKILLS & MODULAR GYRO FLIGHT
**DOCUMENT ID:** `GDD-01` | **MODULE PATHS:** `res://source/gameplay/movement/`, `source/gameplay/actors/` | **DEPENDENCIES:** `TDD-01`, `TDD-02`, `TDD-03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Tài liệu này quy định kiến trúc vận động mặt đất và hệ thống bay 3D theo chuẩn **Component-Based Architecture (Tính tái sử dụng tối đa)**. Hệ thống Bay (`FlightCapabilityComponent`) **KHÔNG ĐƯỢC GẮN CHẾT** vào nhân vật chính hay bất kỳ thực thể cố định nào; nó là một thành phần độc lập có thể gắn cho Phi kiếm, Phi thuyền, Pháp khí, Thú cưng/Linh sủng hoặc các loài sinh vật hệ Phi hành (`AERIAL`). Đồng thời, di chuyển thông thường **KHÔNG** có khung hình bất tử — người chơi né đòn bằng trình độ điều khiển thực chiến hoặc bằng các Kỹ năng Di chuyển chủ động (Lướt/Lăn/Dịch chuyển).

---

## 1. HỆ THỐNG DI CHUYỂN MẶT ĐẤT & KỸ NĂNG LƯỚT/LĂN (`GROUND LOCOMOTION`)

### 1.1. Tách Biệt Di Chuyển Thuần Túy & Kỹ Năng Di Chuyển (`Mobility Skills`)
1. **Di Chuyển Thông Thường (`GroundLocomotionController`):**
   * Xử lý chạy bộ (`Walk / Run`), chạy nhanh (`Sprint`), nhảy (`Jump`) và xoay hướng mượt bằng nội suy góc (`lerp_angle`).
   * **Không có khung hình bất tử (No Free I-Frames):** Người chơi né đòn đánh của kẻ địch bằng cách quan sát dấu hiệu cảnh báo đòn đánh (`Telegraphing`), hủy pha thu chiêu (`Recovery Cancel`) và điều khiển nhân vật chạy ra khỏi vùng ảnh hưởng (`Hitbox`).
2. **Kỹ Năng Di Chuyển Chủ Động (`Mobility Skills` trong `skills.json`):**
   * Các động tác như **Lướt nhanh (`Dash`)**, **Lăn lộn (`Roll`)**, **Nhảy lùi (`Backstep`)**, hoặc **Dịch chuyển ngắn (`Blink`)** là các kỹ năng thực thụ cấu hình qua dữ liệu chứ không gán cứng một kiểu cho mọi nhân vật:
     * Tiêu hao Thể lực (`stamina_cost`, ví dụ `20.0`) và có thời gian hồi chiêu (`cooldown_sec`, ví dụ `1.2s`).
     * Chỉ cấp khung hình bất tử (`invulnerability_sec`) nếu kỹ năng đó được định nghĩa thuộc tính này trong `skills.json` (ví dụ: *Lăn lộn* có `0.20s` bất tử, trong khi *Lướt nhanh* chỉ tăng tốc độ vượt địa hình).
     * Khi sang tựa game mới hoặc đổi loại vũ khí, chỉ cần đổi `mobility_skill_id` của nhân vật là toàn bộ động tác và thông số lướt/lăn thay đổi theo.

---

## 2. HỆ THỐNG BAY ĐỘC LẬP (`MODULAR FLIGHT CAPABILITY SYSTEM`)

### 2.1. Kiến Trúc Thành Phần Cắm-Và-Chạy (`FlightCapabilityComponent`)
* **Nguyên tắc tái sử dụng:** `FlightCapabilityComponent` (`res://source/gameplay/movement/flight_capability_component.gd`) là một Node thành phần độc lập có thể gắn vào bất kỳ thực thể 3D nào có năng lực bay trong dữ liệu (`mounts.json` hoặc `species.json`):
  * **Phi kiếm (`SWORD_MOUNT`):** Tháo thanh kiếm từ `BackSocket` của nhân vật, phóng to theo tỷ lệ `mount_scale` (ví dụ `1.35x`), gắn vào `FootMountSocket` dưới chân và chuyển nhân vật sang tư thế đứng ngự kiếm.
  * **Pháp khí (`ARTIFACT_MOUNT`):** Triệu hồi đài sen, hồ lô, hoặc quạt thần từ `CompanionPool` đặt dưới chân nhân vật.
  * **Thú cưng / Linh sủng (`BEAST_MOUNT`):** Phóng to mô hình Thú cưng/Linh sủng có thuộc tính `can_fly: true` và gắn nhân vật vào điểm neo `SaddleMountSocket`.
  * **Phi thuyền (`AIRSHIP_MOUNT`):** Triệu hồi thuyền bay và chuyển Camera ra góc nhìn bao quát rộng hơn (`fov = 75.0`).
  * **Sinh vật tự nhiên hệ Phi hành (`AERIAL` Species):** Dùng chung chính Component này để điều khiển quỹ đạo bay của các loài quái vật biết bay (Chim ưng, Rồng, Yêu linh).

### 2.2. Điều Khiển Bay 3D Bằng Cảm Biến Con Quay (`Gyroscope Camera Flight`)
* **Cơ Chế Lái Chân Thực Mọi Góc Nhìn:**
  * Ngay tại khung hình người chơi bấm nút kích hoạt **Bay (`TAKE_OFF`)**, hệ thống ghi nhận vector trọng lực/tư thế cầm điện thoại hiện tại làm **Góc Chuẩn Cân Bằng (`_neutral_pitch`, `_neutral_roll`)** (tự động hiệu chỉnh để người chơi dù đang ngồi, đứng hay nằm đều bay thoải mái không mỏi cổ tay).
  * **Nghiêng máy lên / xuống (`Pitch`):** Điều khiển trực tiếp góc ngóc đầu bay lên trời hoặc lao vút xuống đất theo hướng Camera đang nhìn.
  * **Nghiêng máy trái / phải (`Roll / Yaw`):** Lượn vòng bo cua mượt mà trên không trung; Joystick trái giữ vai trò điều tiết tiến/lùi và di chuyển ngang.
  * **Chế độ dự phòng (Fallback):** Nếu thiết bị không có cảm biến Gyroscope hoặc người chơi tắt tùy chọn `Flight Gyroscope` trong `SettingsPanel`, hệ thống tự động chuyển sang điều khiển hướng bay theo góc xoay Camera khi vuốt màn hình.
* **Quản Lý Năng Lượng Bay & Hạ Cánh An Toàn:**
  * Bay bình thường tiêu hao nhẹ Linh Lực / Thể Lực bay (`flight_energy`); bấm nút **Tăng Tốc (`Boost`)** sẽ bứt tốc độ cao kèm hiệu ứng xé gió từ `VFXPool`.
  * Khi cạn năng lượng bay, thực thể không rơi tự do gây chết oan mà tự động chuyển sang trạng thái **Lướt Hạ Cánh An Toàn (`Safe Glide`)** từ từ đáp xuống mặt đất.
  * Khi đạt độ cao `> 25.0m` so với mặt đất, tự động thông báo cho `SpatialCullingSubsystem` (TDD-03) ẩn các cụm cỏ nhỏ dưới đất để giữ vững `60/90/120 FPS`.

---

## 3. MÃ NGUỒN PRODUCTION: `FlightCapabilityComponent`

```gdscript
# res://source/gameplay/movement/flight_capability_component.gd
class_name FlightCapabilityComponent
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
var _neutral_gravity: Vector3 = Vector3(0.0, -1.0, 0.0)
var _current_pitch_rad: float = 0.0
var _current_yaw_rad: float = 0.0

func calibrate_neutral_pose() -> void:
	var grav: Vector3 = Input.get_gravity()
	if grav.length_squared() > 0.01:
		_neutral_gravity = grav.normalized()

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

func compute_flight_velocity(delta: float, move_input: Vector2, camera_yaw: float, use_gyro: bool, gyro_sensitivity: float) -> Vector3:
	if not is_flying:
		current_energy = minf(max_flight_energy, current_energy + energy_regen_per_sec * delta)
		flight_energy_updated.emit(current_energy, max_flight_energy)
		return Vector3.ZERO

	var drain: float = boost_drain_per_sec if is_boosting else energy_drain_per_sec
	current_energy = maxf(0.0, current_energy - drain * delta)
	flight_energy_updated.emit(current_energy, max_flight_energy)

	# Hết năng lượng -> Chuyển sang Lướt hạ cánh an toàn (Safe Glide)
	if current_energy <= 0.0:
		is_boosting = false
		var glide_forward: Vector3 = Vector3(-sin(_current_yaw_rad), -0.35, -cos(_current_yaw_rad)).normalized()
		return glide_forward * (base_flight_speed * 0.65)

	if use_gyro:
		var raw_gyro: Vector3 = Input.get_gyroscope()
		_current_pitch_rad = clampf(_current_pitch_rad + raw_gyro.x * gyro_sensitivity * delta, -1.15, 1.15)
		_current_yaw_rad += raw_gyro.y * gyro_sensitivity * delta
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
