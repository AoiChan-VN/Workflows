# TDD-01: CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `TDD-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)
**MODULE PATH:** `res://source/engine/core/` | **REUSABILITY:** 100% Game-Agnostic Core Framework

> **CHỈ THỊ BẮT BUỘC CHO AI:** Toàn bộ thư mục `res://source/engine/` là **Hạ tầng Engine lõi tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **TUYỆT ĐỐI KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic, tên biến hay dữ liệu đặc thù nào của trò chơi hiện tại (không tên chiêu thức, không tên quái vật, không logic túi đồ hay hệ thống bay). Khi sao chép `res://source/engine/` sang một dự án game mới, toàn bộ hạ tầng này phải biên dịch và chạy ngay lập tức mà không cần sửa đổi.

---

## 1. TỆP CẤU HÌNH `project.godot` CHUẨN PRODUCTION MOBILE

AI phải khởi tạo tệp `res://project.godot` với chính xác các tham số tối ưu phần cứng di động và bật sẵn các cờ quan trọng (`physics_interpolation`, `use_occlusion_culling`, `shader_globals`, và **duy nhất 1 Autoload `GameEngine`**):

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameEngine="*res://source/engine/core/game_engine.gd"

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6

[input_devices]
pointing/emulate_touch_from_mouse=true
sensors/enable_gyroscope=true
sensors/enable_accelerometer=true

[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
common/physics_interpolation=true

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
occlusion_culling/use_occlusion_culling=true
shadows/directional_shadow/size=2048
environment/defaults/default_clear_color=Color(0.08, 0.1, 0.14, 1)

[shader_globals]
wind_strength={
"type": "float",
"value": 0.35
}
wind_direction={
"type": "vec2",
"value": Vector2(1, 0.4)
}
```

---

## 2. LUẬT THÉP KỸ THUẬT & CHỐT CHẶN BIÊN DỊCH GODOT 4.7.2

Mọi tệp mã nguồn `.gd` trong toàn bộ dự án (cả `engine/` và `gameplay/`) phải tuân thủ 8 luật thép sau để vượt qua trình biên dịch Godot 4.7.2 với **0 Errors & 0 Warnings**:

1. **100% Pure Offline Singleplayer Mobile:**
   * Cấm tạo `dedicated.tscn`, cấm cấu hình export Windows/Linux/macOS, cấm dùng `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer` hay bất kỳ RPC mạng nào. Game vận hành 100% độc lập kể cả khi bật chế độ máy bay.
2. **Nghiêm Cấm Lạm Dụng Autoload:**
   * Duy nhất `GameEngine` được phép nằm trong `[autoload]`. Mọi hệ thống con đều kế thừa `EngineSubsystem` và đăng ký qua `GameEngine.register_subsystem()`.
3. **Zero-Runtime-Allocation (Cấm cấp phát rác lúc đang chơi):**
   * Tuyệt đối cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` bên trong vòng lặp gameplay (`_process`, `_physics_process`, hệ thống chiến đấu, AI, nhặt đồ, di chuyển). Mọi đối tượng động phải lấy từ các bể chuyên biệt (`Pools`).
4. **100% Static Typing (Định kiểu tĩnh tuyệt đối):**
   * Mọi biến cục bộ, biến thành viên, tham số và kiểu trả về phải khai báo tường minh kiểu dữ liệu (`var items: Array[Dictionary] = []`, `var lookup: Dictionary[StringName, Variant] = {}`).
   * Mọi ID tra cứu (kỹ năng, vật phẩm, VFX, âm thanh, loài sinh vật) bắt buộc dùng `StringName` (`&"id_name"`) để so sánh địa chỉ bộ nhớ `O(1)`.
5. **Chống Lỗi Chia Số Nguyên (`INTEGER_DIVISION`):**
   * Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tính tỷ lệ/phần trăm.
6. **Hashing Chuẩn Godot 4.7.2:**
   * Bắt buộc sử dụng `HashingContext` (`HASH_SHA256` hoặc `HASH_MD5`) + `.hex_encode()`, cấm gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
7. **An Toàn Vector3 & `Basis.looking_at()`:**
   * Luôn kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at(dir, Vector3.UP)`.
8. **Chống Trùng Tên Thuộc Tính Node & Chuẩn Mobile Renderer:**
   * Không đặt tên biến cục bộ là `name`, `position`, `rotation`, `scale`, `visible`, `owner` trong lớp kế thừa `Node`.
   * Chỉ sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode=0`) cho thanh trượt Render Scale; cấm dùng MSAA 8x, FSR2 hay MetalFX trên Mobile Renderer.

