# TDD-01: CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `TDD-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)
**MODULE PATH:** `res://source/engine/kernel/` | **REUSABILITY:** 100% Game-Agnostic Core Framework | **DEPENDENCIES:** `STD-00`

> **CHỈ THỊ BẮT BUỘC CHO AI:** Toàn bộ thư mục `res://source/engine/` là **Hạ tầng Engine lõi tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **TUYỆT ĐỐI KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic, tên biến hay dữ liệu đặc thù nào của trò chơi hiện tại. Mọi lớp dịch vụ trong `engine/` và `gameplay/` đều kế thừa `SubsystemContract` và đăng ký vào `GameEngine`.

---

## 1. TỆP CẤU HÌNH `project.godot` CHUẨN PRODUCTION MOBILE

AI phải khởi tạo tệp `res://project.godot` với cấu hình **Mobile Renderer (`Vulkan` trên Android / `Metal` trên iOS)**, bật sẵn `physics_interpolation`, `use_occlusion_culling`, `shader_globals`, `enable_gyroscope`, `default_bus_layout.tres`, `layer_names` 1–8 và **duy nhất 1 Autoload `GameEngine`**:

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameEngine="*res://source/engine/kernel/game_engine.gd"

[audio]
buses/default_bus_layout="res://default_bus_layout.tres"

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

[layer_names]
3d_physics/layer_1="Terrain"
3d_physics/layer_2="PlayerBody"
3d_physics/layer_3="EnemyBody"
3d_physics/layer_4="PlayerHurtbox"
3d_physics/layer_5="EnemyHurtbox"
3d_physics/layer_6="LootSensor"
3d_physics/layer_7="Interactable"
3d_physics/layer_8="CameraOccluder"

