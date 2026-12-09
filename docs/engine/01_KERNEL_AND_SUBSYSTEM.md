# TDD-01: CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `TDD-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)
**MODULE PATH:** `res://source/engine/kernel/` | **DEPENDENCIES:** `STD-00`

> **CHỈ THỊ BẮT BUỘC CHO AI:** Toàn bộ thư mục `res://source/engine/` là **Core Framework tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **TUYỆT ĐỐI KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic, tên biến hay dữ liệu đặc thù nào của trò chơi hiện tại. Mọi giao tiếp giữa `Engine` và `Gameplay` phải đi qua các hợp đồng trong `res://source/engine/contracts/`.

---

## 1. QUY TẮC 1 AUTOLOAD DUY NHẤT & CHỐNG XUNG ĐỘT ĐỊNH DANH

1. **Duy Nhất 1 Autoload (`GameEngine`):**
   * Trong `project.godot`, chỉ khai báo duy nhất `GameEngine="*res://source/engine/kernel/game_engine.gd"`.
   * **Luật Biên Dịch Godot 4.7.2:** Tệp `game_engine.gd` **CẤM TUYỆT ĐỐI** khai báo `class_name GameEngine` (chỉ dùng `extends Node`), tránh lỗi xung đột định danh toàn cục (*Class hides a global script class*).
2. **Kiến Trúc `SubsystemContract` (`res://source/engine/contracts/subsystem_contract.gd`):**
   * Mọi dịch vụ lõi đều kế thừa từ `SubsystemContract` với vòng đời 3 pha:
     * `on_subsystem_init() -> void`: Khởi tạo dữ liệu nội bộ, mở kết nối lưu trữ, cấp phát vùng nhớ.
     * `on_subsystem_ready() -> void`: Đăng ký lắng nghe tín hiệu từ `SignalSubsystem` sau khi toàn bộ các Subsystem khác đã khởi tạo xong.
     * `on_subsystem_shutdown() -> void`: Xả dữ liệu lần cuối xuống đĩa và giải phóng RAM theo thứ tự ngược lại (`LIFO`).
   * Truy xuất định kiểu tĩnh: `var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem`.

---

## 2. TÁCH BIỆT TẦN SỐ MÔ PHỎNG & HIỂN THỊ (`60Hz PHYSICS / 60-90-120Hz RENDER`)

1. **Vòng Lặp Vật Lý & Chiến Đấu (`60Hz` cố định):** Khóa `common/physics_ticks_per_second=60` để đảm bảo va chạm Hitbox, cửa sổ Phản đòn (`Parry 0.15s`) và khung hình bất tử chính xác 100%, đồng thời ngăn CPU quá nhiệt trên điện thoại.
2. **Tần Số Quét Hiển Thị (`30 / 60 / 90 / 120 FPS`):** Tách rời khỏi Physics Tick, tự động giới hạn theo tần số quét tối đa của màn hình (`DisplayServer.screen_get_refresh_rate()`) kết hợp `common/physics_interpolation=true` để nội suy hình ảnh siêu mượt mà không tốn thêm tải CPU.

---

## 3. CHUỖI KHỞI ĐỘNG 6 PHA TẠI `BootView` (`BOOT-TIME FULL PRE-ALLOCATION`)

1. **Pha 1 (`0% -> 15%`) — `ConfigSubsystem` & `SignalSubsystem`:** Nạp `user://config/preferences.cfg` và áp dụng thông số đồ họa/âm thanh.
2. **Pha 2 (`15% -> 35%`) — `LiveOpsSubsystem`:** Kiểm tra bản vá `.pck` từ Cloudflare/GitHub Pages theo cơ chế Fail-Safe (Offline hoặc tắt tính năng -> bỏ qua trong `< 5ms`).
3. **Pha 3 (`35% -> 50%`) — `SaveSubsystem`:** Mở `WalStorage` tại `user://saves/slot_0/`, nạp `profile.sst` & `world_delta.sst`, chạy lại nhật ký `active.wal`.
4. **Pha 4 (`50% -> 65%`) — `CatalogSubsystem` & `LocaleSubsystem`:** Nạp 100% JSON từ `res://data/schemas/` vào RAM `O(1)` và nạp tệp `.po` của ngôn ngữ hiện tại vào `TranslationServer`.
5. **Pha 5 (`65% -> 80%`) — `PsoPrewarmer`:** Biên dịch trước 100% Shaders trên các `QuadMesh` ẩn qua 2 khung hình.
6. **Pha 6 (`80% -> 100%`) — Cấp Phát Tĩnh 5 Bể Chuyên Biệt:** `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`. Khóa cấp phát động sau khi đạt `100%`.

---

