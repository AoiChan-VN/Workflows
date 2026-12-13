# Gameplay 12: UI Views (`BootView`, `ShutdownView`, `InventoryView`, `SettingsView`, `LoreModal`, `ShaderPackModal`, `DebugProfilerHud`)

**Document ID:** `GDD-12`  
**Module Paths:** `res://source/gameplay/ui/boot_view.gd`, `shutdown_view.gd`, `inventory_view.gd`, `lore_modal.gd`, `settings_view.gd`, `shader_pack_modal.gd`, `debug_profiler_hud.gd`  
**Dependencies:** `ENG-03`, `ENG-04`, `ENG-12`, `ENG-13`, `GDD-02`, `GDD-10`

---

## 1. Cấu Trúc & Mã Nguồn Các Màn Hình Hệ Thống (`BootView`, `ShutdownView`, `DebugProfilerHud`)

### 1.1. `res://source/gameplay/ui/boot_view.gd` & `shutdown_view.gd`
```gdscript
# res://source/gameplay/ui/boot_view.gd
class_name BootView
extends CanvasLayer

@export var progress_bar: ProgressBar
@export var status_label: Label

func set_progress(percent: float, msg: String) -> void:
	if progress_bar != null:
		progress_bar.value = clampf(percent, 0.0, 100.0)
	if status_label != null:
		status_label.text = msg
```

```gdscript
# res://source/gameplay/ui/shutdown_view.gd
class_name ShutdownView
extends CanvasLayer

@export var progress_bar: ProgressBar
@export var status_label: Label

func _ready() -> void:
	visible = false
	process_mode = Node.PROCESS_MODE_ALWAYS
	var plat: PlatformSubsystem = GameEngine.get_subsystem(PlatformSubsystem) as PlatformSubsystem
	if plat != null:
		plat.shutdown_started.connect(_on_started)
		plat.shutdown_progress.connect(_on_progress)

func _on_started(msg: String) -> void:
	visible = true
	if status_label != null:
		status_label.text = msg

func _on_progress(percent: float, msg: String) -> void:
	if progress_bar != null:
		progress_bar.value = percent
	if status_label != null:
		status_label.text = msg
```

### 1.2. `res://source/gameplay/ui/debug_profiler_hud.gd`
```gdscript
# res://source/gameplay/ui/debug_profiler_hud.gd
class_name DebugProfilerHud
extends CanvasLayer

@export var telemetry_label: Label
var _accum: float = 0.0

func _ready() -> void:
	visible = OS.is_debug_build()

func _process(delta: float) -> void:
	if not visible or telemetry_label == null:
		return
	_accum += delta
	if _accum < 0.5:
		return
	_accum = 0.0
	var mem: MemorySubsystem = GameEngine.get_subsystem(MemorySubsystem) as MemorySubsystem
	var ram_mb: float = mem.get_static_memory_mb() if mem != null else 0.0
	var draw_calls: int = RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME)
	telemetry_label.text = "FPS: %d | RAM: %.1f MB | DrawCalls: %d" % [int(Engine.get_frames_per_second()), ram_mb, draw_calls]
```

---

## 2. Balo 3-Tab (`InventoryView`), `LoreModal`, `SettingsView` & `ShaderPackModal`

```gdscript
# res://source/gameplay/ui/lore_modal.gd
class_name LoreModal
extends Control

@export var title_label: Label
@export var rich_body: RichTextLabel

func open_entry(category: String, entry_id: StringName, display_title: String) -> void:
	var locale: LocaleSubsystem = GameEngine.get_subsystem(LocaleSubsystem) as LocaleSubsystem
	if title_label != null:
		title_label.text = display_title
	if rich_body != null and locale != null:
		rich_body.text = locale.load_lore_bbcode(category, entry_id)
	visible = true

func close_modal() -> void:
	if rich_body != null:
		rich_body.text = ""
	visible = false
```