[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
common/physics_interpolation=true

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="mobile"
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

Mọi tệp mã nguồn `.gd` trong toàn bộ dự án phải tuân thủ 8 luật thép sau để vượt qua trình biên dịch Godot 4.7.2 với **0 Errors & 0 Warnings**:

1. **100% Pure Offline Singleplayer Mobile:**
   * Cấm tạo `dedicated.tscn`, cấm cấu hình export Windows/Linux/macOS, cấm dùng `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer` hay bất kỳ RPC mạng nào. Game vận hành 100% độc lập kể cả khi bật chế độ máy bay.
2. **Duy Nhất 1 Autoload & Cấm `class_name` Trên Autoload:**
   * Duy nhất `GameEngine` được phép nằm trong `[autoload]` của `project.godot`, và `game_engine.gd` tuyệt đối không có `class_name`.
   * Mọi hệ thống con đều kế thừa `SubsystemContract` và đăng ký qua `GameEngine.register_subsystem()`.
3. **Zero-Runtime-Allocation & C++ Servers First:**
   * Cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` bên trong vòng lặp gameplay (`_process`, `_physics_process`, Combat, AI, Loot).
   * Mọi thực thể động lấy từ 5 Pools; truy vấn va chạm dùng `PhysicsServer3D.space_get_direct_state()`; số lượng lớn đối tượng dùng `RenderingServer` / `MultiMesh`.
4. **100% Static Typing:**
   * Khai báo tường minh kiểu cho mọi biến, tham số và kiểu trả về (`Array[Type]`, `Dictionary[KeyType, ValueType]`). Dùng `StringName` (`&"id_name"`) cho khóa tra cứu `O(1)`.
5. **Chống Lỗi Chia Số Nguyên (`INTEGER_DIVISION`):**
   * Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tính tỷ lệ/phần trăm.
6. **Hashing Chuẩn Godot 4.7.2:**
   * Dùng `HashingContext` (`HASH_SHA256` hoặc `HASH_MD5`) + `.hex_encode()` / `.decode_u32(0)`, cấm gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
7. **An Toàn `Vector3` & `Basis.looking_at()`:**
   * Kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at(dir, Vector3.UP)`.
8. **Chống Trùng Tên Thuộc Tính Node & Chuẩn Mobile Renderer:**
   * Không đặt tên biến cục bộ là `name`, `position`, `rotation`, `scale`, `visible`, `owner`, `ready`, `process`.
   * Chỉ sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode=0`); cấm dùng MSAA 8x; trên Mobile TBDR tắt MSAA khi bật shader đọc `DEPTH_TEXTURE`/`SCREEN_TEXTURE`.

---

## 3. KIẾN TRÚC `GameEngine` & `SubsystemContract` (`res://source/engine/kernel/`)

### 3.1. Vòng Đời 3 Pha Đồng Bộ Của `SubsystemContract`
1. `on_subsystem_init() -> void`: Khởi tạo cấu trúc nội bộ, đọc config/ổ đĩa, cấp phát bộ nhớ tĩnh.
2. `on_subsystem_ready() -> void`: Đăng ký lắng nghe tín hiệu từ `SignalSubsystem` sau khi toàn bộ các Subsystem khác đã được khởi tạo xong.
3. `on_subsystem_shutdown() -> void`: Xả dữ liệu lần cuối xuống đĩa và giải phóng bộ nhớ theo thứ tự ngược lại (`LIFO`).

### 3.2. Chuỗi Khởi Động 6 Pha Tại `BootView` (`res://source/main.gd`)
* **Pha 1 (`0% -> 15%`) — Kernel (`SignalSubsystem`, `ConfigSubsystem`, `PlatformSubsystem`, `MemorySubsystem`):** Nạp `user://config/preferences.cfg` hoặc tự khảo sát phần cứng để lập Preset tối ưu.
* **Pha 2 (`15% -> 35%`) — `LiveOpsSubsystem` (Fail-Safe CDN):** Kiểm tra `res://data/schemas/live_ops.json`, đối chiếu `version.json` (kèm `min_client_version`), tải và mount `user://patches/active_patch.pck`. Offline/lỗi -> bỏ qua `< 5ms`.
* **Pha 3 (`35% -> 50%`) — `SaveSubsystem` (LevelDB WAL + ZSTD):** Mở `WalStorage` tại `user://saves/slot_0/`, nạp `profile.sst` & `world_delta.sst`, chạy replay nhật ký `.wal`.
* **Pha 4 (`50% -> 65%`) — `CatalogSubsystem`, `CatalogValidator` & `LocaleSubsystem`:** Nạp JSON trong `res://data/schemas/` vào bộ nhớ `O(1)`, kiểm tra khóa ngoại lúc debug, nạp `.po` vào `TranslationServer` C++.
* **Pha 5 (`65% -> 80%`) — `ShaderPackSubsystem` & `PsoPrewarmer`:** Kiểm duyệt gói Shader cộng đồng (nếu có) và render `QuadMesh` ẩn qua 2 khung hình ép GPU biên dịch sẵn 100% Shaders.
* **Pha 6 (`80% -> 100%`) — Cấp Phát Tĩnh 5 Pools & Tải Vùng 1 (`WorldState`):** Cấp phát `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`, gọi `GameEngine.finalize_subsystem_bindings()` và mở vùng thế giới đầu tiên.

---

## 4. TÁCH BIỆT TẦN SỐ MÔ PHỎNG & HIỂN THỊ (`DECOUPLED 60Hz PHYSICS / 60-90-120Hz RENDER`)

* **Vòng Lặp Vật Lý & Chiến Đấu (`60Hz` cố định):** Khóa `Engine.physics_ticks_per_second = 60` giúp Hitbox, cửa sổ Parry (`0.15s`) và I-Frames chính xác tuyệt đối trên mọi thiết bị và ngăn quá nhiệt CPU.
* **Tần Số Quét Hiển Thị (`30 / 60 / 90 / 120 FPS`):** Tách rời khỏi Physics Tick, tự động ẩn các mức vượt quá `DisplayServer.screen_get_refresh_rate()`.
* **Nội Suy Vật Lý (`Physics Interpolation`):** Bật `common/physics_interpolation=true` giúp engine C++ tự nội suy khung hình mượt mà lên 90/120Hz.

---

## 5. VÒNG ĐỜI THIẾT BỊ MOBILE (`PlatformSubsystem`)

1. **Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):** Đặt `get_tree().paused = true`, mute Bus 0 qua `AudioServer`, đồng bộ dữ liệu và gọi `SaveSubsystem.checkpoint_flush_async()` (không giải phóng RAM/Pool để quay lại tức thì trong `0s`).
2. **Quay Lại (`NOTIFICATION_APPLICATION_RESUMED` / `FOCUS_IN`):** Khôi phục trạng thái âm thanh theo `ConfigSubsystem`, bỏ pause và phát lại `ui_safe_area_updated`.
3. **Nút Back Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):** Phát `exit_confirmation_requested` qua `SignalSubsystem`.
4. **Thoát Hẳn (`NOTIFICATION_WM_CLOSE_REQUEST`):** Chặn thoát ngang (`set_auto_accept_quit(false)`), hiện `ShutdownView` chạy tuần tự 4 bước (Pause -> Sync -> Nén ZSTD đồng bộ & đóng file -> `GameEngine.shutdown_all_subsystems()` -> `get_tree().quit()`).