## 4. VÒNG ĐỜI THIẾT BỊ MOBILE (`PlatformSubsystem`)

* **Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):** Đặt `_is_suspended = true`, tạm dừng cây xử lý (`get_tree().paused = true`), tắt tiếng tổng (`AudioServer.set_bus_mute(0, true)`), ghi Checkpoint Save xuống `.sst`. **NGHIÊM CẤM xóa RAM hay giải phóng Pool.** Khi quay lại app (`NOTIFICATION_APPLICATION_RESUMED`), tiếp tục ngay tại khung hình cũ (`0s` loading).
* **Nút Back Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):** Phát tín hiệu `exit_confirmation_requested` mở hộp thoại xác nhận thoát.
* **Thoát Hẳn Trò Chơi (`NOTIFICATION_WM_CLOSE_REQUEST`):** Bật `ShutdownView` khóa màn hình, thực thi tuần tự: Dừng mô phỏng (25%) -> Đồng bộ trạng thái (50%) -> Nén ZSTD, Atomic Rename & đóng File Handle (85%) -> Giải phóng toàn bộ `SubsystemContract` theo thứ tự LIFO (100%) -> Gọi `get_tree().quit()`.

---

## 5. MÃ NGUỒN PRODUCTION (`signal_subsystem.gd`, `config_subsystem.gd`, `platform_subsystem.gd`)

```gdscript
# res://source/engine/kernel/signal_subsystem.gd
class_name SignalSubsystem
extends SubsystemContract

@warning_ignore("unused_signal")
signal sync_state_before_save
@warning_ignore("unused_signal")
signal exit_confirmation_requested
@warning_ignore("unused_signal")
signal render_distance_changed(new_radius_chunks: int)
@warning_ignore("unused_signal")
signal vfx_quality_changed(quality_tier: int)
@warning_ignore("unused_signal")
signal damage_number_requested(world_pos: Vector3, amount: int, is_crit: bool, tag_key: StringName)
@warning_ignore("unused_signal")
signal hit_stop_triggered(duration_sec: float, time_scale: float)
@warning_ignore("unused_signal")
signal speech_bubble_requested(target_node: Node3D, text_key: StringName, duration_sec: float)
```

```gdscript
# res://source/engine/kernel/platform_subsystem.gd
class_name PlatformSubsystem
extends SubsystemContract

signal app_suspended
signal app_resumed
signal shutdown_started(status_message: String)
signal shutdown_progress(percent: float, status_message: String)

var _is_suspended: bool = false
var _is_shutting_down: bool = false

func on_subsystem_init() -> void:
	get_tree().set_auto_accept_quit(false)

func _notification(what: int) -> void:
	match what:
		NOTIFICATION_APPLICATION_PAUSED, NOTIFICATION_APPLICATION_FOCUS_OUT:
			_handle_background_suspend()
		NOTIFICATION_APPLICATION_RESUMED, NOTIFICATION_APPLICATION_FOCUS_IN:
			_handle_foreground_resume()
		NOTIFICATION_WM_GO_BACK_REQUEST:
			if not _is_shutting_down:
				var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
				if sig != null:
					sig.exit_confirmation_requested.emit()
		NOTIFICATION_WM_CLOSE_REQUEST:
			request_graceful_shutdown()

func _handle_background_suspend() -> void:
	if _is_suspended or _is_shutting_down:
		return
	_is_suspended = true
	get_tree().paused = true
	AudioServer.set_bus_mute(0, true)
	app_suspended.emit()

	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.sync_state_before_save.emit()

	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.checkpoint_flush()

func _handle_foreground_resume() -> void:
	if not _is_suspended or _is_shutting_down:
		return
	_is_suspended = false
	AudioServer.set_bus_mute(0, false)
	get_tree().paused = false
	app_resumed.emit()

func request_graceful_shutdown() -> void:
	if _is_shutting_down:
		return
	_is_shutting_down = true

	shutdown_started.emit("Đang lưu tiến trình và đóng trò chơi an toàn...")
	await get_tree().process_frame

	shutdown_progress.emit(25.0, "Đang tạm dừng mô phỏng thế giới...")
	get_tree().paused = true
	await get_tree().process_frame

	shutdown_progress.emit(50.0, "Đang đồng bộ dữ liệu nhân vật và thế giới...")
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.sync_state_before_save.emit()
	await get_tree().process_frame

	shutdown_progress.emit(85.0, "Đang nén ZSTD và ghi an toàn xuống bộ nhớ...")
	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.finalize_and_close()
	await get_tree().process_frame

	shutdown_progress.emit(100.0, "Hoàn tất! Đang thoát ứng dụng...")
	GameEngine.shutdown_all_subsystems()
	await get_tree().create_timer(0.2, true, false, true).timeout

	get_tree().quit()
```