```gdscript
# res://source/gameplay/ui/inventory_view.gd
class_name InventoryView
extends Control

@export var tab_container: TabContainer
@export var stats_label: Label
@export var lore_modal: LoreModal

func refresh_from_model(model: PlayerModel) -> void:
	if model == null or stats_label == null:
		return
	var s: Dictionary = model.computed_stats
	stats_label.text = "HP: %d | ATK: %d | DEF: %d | CRIT: %d%%" % [
		int(s.get(&"max_hp", 0.0)),
		int(s.get(&"atk", 0.0)),
		int(s.get(&"def", 0.0)),
		int(roundf(float(s.get(&"crit_rate", 0.0)) * 100.0))
	]
```

```gdscript
# res://source/gameplay/ui/settings_view.gd
class_name SettingsView
extends Control

func apply_graphics_preset(preset_id: int) -> void:
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	if cfg == null:
		return
	cfg.quality_preset = clampi(preset_id, 0, 3)
	match cfg.quality_preset:
		0:
			cfg.render_scale = 0.70
			cfg.anti_aliasing = 0
			cfg.shadow_quality = 0
			cfg.vfx_quality = 1
		1:
			cfg.render_scale = 0.85
			cfg.anti_aliasing = 0
			cfg.shadow_quality = 1
			cfg.vfx_quality = 2
		2:
			cfg.render_scale = 0.95
			cfg.anti_aliasing = 0
			cfg.shadow_quality = 2
			cfg.vfx_quality = 2
		3:
			cfg.render_scale = 1.00
			cfg.anti_aliasing = 1 # MSAA 2x an toàn vì render_scale == 1.0
			cfg.shadow_quality = 3
			cfg.vfx_quality = 3
	cfg.apply_all_settings()
	cfg.save_preferences()

func trigger_save_and_exit() -> void:
	var plat: PlatformSubsystem = GameEngine.get_subsystem(PlatformSubsystem) as PlatformSubsystem
	if plat != null:
		plat.request_graceful_shutdown()
```

```gdscript
# res://source/gameplay/ui/shader_pack_modal.gd
class_name ShaderPackModal
extends Control

@export var pack_list: ItemList
@export var info_label: Label
@export var apply_button: Button

var _scanned_packs: Array[Dictionary] = []
var _selected_idx: int = -1

func _ready() -> void:
	if pack_list != null:
		pack_list.item_selected.connect(_on_pack_selected)
	if apply_button != null:
		apply_button.pressed.connect(_on_apply_pressed)

func open_modal() -> void:
	visible = true
	refresh_packs()

func refresh_packs() -> void:
	var sys: ShaderPackSubsystem = GameEngine.get_subsystem(ShaderPackSubsystem) as ShaderPackSubsystem
	if sys == null or pack_list == null:
		return
	pack_list.clear()
	_selected_idx = -1
	_scanned_packs = sys.scan_available_packs()
	for idx: int in range(_scanned_packs.size()):
		var p: Dictionary = _scanned_packs[idx]
		var valid: bool = bool(p.get("valid", false))
		var label_text: String = str(p.get("name", p.get("file_name", "Pack")))
		if not valid:
			label_text = "[!] " + label_text
		pack_list.add_item(label_text)
		if not valid:
			pack_list.set_item_custom_fg_color(idx, Color(0.95, 0.35, 0.35))

func _on_pack_selected(index: int) -> void:
	_selected_idx = index
	if info_label == null or index < 0 or index >= _scanned_packs.size():
		return
	var p: Dictionary = _scanned_packs[index]
	if bool(p.get("valid", false)):
		info_label.text = "%s - v%s (%s)" % [str(p.get("name", "")), str(p.get("version", "1.0")), str(p.get("author", "Unknown"))]
	else:
		info_label.text = "Không hợp lệ: " + str(p.get("error", "Unknown error"))

func _on_apply_pressed() -> void:
	if _selected_idx < 0 or _selected_idx >= _scanned_packs.size():
		return
	var sys: ShaderPackSubsystem = GameEngine.get_subsystem(ShaderPackSubsystem) as ShaderPackSubsystem
	if sys != null:
		var ok: bool = sys.apply_pack(str(_scanned_packs[_selected_idx].get("file_name", "")))
		if info_label != null:
			info_label.text = "Đã kích hoạt Shader Pack!" if ok else "Gói không tương thích GL_Compatibility, giữ nguyên mặc định."
```