---

## 6. MÃ NGUỒN PRODUCTION ĐẦY ĐỦ (`res://source/engine/kernel/` & `res://source/main.gd`)

### 6.1. `signal_subsystem.gd`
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
signal drs_config_changed(enabled: bool, base_scale: float)
@warning_ignore("unused_signal")
signal ui_safe_area_updated(safe_rect: Rect2i)
@warning_ignore("unused_signal")
signal region_transition_started(region_id: StringName)
@warning_ignore("unused_signal")
signal region_transition_finished(region_id: StringName)
@warning_ignore("unused_signal")
signal damage_number_requested(world_pos: Vector3, amount: int, is_crit: bool, tag_key: StringName)
@warning_ignore("unused_signal")
signal hit_stop_triggered(duration_sec: float, time_scale: float)
@warning_ignore("unused_signal")
signal speech_bubble_requested(target_node: Node3D, text_key: StringName, duration_sec: float)
```

### 6.2. `config_subsystem.gd`
```gdscript
# res://source/engine/kernel/config_subsystem.gd
class_name ConfigSubsystem
extends SubsystemContract

const CONFIG_DIR: String = "user://config/"
const CONFIG_PATH: String = "user://config/preferences.cfg"

var _cfg: ConfigFile = ConfigFile.new()

# Graphics Settings
var quality_preset: int = 1          # 0: Smooth, 1: Balanced, 2: HD, 3: Ultra, 4: Custom
var target_fps: int = 60             # 30, 60, 90, 120
var render_scale: float = 0.85       # 0.60 -> 1.00
var anti_aliasing: int = 1           # 0: Off, 1: FXAA, 2: MSAA 2x, 3: MSAA 4x
var shadow_quality: int = 2          # 0: Off, 1: Low (1024), 2: Med (2048), 3: High (4096)
var chunk_render_distance: int = 4   # 1 -> Max World Chunks (Hard cap 16)
var vfx_quality: int = 2             # 0: Off, 1: Low, 2: Medium, 3: High
var show_pet_nametag: bool = true
var brightness: float = 1.0
var drs_enabled: bool = true

# Controls & Gyro Settings
var joystick_fixed: bool = false
var camera_sensitivity: float = 1.0
var lock_on_assist_percent: float = 0.65
var camera_assist_speed: float = 0.50
var flight_gyro_enabled: bool = true
var flight_gyro_sensitivity: float = 1.0

# Audio Settings
var master_volume: float = 1.0
var bgm_volume: float = 0.8
var sfx_volume: float = 1.0
var voice_volume: float = 1.0
var ui_sfx_enabled: bool = true

# System
var language_code: String = "vi"

func on_subsystem_init() -> void:
	if not DirAccess.dir_exists_absolute(CONFIG_DIR):
		DirAccess.make_dir_recursive_absolute(CONFIG_DIR)
	load_preferences()

func on_subsystem_ready() -> void:
	apply_all_settings()