---

## 3. KIẾN TRÚC `GameEngine` & `EngineSubsystem` (`res://source/engine/core/`)

### 3.1. Quy Chuẩn Đặt Tên & Tách Biệt Giao Tiếp
* Tất cả hệ thống con kế thừa từ `EngineSubsystem` đều có vòng đời 3 pha đồng bộ:
  1. `on_subsystem_init(engine: GameEngine) -> void`: Khởi tạo cấu trúc nội bộ, mở kết nối ổ đĩa, cấp phát bộ nhớ tĩnh.
  2. `on_subsystem_ready() -> void`: Đăng ký lắng nghe tín hiệu từ `SignalSubsystem` sau khi toàn bộ các Subsystem khác đã được khởi tạo xong.
  3. `on_subsystem_shutdown() -> void`: Xả dữ liệu lần cuối xuống đĩa và giải phóng bộ nhớ theo thứ tự ngược lại (`LIFO` — hệ thống khởi tạo sau cùng sẽ tắt đầu tiên).

### 3.2. Chuỗi Khởi Động 6 Pha Tại `BootScreen` (`boot_sequence`)
Khi `res://source/main.tscn` chạy lên, `GameEngine` điều phối quá trình nạp 100% tài nguyên thường trú vào RAM qua **6 pha tuần tự**, phát tín hiệu `boot_progress_changed(percent: float, status_key: StringName)` để cập nhật thanh tiến trình trên UI:

* **Pha 1 (`0% -> 15%`) — `ConfigSubsystem` & `SignalSubsystem`:**
  * Nạp `user://config/preferences.cfg` qua `ConfigFile`. Nếu chưa tồn tại, tự động khảo sát phần cứng thiết bị (tần số quét màn hình `DisplayServer.screen_get_refresh_rate()`, số nhân CPU `OS.get_processor_count()`) để thiết lập Preset tối ưu.
* **Pha 2 (`15% -> 35%`) — `LiveOpsSubsystem` (Fail-Safe CDN):**
  * Kiểm tra cờ `hot_update_enabled` trong `live_ops_config.json`. Nếu bật và có kết nối mạng, đối chiếu `version.json` trên Cloudflare Pages / GitHub Pages, tải và mount `user://patches/active_patch.pck`. Nếu Offline hoặc tắt tính năng -> Bỏ qua trong `< 5ms`, tuyệt đối không chặn game.
* **Pha 3 (`35% -> 50%`) — `SaveSubsystem` (LevelDB WAL + ZSTD):**
  * Mở `BinaryWalStorage` tại `user://saves/slot_0/`, nạp `profile.sst` & `world_delta.sst`, chạy lại (`Replay`) nhật ký `active.wal` để phục hồi tiến trình đến mili-giây cuối cùng.
* **Pha 4 (`50% -> 65%`) — `CatalogSubsystem` & `LocaleSubsystem`:**
  * Nạp 100% tệp JSON thông số cân bằng (`items`, `skills`, `species`, `actors`, `mounts`, `status_effects`) vào bộ nhớ `O(1)`.
  * Nạp tệp chuỗi ngắn (`.po`) của ngôn ngữ đang chọn vào `TranslationServer` C++.
* **Pha 5 (`65% -> 80%`) — `ShaderCacheSubsystem` (`PSOPrewarmer`):**
  * Gắn toàn bộ `Material` chứa `.gdshader` lên các `QuadMesh` ẩn và render qua 2 khung hình để ép GPU Driver biên dịch sẵn 100% mã máy Shader.
