# Engine 03: Hardware Preset Detection & Encrypted Config (`ConfigSubsystem`)

**Document ID:** `ENG-03`  
**Module Path:** `res://source/engine/kernel/config_subsystem.gd`  
**Dependencies:** `STD-01`, `STD-03`, `ENG-01`, `ENG-08`

---

## 1. Thiết Kế Cấu Hình Cho `gl_compatibility` & Bảo Mật

1. **Khảo Sát Phần Cứng Tự Động (First-Run Auto-Preset):**
   * Dựa vào `OS.get_processor_count()`, `DisplayServer.screen_get_refresh_rate()` và tên GPU (`RenderingServer.get_video_adapter_name()`) để chọn `quality_preset` ban đầu:
     * Máy <= 4 nhân hoặc GPU đời cũ: `Smooth (0)` — `render_scale = 0.70`, `shadow_quality = 1 (1024)`, `vfx_quality = 1`, `chunk_render_distance = 3`.
     * Máy 6–8 nhân phổ thông: `Balanced (1)` — `render_scale = 0.85`, `shadow_quality = 1 (1024)`, `vfx_quality = 2`, `chunk_render_distance = 4`.
     * Máy Flagship >= 8 nhân: `HD (2)` — `render_scale = 0.95`, `shadow_quality = 2 (2048)`, `vfx_quality = 2`, `chunk_render_distance = 5`.
2. **Bảo Mật Tệp Cấu Hình (`user://config/preferences.enc`):**
   * Thay vì lưu `preferences.cfg` dạng plain-text dễ bị chỉnh sửa thông số khóa mục tiêu/độ nhạy hoặc chèn giá trị ngoài biên, toàn bộ nội dung `ConfigFile.encode_to_text()` được chuyển thành UTF-8 bytes, nén ZSTD và mã hóa qua `SecuritySubsystem` (`AES-256 + HMAC-SHA256`).
3. **Áp Dụng C++ Servers Trực Tiếp:**
   * Điều chỉnh FPS qua `Engine.max_fps`, Scaling 3D qua `Viewport.SCALING_3D_MODE_BILINEAR`, Shadow size qua `RenderingServer.directional_shadow_atlas_set_size()`, Bus âm lượng qua `AudioServer`, Ngôn ngữ qua `TranslationServer`.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/engine/kernel/config_subsystem.gd
class_name ConfigSubsystem
extends SubsystemContract

const CONFIG_DIR: String = "user://config/"
const CONFIG_PATH: String = "user://config/preferences.enc"
const ENC_DOMAIN: StringName = &"user_config"

var _cfg: ConfigFile = ConfigFile.new()

# Graphics Settings (GL_Compatibility Safe)
var quality_preset: int = 1          # 0: Smooth, 1: Balanced, 2: HD, 3: Ultra, 4: Custom
var target_fps: int = 60             # 30, 60, 90, 120
var render_scale: float = 0.85       # 0.60 -> 1.00
var anti_aliasing: int = 0           # 0: Off, 1: MSAA 2x (only when depth foam disabled)
var shadow_quality: int = 1          # 0: Off, 1: Low (1024), 2: Med (2048), 3: High (4096)
var chunk_render_distance: int = 4   # 1 -> 16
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
	if not FileAccess.file_exists(CONFIG_PATH):
		_auto_detect_initial_preset()
		save_preferences()
		return

	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	var raw_blob: PackedByteArray = FileAccess.get_file_as_bytes(CONFIG_PATH)
	if sec == null or raw_blob.is_empty():
		_auto_detect_initial_preset()
		save_preferences()
		return

	var plain_bytes: PackedByteArray = sec.verify_and_decrypt(raw_blob, ENC_DOMAIN)
	if plain_bytes.is_empty():
		_auto_detect_initial_preset()
		save_preferences()
		return

	if _cfg.parse(plain_bytes.get_string_from_utf8()) != OK:
		_auto_detect_initial_preset()
		save_preferences()
		return

	quality_preset = clampi(int(_cfg.get_value("graphics", "quality_preset", 1)), 0, 4)
	target_fps = clampi(int(_cfg.get_value("graphics", "target_fps", 60)), 30, 120)
	render_scale = clampf(float(_cfg.get_value("graphics", "render_scale", 0.85)), 0.60, 1.0)
	anti_aliasing = clampi(int(_cfg.get_value("graphics", "anti_aliasing", 0)), 0, 1)
	shadow_quality = clampi(int(_cfg.get_value("graphics", "shadow_quality", 1)), 0, 3)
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

	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var sealed: PackedByteArray = sec.encrypt_and_sign(_cfg.encode_to_text().to_utf8_buffer(), ENC_DOMAIN)
	if not sealed.is_empty():
		SecuritySubsystem.write_atomic_bytes(CONFIG_PATH, sealed)

func apply_all_settings() -> void:
	var max_hw_hz: int = int(DisplayServer.screen_get_refresh_rate())
	if max_hw_hz <= 0:
		max_hw_hz = 60
	Engine.max_fps = mini(target_fps, max_hw_hz)

	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = render_scale
		# GLES3 (gl_compatibility): MSAA 2x chỉ an toàn khi render_scale == 1.0
		if anti_aliasing == 1 and render_scale >= 0.99:
			vp.msaa_3d = Viewport.MSAA_2X
		else:
			vp.msaa_3d = Viewport.MSAA_DISABLED

	var shadow_sizes: Array[int] = [0, 1024, 2048, 4096]
	var sz: int = shadow_sizes[clampi(shadow_quality, 0, 3)]
	RenderingServer.directional_shadow_atlas_set_size(maxi(512, sz), false)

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
		sig.graphics_quality_changed.emit(shadow_quality, brightness)

func _auto_detect_initial_preset() -> void:
	var cpu_cores: int = OS.get_processor_count()
	if cpu_cores <= 4:
		quality_preset = 0
		render_scale = 0.70
		shadow_quality = 0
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