func load_preferences() -> void:
	if _cfg.load(CONFIG_PATH) != OK:
		_auto_detect_initial_preset()
		save_preferences()
		return
	quality_preset = int(_cfg.get_value("graphics", "quality_preset", 1))
	target_fps = int(_cfg.get_value("graphics", "target_fps", 60))
	render_scale = clampf(float(_cfg.get_value("graphics", "render_scale", 0.85)), 0.60, 1.0)
	anti_aliasing = clampi(int(_cfg.get_value("graphics", "anti_aliasing", 1)), 0, 3)
	shadow_quality = clampi(int(_cfg.get_value("graphics", "shadow_quality", 2)), 0, 3)
	chunk_render_distance = clampi(int(_cfg.get_value("graphics", "chunk_render_distance", 4)), 1, 16)
	vfx_quality = clampi(int(_cfg.get_value("graphics", "vfx_quality", 2)), 0, 3)
	show_pet_nametag = bool(_cfg.get_value("graphics", "show_pet_nametag", true))
	brightness = clampf(float(_cfg.get_value("graphics", "brightness", 1.0)), 0.7, 1.3)
	drs_enabled = bool(_cfg.get_value("graphics", "drs_enabled", true))

	joystick_fixed = bool(_cfg.get_value("controls", "joystick_fixed", false))
	camera_sensitivity = clampf(float(_cfg.get_value("controls", "camera_sensitivity", 1.0)), 0.2, 2.0)
	lock_on_assist_percent = clampf(float(_cfg.get_value("controls", "lock_on_assist_percent", 0.65)), 0.0, 1.0)
	camera_assist_speed = clampf(float(_cfg.get_value("controls", "camera_assist_speed", 0.50)), 0.0, 1.0)
	flight_gyro_enabled = bool(_cfg.get_value("controls", "flight_gyro_enabled", true))
	flight_gyro_sensitivity = clampf(float(_cfg.get_value("controls", "flight_gyro_sensitivity", 1.0)), 0.2, 2.0)

	master_volume = clampf(float(_cfg.get_value("audio", "master_volume", 1.0)), 0.0, 1.0)
	bgm_volume = clampf(float(_cfg.get_value("audio", "bgm_volume", 0.8)), 0.0, 1.0)
	sfx_volume = clampf(float(_cfg.get_value("audio", "sfx_volume", 1.0)), 0.0, 1.0)
	voice_volume = clampf(float(_cfg.get_value("audio", "voice_volume", 1.0)), 0.0, 1.0)
	ui_sfx_enabled = bool(_cfg.get_value("audio", "ui_sfx_enabled", true))

	language_code = str(_cfg.get_value("system", "language_code", "vi"))

func save_preferences() -> void:
	_cfg.set_value("graphics", "quality_preset", quality_preset)
	_cfg.set_value("graphics", "target_fps", target_fps)
	_cfg.set_value("graphics", "render_scale", render_scale)
	_cfg.set_value("graphics", "anti_aliasing", anti_aliasing)
	_cfg.set_value("graphics", "shadow_quality", shadow_quality)
	_cfg.set_value("graphics", "chunk_render_distance", chunk_render_distance)
	_cfg.set_value("graphics", "vfx_quality", vfx_quality)
	_cfg.set_value("graphics", "show_pet_nametag", show_pet_nametag)
	_cfg.set_value("graphics", "brightness", brightness)
	_cfg.set_value("graphics", "drs_enabled", drs_enabled)

	_cfg.set_value("controls", "joystick_fixed", joystick_fixed)
	_cfg.set_value("controls", "camera_sensitivity", camera_sensitivity)
	_cfg.set_value("controls", "lock_on_assist_percent", lock_on_assist_percent)
	_cfg.set_value("controls", "camera_assist_speed", camera_assist_speed)
	_cfg.set_value("controls", "flight_gyro_enabled", flight_gyro_enabled)
	_cfg.set_value("controls", "flight_gyro_sensitivity", flight_gyro_sensitivity)

	_cfg.set_value("audio", "master_volume", master_volume)
	_cfg.set_value("audio", "bgm_volume", bgm_volume)
	_cfg.set_value("audio", "sfx_volume", sfx_volume)
	_cfg.set_value("audio", "voice_volume", voice_volume)
	_cfg.set_value("audio", "ui_sfx_enabled", ui_sfx_enabled)

	_cfg.set_value("system", "language_code", language_code)
	_cfg.save(CONFIG_PATH)

func apply_all_settings() -> void:
	var max_hw_hz: int = int(DisplayServer.screen_get_refresh_rate())
	if max_hw_hz <= 0:
		max_hw_hz = 60
	Engine.max_fps = mini(target_fps, max_hw_hz)

	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = render_scale
		vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA if anti_aliasing == 1 else Viewport.SCREEN_SPACE_AA_DISABLED
		if anti_aliasing == 2:
			vp.msaa_3d = Viewport.MSAA_2X
		elif anti_aliasing == 3:
			vp.msaa_3d = Viewport.MSAA_4X
		else:
			vp.msaa_3d = Viewport.MSAA_DISABLED

	_apply_audio_bus(&"Master", master_volume)
	_apply_audio_bus(&"BGM", bgm_volume)
	_apply_audio_bus(&"SFX", sfx_volume)
	_apply_audio_bus(&"Voice", voice_volume)
	_apply_audio_bus(&"UI", 1.0 if ui_sfx_enabled else 0.0)

	TranslationServer.set_locale(language_code)

	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.drs_config_changed.emit(drs_enabled, render_scale)
		sig.render_distance_changed.emit(chunk_render_distance)
		sig.vfx_quality_changed.emit(vfx_quality)

