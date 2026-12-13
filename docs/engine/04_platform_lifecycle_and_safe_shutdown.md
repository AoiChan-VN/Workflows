# Engine 04: Mobile Lifecycle (`PlatformSubsystem`) & Safe Shutdown

**Document ID:** `ENG-04`  
**Module Path:** `res://source/engine/kernel/platform_subsystem.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-02`, `ENG-07`

---

## 1. Quản Lý Vòng Đời Android & iOS (Zero-Drop Resume)

1. **Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):**
   * Dừng `get_tree().paused = true` và mute Audio Bus `Master` (`AudioServer.set_bus_mute(0, true)`).
   * Phát `sync_state_before_save` và gọi `SaveSubsystem.checkpoint_flush_async()` qua `WorkerThreadPool`.
   * **Không giải phóng RAM/Pools**, giữ nguyên trạng thái trong bộ nhớ để khi quay lại (`RESUMED`) tiếp tục ở `0ms` độ trễ.
2. **Nút Back Hệ Thống Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):**
   * Chặn thoát đột ngột, phát tín hiệu `exit_confirmation_requested` mở hộp thoại xác nhận.
3. **Thoát Trò Chơi An Toàn (`request_graceful_shutdown`):**
   * Vô hiệu hóa tự đóng (`set_auto_accept_quit(false)`), hiển thị `ShutdownView` và thực thi 4 bước tuần tự: Tạm dừng (25%) -> Đồng bộ state (50%) -> Nén ZSTD + Mã hóa AES-256 + Đóng File Handle (85%) -> Tắt toàn bộ Subsystems theo thứ tự ngược (`LIFO`) (100%) -> `get_tree().quit()`.

---

## 2. Mã Nguồn Chuẩn Production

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

func on_subsystem_ready() -> void:
	_emit_safe_area()

func _notification(what: int) -> void:
	match what:
		NOTIFICATION_APPLICATION_PAUSED, NOTIFICATION_APPLICATION_FOCUS_OUT:
			_handle_background_suspend()
		NOTIFICATION_APPLICATION_RESUMED, NOTIFICATION_APPLICATION_FOCUS_IN:
			_handle_foreground_resume()
		NOTIFICATION_WM_SIZE_CHANGED:
			_emit_safe_area()
		NOTIFICATION_WM_GO_BACK_REQUEST:
			if not _is_shutting_down:
				var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
				if sig != null:
					sig.exit_confirmation_requested.emit()
		NOTIFICATION_WM_CLOSE_REQUEST:
			request_graceful_shutdown()

func _emit_safe_area() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.ui_safe_area_updated.emit(DisplayServer.get_display_safe_area())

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
		save_sys.checkpoint_flush_async()

func _handle_foreground_resume() -> void:
	if not _is_suspended or _is_shutting_down:
		return
	_is_suspended = false
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var should_mute: bool = (cfg != null and cfg.master_volume <= 0.001)
	AudioServer.set_bus_mute(0, should_mute)
	get_tree().paused = false
	_emit_safe_area()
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

	shutdown_progress.emit(85.0, "Đang mã hóa và ghi an toàn xuống bộ nhớ...")
	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.finalize_and_close()
	await get_tree().process_frame

	shutdown_progress.emit(100.0, "Hoàn tất! Đang thoát ứng dụng...")
	GameEngine.shutdown_all_subsystems()
	await get_tree().create_timer(0.15, true, false, true).timeout
	get_tree().quit()
```