* **Pha 6 (`80% -> 100%`) — Cấp Phát Tĩnh 5 Bể Đối Tượng Chuyên Biệt:**
  * Cấp phát theo từng mẻ (batch) mỗi khung hình để UI không bị đứng hình: `ActorPool`, `CompanionPool`, `VFXPool`, `AudioPool`, `FloatingUIPool`.
  * Sau khi đạt `100%`, gọi `GameEngine.finalize_subsystem_bindings()` và mở khóa giao diện người chơi.
---

## 4. TÁCH BIỆT TẦN SỐ MÔ PHỎNG & HIỂN THỊ (`DECOUPLED 60Hz PHYSICS / 60-90-120Hz RENDER`)

1. **Nguyên Lý Vận Hành Chống Nóng Máy Mobile (Chuẩn Genshin Impact / ZZZ / PUBG Mobile):**
   * **Vòng Lặp Vật Lý & Chiến Đấu (`Physics & Combat Tick`):** Luôn khóa cố định ở **`60Hz` (`16.67ms/tick`)** thông qua `Engine.physics_ticks_per_second = 60`. Việc giữ cố định 60Hz cho tính toán vật lý giúp kết quả kiểm tra va chạm Hitbox, cửa sổ Phản đòn (`Parry Window 0.15s`) và khung hình bất tử (`I-Frames`) chính xác 100% trên mọi thiết bị, đồng thời ngăn CPU quá nhiệt (Thermal Throttling) khi chơi lâu.
   * **Tần Số Quét Hiển Thị (`Render FPS`):** Tách rời hoàn toàn khỏi Physics Tick. Người chơi có thể tùy chọn **`30 FPS` / `60 FPS` / `90 FPS` / `120 FPS`** trong `SettingsPanel`. Hệ thống kiểm tra tần số quét tối đa của màn hình (`DisplayServer.screen_get_refresh_rate()`) và tự động ẩn các mức FPS cao hơn giới hạn phần cứng của điện thoại.
   * **Nội Suy Vật Lý (`Physics Interpolation`):** Kích hoạt `common/physics_interpolation=true` trong `project.godot` để bộ kết xuất tự động nội suy vị trí và góc xoay giữa các bước mô phỏng 60Hz lên màn hình 90Hz/120Hz mượt mà tuyệt đối mà không tốn thêm tải CPU.

---

## 5. VÒNG ĐỜI THIẾT BỊ MOBILE (`PlatformSubsystem`)

`PlatformSubsystem` (`res://source/engine/core/platform_subsystem.gd`) kiểm soát toàn bộ tín hiệu hệ điều hành Android và iOS (`_notification(what: int)`):

1. **Tình Huống 1 — Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `NOTIFICATION_APPLICATION_FOCUS_OUT`):**
   * **Hành vi thực tế:** Người chơi bấm nút Home, vuốt thanh điều hướng để chuyển sang lướt Web, xem phim, nghe điện thoại hoặc khóa màn hình.
   * **Hành động của Engine:**
     * Đặt `_is_suspended = true`, tạm dừng vòng lặp mô phỏng (`get_tree().paused = true`) và tắt tiếng tổng (`AudioServer.set_bus_mute(0, true)`) để không phát nhạc nền đè lên ứng dụng khác và tiết kiệm pin tối đa.
     * Kích hoạt lưu Checkpoint an toàn xuống ổ đĩa (`SaveSubsystem.checkpoint_flush()`) phòng trường hợp sau đó người chơi vuốt tắt hẳn app từ trình đa nhiệm.
     * **NGHIÊM CẤM giải phóng RAM hay xóa Pool.** Khi người chơi quay lại game (`NOTIFICATION_APPLICATION_RESUMED` / `FOCUS_IN`), mở lại tiếng và bỏ tạm dừng ngay lập tức tại đúng khung hình cũ (`0s` chờ đợi).