func _auto_detect_initial_preset() -> void:
	var cpu_cores: int = OS.get_processor_count()
	if cpu_cores <= 4:
		quality_preset = 0
		render_scale = 0.70
		shadow_quality = 1
		vfx_quality = 1
		chunk_render_distance = 3
	elif cpu_cores >= 8:
		quality_preset = 2
		render_scale = 0.90
		shadow_quality = 2
		vfx_quality = 2
		chunk_render_distance = 5
	else:
		quality_preset = 1

func _apply_audio_bus(bus_name: StringName, linear_vol: float) -> void:
	var idx: int = AudioServer.get_bus_index(bus_name)
	if idx < 0:
		return
	AudioServer.set_bus_mute(idx, linear_vol <= 0.001)
	AudioServer.set_bus_volume_db(idx, linear_to_db(maxf(0.0001, linear_vol)))
```

### 6.3. `platform_subsystem.gd`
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

	shutdown_progress.emit(85.0, "Đang nén ZSTD và ghi an toàn xuống bộ nhớ...")
	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.finalize_and_close()
	await get_tree().process_frame

	shutdown_progress.emit(100.0, "Hoàn tất! Đang thoát ứng dụng...")
	GameEngine.shutdown_all_subsystems()
	await get_tree().create_timer(0.15, true, false, true).timeout
	get_tree().quit()
```

### 6.4. `res://source/main.gd` (Boot Orchestrator 6 Pha)
```gdscript
# res://source/main.gd
class_name MainBoot
extends Node

@export var boot_view_scene: PackedScene
@export var first_region_path: String = "res://source/gameplay/world/valley_region.tscn"
@export var resident_materials: Array[Material] = []

var _boot_view: BootView = null

func _ready() -> void:
	_boot_view = boot_view_scene.instantiate() as BootView
	add_child(_boot_view)
	await _run_boot_sequence()

func _run_boot_sequence() -> void:
	_update_boot(5.0, "Đang khởi tạo lõi hệ thống...")
	GameEngine.register_subsystem(SignalSubsystem)
	GameEngine.register_subsystem(ConfigSubsystem)
	GameEngine.register_subsystem(PlatformSubsystem)
	GameEngine.register_subsystem(MemorySubsystem)
	await get_tree().process_frame

	_update_boot(20.0, "Đang kiểm tra bản cập nhật dữ liệu...")
	var live_ops: LiveOpsSubsystem = GameEngine.register_subsystem(LiveOpsSubsystem) as LiveOpsSubsystem
	if live_ops != null:
		await live_ops.execute_boot_patch_check()

	_update_boot(40.0, "Đang khôi phục tiến trình lưu trữ...")
	GameEngine.register_subsystem(SaveSubsystem)
	await get_tree().process_frame

	_update_boot(55.0, "Đang nạp dữ liệu cân bằng và ngôn ngữ...")
	GameEngine.register_subsystem(CatalogSubsystem)
	GameEngine.register_subsystem(LocaleSubsystem)
	if OS.is_debug_build():
		CatalogValidator.validate_all()
	await get_tree().process_frame

	_update_boot(70.0, "Đang biên dịch trước Shader GPU...")
	GameEngine.register_subsystem(ShaderPackSubsystem)
	var prewarmer: PsoPrewarmer = GameEngine.register_subsystem(PsoPrewarmer) as PsoPrewarmer
	if prewarmer != null:
		await prewarmer.prewarm_materials(resident_materials)

	_update_boot(85.0, "Đang cấp phát tĩnh các bể đối tượng...")
	GameEngine.register_subsystem(SpatialCullingSubsystem)
	GameEngine.register_subsystem(VfxPool)
	GameEngine.register_subsystem(AudioPool)
	GameEngine.register_subsystem(ActorPool)
	GameEngine.register_subsystem(CompanionPool)
	GameEngine.register_subsystem(FloatingUiPool)
	await get_tree().process_frame

	GameEngine.finalize_subsystem_bindings()

	_update_boot(95.0, "Đang tải vùng thế giới đầu tiên...")
	var world_state: WorldState = GameEngine.register_subsystem(WorldState) as WorldState
	if world_state != null:
		await world_state.load_region_async(StringName("valley_region"), first_region_path)

	_update_boot(100.0, "Sẵn sàng!")
	await get_tree().process_frame
	if is_instance_valid(_boot_view):
		_boot_view.queue_free()
		_boot_view = null

func _update_boot(percent: float, msg: String) -> void:
	if is_instance_valid(_boot_view):
		_boot_view.set_progress(percent, msg)
```
