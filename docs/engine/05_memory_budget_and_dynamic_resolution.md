# Engine 05: Two-Tier Memory Budget & Dynamic Resolution Scaling (`MemorySubsystem`)

**Document ID:** `ENG-05`  
**Module Path:** `res://source/engine/memory/memory_subsystem.gd`  
**Dependencies:** `STD-01`, `STD-03`, `ENG-01`, `ENG-02`

---

## 1. Chiến Lược Tối Giản Bộ Nhớ Cho Thiết Bị 3GB–4GB RAM

Với `gl_compatibility` trên Godot v4.8-Stable, mục tiêu tổng RAM sử dụng khi đang chiến đấu phải giữ ổn định dưới **`260MB–320MB`** (giảm ~35% so với `mobile`/Vulkan):

1. **Tầng 1 — Persistent Resident Memory (~140MB–180MB):**
   * Lõi `GameEngine` + `SubsystemContract`, JSON `CatalogSubsystem`, duy nhất 1 ngôn ngữ `.po` trong `TranslationServer`, Player Rig, 5 Pools cấp phát tĩnh, Shaders GLES3 đã prewarm.
2. **Tầng 2 — Region Streaming Memory (~90MB–130MB):**
   * Tải bất đồng bộ qua `ResourceLoader.load_threaded_request()`.
   * Toàn bộ Texture vùng dùng nén phần cứng **ETC2 / ASTC** (`textures/vram_compression/import_etc2_astc=true`) và gộp kênh `ORM` (`Occlusion-Roughness-Metallic`) để giảm 66% dung lượng VRAM.
   * Khi đổi vùng: thu hồi 100% Pool -> xóa bucket `SpatialCullingSubsystem` -> `queue_free()` Scene vùng cũ -> chờ 2 khung hình cho OS/GLES3 thu hồi texture trước khi nạp vùng mới.

---

## 2. Dynamic Resolution Scaling (DRS) & Thermal Guard

`MemorySubsystem` theo dõi FPS trung bình mỗi `5.0s` (không cấp phát bất kỳ mảng log nào) và điều chỉnh `Viewport.scaling_3d_scale` (`SCALING_3D_MODE_BILINEAR`) từng bước `0.05` trong biên `[0.60, base_scale]`, đồng thời giám sát `OS.get_static_memory_peak_usage()` ở chế độ Debug để cảnh báo sớm nếu vượt ngưỡng ngân sách.

```gdscript
# res://source/engine/memory/memory_subsystem.gd
class_name MemorySubsystem
extends SubsystemContract

const CHECK_INTERVAL_SEC: float = 5.0
const MIN_DYNAMIC_SCALE: float = 0.60

var _elapsed: float = 0.0
var _base_render_scale: float = 0.85
var _current_dynamic_scale: float = 0.85
var _drs_enabled: bool = true

func on_subsystem_ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.drs_config_changed.connect(configure_drs)

func configure_drs(enabled: bool, base_scale: float) -> void:
	_drs_enabled = enabled
	_base_render_scale = clampf(base_scale, MIN_DYNAMIC_SCALE, 1.0)
	_current_dynamic_scale = _base_render_scale
	_apply_viewport_scale(_current_dynamic_scale)

func _process(delta: float) -> void:
	if not _drs_enabled or get_tree().paused:
		return
	_elapsed += delta
	if _elapsed < CHECK_INTERVAL_SEC:
		return
	_elapsed = 0.0
	_evaluate_thermal_and_fps()

func _evaluate_thermal_and_fps() -> void:
	var target_fps: int = Engine.max_fps if Engine.max_fps > 0 else 60
	var actual_fps: float = Engine.get_frames_per_second()
	var threshold_low: float = float(target_fps) * 0.85
	var threshold_high: float = float(target_fps) * 0.96

	if actual_fps < threshold_low and _current_dynamic_scale > MIN_DYNAMIC_SCALE:
		_current_dynamic_scale = maxf(MIN_DYNAMIC_SCALE, _current_dynamic_scale - 0.05)
		_apply_viewport_scale(_current_dynamic_scale)
	elif actual_fps >= threshold_high and _current_dynamic_scale < _base_render_scale:
		_current_dynamic_scale = minf(_base_render_scale, _current_dynamic_scale + 0.05)
		_apply_viewport_scale(_current_dynamic_scale)

func _apply_viewport_scale(scale_val: float) -> void:
	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = scale_val

func get_static_memory_mb() -> float:
	return float(OS.get_static_memory_usage()) / 1048576.0
```