2. **Tình Huống 2 — Nút Back Hệ Thống Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):**
   * Không tắt ngang ứng dụng; phát tín hiệu `exit_confirmation_requested` qua `SignalSubsystem` để mở hộp thoại xác nhận *"Bạn có muốn lưu tiến trình và thoát trò chơi không?"*.
3. **Tình Huống 3 — Thoát Hẳn Trò Chơi (`NOTIFICATION_WM_CLOSE_REQUEST` / Xác Nhận Thoát):**
   * Chặn tắt ngang bằng `get_tree().set_auto_accept_quit(false)`.
   * Hiển thị lớp phủ khóa toàn màn hình `ShutdownScreen` với thông báo: *"Đang lưu tiến trình và đóng trò chơi an toàn, vui lòng không tắt nguồn..."*.
   * Chạy tuần tự 4 bước có thanh tiến trình: Dừng mô phỏng (25%) -> Đồng bộ `WorldState` vào `SaveSubsystem` (50%) -> Nén ZSTD, ghi Atomic Rename & đóng File Handle (85%) -> Gọi `GameEngine.shutdown_all_subsystems()` giải phóng RAM tuần tự (100%) -> Gọi `get_tree().quit()`.

---

## 6. MÃ NGUỒN PRODUCTION ĐẦY ĐỦ (`res://source/engine/core/`)

### 6.1. `engine_subsystem.gd` & `game_engine.gd`
```gdscript
# res://source/engine/core/engine_subsystem.gd
class_name EngineSubsystem
extends Node

func on_subsystem_init(_engine: GameEngine) -> void:
	pass

func on_subsystem_ready() -> void:
	pass

func on_subsystem_shutdown() -> void:
	pass
```

```gdscript
# res://source/engine/core/game_engine.gd (Autoload duy nhất trong project.godot)
class_name GameEngine
extends Node

static var _instance: GameEngine = null
var _subsystems: Dictionary[Script, EngineSubsystem] = {}
var _ordered_list: Array[EngineSubsystem] = []

func _enter_tree() -> void:
	if _instance != null and _instance != self:
		queue_free()
		return
	_instance = self

static func register_subsystem(subsystem_script: Script) -> EngineSubsystem:
	if _instance == null:
		return null
	if _instance._subsystems.has(subsystem_script):
		return _instance._subsystems[subsystem_script]
	var instance: EngineSubsystem = subsystem_script.new() as EngineSubsystem
	instance.name = StringName(subsystem_script.get_global_name())
	_instance.add_child(instance)
	_instance._subsystems[subsystem_script] = instance
	_instance._ordered_list.append(instance)
	instance.on_subsystem_init(_instance)
	return instance

static func get_subsystem(subsystem_script: Script) -> EngineSubsystem:
	if _instance == null:
		return null
	return _instance._subsystems.get(subsystem_script, null)

static func finalize_subsystem_bindings() -> void:
	if _instance == null:
		return
	for sub: EngineSubsystem in _instance._ordered_list:
		sub.on_subsystem_ready()

static func shutdown_all_subsystems() -> void:
	if _instance == null:
		return
	for i: int in range(_instance._ordered_list.size() - 1, -1, -1):
		_instance._ordered_list[i].on_subsystem_shutdown()
		_instance._ordered_list[i].queue_free()
	_instance._ordered_list.clear()
	_instance._subsystems.clear()
```

### 6.2. `signal_subsystem.gd` (Kênh Tín Hiệu Trung Tâm — 0 Cấp Phát Rác)
```gdscript
# res://source/engine/core/signal_subsystem.gd
class_name SignalSubsystem
extends EngineSubsystem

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

### 6.3. `platform_subsystem.gd` (Quản Lý Vòng Đời Android / iOS)
```gdscript
# res://source/engine/core/platform_subsystem.gd
class_name PlatformSubsystem
extends EngineSubsystem

signal app_suspended
signal app_resumed
signal shutdown_started(status_message: String)
signal shutdown_progress(percent: float, status_message: String)

var _is_suspended: bool = false
var _is_shutting_down: bool = false

func on_subsystem_init(_engine: GameEngine) -> void:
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
