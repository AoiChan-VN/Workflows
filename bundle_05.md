# AI Context Bundle — `bundle_05.md` (Part 5/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Core/Commands, Scenes/Resources
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_06.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_05.md | ... -->`.

## Files in this part
- `res://src/core/state_store.gd`
- `res://src/core/theme_builder.gd`
- `res://scenes/blender_ui.tscn`
- `res://scenes/ui/modals/context_menu.tscn`

---

### `res://src/core/state_store.gd` [lines 1-638 of 638 | sha256: c863cce48012]
```gdscript
extends Node

# Autoload: StateStore - Single Source of Truth cho Document, Editor State va App Settings.

const SETTING_TYPES: Dictionary = {
	"schema_version": "int",
	"ui_scale": "float",
	"language": "int",
	"show_tooltips": "bool",
	"respect_safe_area": "bool",
	"theme_preset": "int",
	"accent_color": "string",
	"anti_aliasing": "int",
	"show_grid": "bool",
	"show_axes": "bool",
	"emulate_3_button_mouse": "bool",
	"drag_threshold_px": "int",
	"double_tap_ms": "int",
	"orbit_method": "int",
	"orbit_sensitivity": "float",
	"zoom_to_pointer": "bool",
	"invert_zoom": "bool",
	"keymap_preset": "string",
	"undo_steps": "int",
	"memory_limit_mb": "int",
	"target_fps": "int",
	"auto_save": "bool",
	"auto_save_interval_min": "int",
	"backup_count": "int",
	"load_ui_layout": "bool",
}

const DEFAULT_SETTINGS: Dictionary = {
	"schema_version": 1,
	"ui_scale": 1.0,
	"language": 0,
	"show_tooltips": true,
	"respect_safe_area": true,
	"theme_preset": 0,
	"accent_color": "#4772B3",
	"anti_aliasing": 1,
	"show_grid": true,
	"show_axes": true,
	"emulate_3_button_mouse": true,
	"drag_threshold_px": 8,
	"double_tap_ms": 300,
	"orbit_method": 0,
	"orbit_sensitivity": 1.0,
	"zoom_to_pointer": true,
	"invert_zoom": false,
	"keymap_preset": "Blender",
	"undo_steps": 64,
	"memory_limit_mb": 1024,
	"target_fps": 1,
	"auto_save": true,
	"auto_save_interval_min": 2,
	"backup_count": 2,
	"load_ui_layout": true,
}

const VALID_KEYMAP_PRESETS: Array[String] = ["Blender", "Industry", "MobileTouch"]

var document: SceneDocument = null
var selected_object_ids: Array[String] = []
var active_object_id: String = ""

var active_workspace: String = "Layout"
var interaction_mode: int = 0
var active_tool: String = "select"
var transform_orientation: int = 0
var pivot_point: int = 0
var snap_enabled: bool = false
var snap_target: int = 0
var proportional_enabled: bool = false
var proportional_falloff: int = 0
var xray_enabled: bool = false

var shading_mode: int = 1
var shading_options: Dictionary = {0: true, 1: false, 2: true, 3: false}
var gizmos_enabled: bool = true
var gizmo_options: Dictionary = {0: true, 1: false, 2: false, 3: false}
var overlays_enabled: bool = true
var overlay_options: Dictionary = {0: true, 1: true, 2: false, 3: false, 4: false}

var panels: Dictionary = {
	"timeline": false,
	"outliner": false,
	"properties": false,
	"status_bar": false,
	"toolbar": false,
	"sidebar": false,
	"nav_gizmo": true,
}

var adjust_last_op_visible: bool = false
var adjust_last_op_collapsed: bool = false
var properties_tab: int = 7
var properties_pinned: bool = false

var current_frame: int = 1
var is_playing: bool = false
var auto_keying: bool = false
var safe_area_margins: Vector4 = Vector4.ZERO

var _settings: Dictionary = {}


func _ready() -> void:
	_settings = DEFAULT_SETTINGS.duplicate(true)
	document = SceneDocument.new()
	document.init_default_scene("General")
	if document.objects.has("obj_cube"):
		selected_object_ids = ["obj_cube"]
		active_object_id = "obj_cube"
	current_frame = document.start_frame
	apply_engine_target_fps()


func set_document(new_doc: SceneDocument) -> void:
	if new_doc == null:
		return
	document = new_doc
	is_playing = false
	current_frame = document.start_frame
	var initial_id: String = ""
	if document.objects.has("obj_cube"):
		initial_id = "obj_cube"
	elif document.objects.has("obj_sphere"):
		initial_id = "obj_sphere"
	elif document.objects.has("obj_plane"):
		initial_id = "obj_plane"
	else:
		var all_objs: Array[SceneDocument.SceneObjectRecord] = document.get_all_objects()
		if not all_objs.is_empty():
			initial_id = all_objs[0].object_id
	selected_object_ids.clear()
	if not initial_id.is_empty():
		selected_object_ids.append(initial_id)
	active_object_id = initial_id
	if EventBus != null:
		EventBus.document_loaded.emit(document)
		EventBus.scene_list_changed.emit()
		EventBus.view_layer_list_changed.emit()
		EventBus.world_environment_changed.emit(
			document.world_background_color,
			document.world_background_strength
		)
		EventBus.timeline_range_changed.emit(document.start_frame, document.end_frame)
		EventBus.timeline_frame_changed.emit(current_frame)
		EventBus.timeline_playback_changed.emit(is_playing)
		EventBus.document_dirty_changed.emit(document.is_dirty)
		EventBus.selection_changed.emit(_copy_string_array(selected_object_ids), active_object_id)


func mark_document_dirty(dirty: bool = true) -> void:
	if document == null or document.is_dirty == dirty:
		return
	document.mark_dirty(dirty)
	if EventBus != null:
		EventBus.document_dirty_changed.emit(dirty)


func get_active_object() -> SceneDocument.SceneObjectRecord:
	if document == null or active_object_id.is_empty():
		return null
	return document.get_object(active_object_id)


func get_selected_ids_copy() -> Array[String]:
	return _copy_string_array(selected_object_ids)


func set_selection(ids: Array[String], next_active_id: String = "", allow_unselectable: bool = false) -> void:
	if document == null:
		return
	var clean_ids: Array[String] = []
	for raw_id: String in ids:
		if raw_id.is_empty() or clean_ids.has(raw_id):
			continue
		var rec: SceneDocument.SceneObjectRecord = document.get_object(raw_id)
		if rec == null:
			continue
		if not allow_unselectable and not rec.selectable:
			continue
		clean_ids.append(raw_id)
	var resolved_active: String = next_active_id
	if resolved_active.is_empty() or not clean_ids.has(resolved_active):
		resolved_active = clean_ids[clean_ids.size() - 1] if not clean_ids.is_empty() else ""
	if resolved_active == active_object_id and _arrays_equal(clean_ids, selected_object_ids):
		return
	selected_object_ids = clean_ids
	active_object_id = resolved_active
	if EventBus != null:
		EventBus.selection_changed.emit(_copy_string_array(selected_object_ids), active_object_id)


func select_single(object_id: String, allow_unselectable: bool = false) -> void:
	if object_id.is_empty():
		clear_selection()
		return
	var single: Array[String] = [object_id]
	set_selection(single, object_id, allow_unselectable)


func toggle_selection(object_id: String, allow_unselectable: bool = false) -> void:
	var next_ids: Array[String] = _copy_string_array(selected_object_ids)
	if next_ids.has(object_id):
		next_ids.erase(object_id)
		var next_active: String = active_object_id
		if next_active == object_id:
			next_active = next_ids[next_ids.size() - 1] if not next_ids.is_empty() else ""
		set_selection(next_ids, next_active, allow_unselectable)
	else:
		next_ids.append(object_id)
		set_selection(next_ids, object_id, allow_unselectable)


func clear_selection() -> void:
	var empty: Array[String] = []
	set_selection(empty, "", true)


func select_all() -> void:
	if document == null:
		return
	var next_ids: Array[String] = []
	for rec: SceneDocument.SceneObjectRecord in document.get_all_objects():
		if not rec.hide_viewport and not rec.disable_viewport and rec.selectable:
			next_ids.append(rec.object_id)
	var next_active: String = active_object_id if next_ids.has(active_object_id) else ""
	set_selection(next_ids, next_active, false)


func invert_selection() -> void:
	if document == null:
		return
	var next_ids: Array[String] = []
	for rec: SceneDocument.SceneObjectRecord in document.get_all_objects():
		if not rec.hide_viewport and not rec.disable_viewport and rec.selectable:
			if not selected_object_ids.has(rec.object_id):
				next_ids.append(rec.object_id)
	set_selection(next_ids, "", false)


func set_workspace(ws_name: String) -> void:
	if ws_name.is_empty() or active_workspace == ws_name:
		return
	active_workspace = ws_name
	if EventBus != null:
		EventBus.workspace_changed.emit(active_workspace)


func set_interaction_mode(mode_idx: int) -> void:
	var clamped: int = clampi(mode_idx, 0, 5)
	if interaction_mode == clamped:
		return
	interaction_mode = clamped
	if EventBus != null:
		EventBus.interaction_mode_changed.emit(interaction_mode)


func set_active_tool(tool_id: String) -> void:
	if tool_id.is_empty() or active_tool == tool_id:
		return
	active_tool = tool_id
	if EventBus != null:
		EventBus.active_tool_changed.emit(active_tool)


func set_transform_orientation(orientation_idx: int) -> void:
	if transform_orientation == orientation_idx:
		return
	transform_orientation = orientation_idx
	if EventBus != null:
		EventBus.transform_orientation_changed.emit(transform_orientation)


func set_pivot_point(pivot_idx: int) -> void:
	if pivot_point == pivot_idx:
		return
	pivot_point = pivot_idx
	if EventBus != null:
		EventBus.pivot_point_changed.emit(pivot_point)


func set_snap_enabled(enabled: bool) -> void:
	if snap_enabled == enabled:
		return
	snap_enabled = enabled
	if EventBus != null:
		EventBus.snap_changed.emit(snap_enabled, snap_target)


func set_snap_target(target_idx: int) -> void:
	if snap_target == target_idx:
		return
	snap_target = target_idx
	if EventBus != null:
		EventBus.snap_changed.emit(snap_enabled, snap_target)


func set_proportional_enabled(enabled: bool) -> void:
	if proportional_enabled == enabled:
		return
	proportional_enabled = enabled
	if EventBus != null:
		EventBus.proportional_changed.emit(proportional_enabled, proportional_falloff)


func set_proportional_falloff(falloff_idx: int) -> void:
	if proportional_falloff == falloff_idx:
		return
	proportional_falloff = falloff_idx
	if EventBus != null:
		EventBus.proportional_changed.emit(proportional_enabled, proportional_falloff)


func set_xray_enabled(enabled: bool) -> void:
	if xray_enabled == enabled:
		return
	xray_enabled = enabled
	if EventBus != null:
		EventBus.xray_changed.emit(xray_enabled)


func set_shading_mode(mode_idx: int) -> void:
	var clamped: int = clampi(mode_idx, 0, 3)
	if shading_mode == clamped:
		return
	shading_mode = clamped
	if EventBus != null:
		EventBus.shading_mode_changed.emit(shading_mode)


func set_shading_option(option_id: int, enabled: bool) -> void:
	if bool(shading_options.get(option_id, false)) == enabled:
		return
	shading_options[option_id] = enabled
	if EventBus != null:
		EventBus.shading_option_changed.emit(option_id, enabled)


func set_gizmos_enabled(enabled: bool) -> void:
	if gizmos_enabled == enabled:
		return
	gizmos_enabled = enabled
	if EventBus != null:
		EventBus.gizmos_changed.emit(gizmos_enabled)


func set_gizmo_option(option_id: int, enabled: bool) -> void:
	if bool(gizmo_options.get(option_id, false)) == enabled:
		return
	gizmo_options[option_id] = enabled
	if EventBus != null:
		EventBus.gizmo_option_changed.emit(option_id, enabled)


func set_overlays_enabled(enabled: bool) -> void:
	if overlays_enabled == enabled:
		return
	overlays_enabled = enabled
	if EventBus != null:
		EventBus.overlays_changed.emit(overlays_enabled)


func set_overlay_option(option_id: int, enabled: bool) -> void:
	if bool(overlay_options.get(option_id, false)) == enabled:
		return
	overlay_options[option_id] = enabled
	if EventBus != null:
		EventBus.overlay_option_changed.emit(option_id, enabled)


func is_panel_visible(panel_id: String) -> bool:
	return bool(panels.get(panel_id, false))


func set_panel_visible(panel_id: String, is_vis: bool) -> void:
	if panels.has(panel_id) and bool(panels[panel_id]) == is_vis:
		return
	panels[panel_id] = is_vis
	if EventBus != null:
		EventBus.panel_visibility_changed.emit(panel_id, is_vis)


func set_adjust_last_op_state(is_vis: bool, is_collapsed: bool) -> void:
	if adjust_last_op_visible == is_vis and adjust_last_op_collapsed == is_collapsed:
		return
	adjust_last_op_visible = is_vis
	adjust_last_op_collapsed = is_collapsed
	if EventBus != null:
		EventBus.adjust_last_op_state_changed.emit(adjust_last_op_visible, adjust_last_op_collapsed)


func set_properties_tab(tab_idx: int) -> void:
	var clamped: int = clampi(tab_idx, 0, 14)
	if properties_tab == clamped:
		return
	properties_tab = clamped
	if EventBus != null:
		EventBus.properties_tab_changed.emit(properties_tab)


func set_properties_pinned(pinned: bool) -> void:
	if properties_pinned == pinned:
		return
	properties_pinned = pinned
	if EventBus != null:
		EventBus.properties_pin_changed.emit(properties_pinned)


func set_current_frame(frame: int) -> void:
	var min_f: int = document.start_frame if document != null else 1
	var max_f: int = document.end_frame if document != null else 250
	var clamped: int = clampi(frame, min_f, max_f)
	if current_frame == clamped:
		return
	current_frame = clamped
	if EventBus != null:
		EventBus.timeline_frame_changed.emit(current_frame)


func set_frame_range(start_f: int, end_f: int) -> void:
	if document == null:
		return
	var valid_start: int = maxi(0, start_f)
	var valid_end: int = maxi(valid_start + 1, end_f)
	if document.start_frame == valid_start and document.end_frame == valid_end:
		return
	document.start_frame = valid_start
	document.end_frame = valid_end
	mark_document_dirty(true)
	if EventBus != null:
		EventBus.timeline_range_changed.emit(valid_start, valid_end)
	set_current_frame(current_frame)


func set_is_playing(playing: bool) -> void:
	if is_playing == playing:
		return
	is_playing = playing
	if EventBus != null:
		EventBus.timeline_playback_changed.emit(is_playing)


func set_auto_keying(enabled: bool) -> void:
	if auto_keying == enabled:
		return
	auto_keying = enabled
	if EventBus != null:
		EventBus.timeline_autokey_changed.emit(auto_keying)


func set_safe_area_margins(margins: Vector4) -> void:
	if safe_area_margins.is_equal_approx(margins):
		return
	safe_area_margins = margins
	if EventBus != null:
		EventBus.safe_area_changed.emit(safe_area_margins)


func set_world_environment(bg_color: Color, strength: float) -> void:
	if document == null:
		return
	var clamped_strength: float = clampf(strength, 0.0, 10.0)
	if document.world_background_color.is_equal_approx(bg_color) and is_equal_approx(document.world_background_strength, clamped_strength):
		return
	document.world_background_color = bg_color
	document.world_background_strength = clamped_strength
	mark_document_dirty(true)
	if EventBus != null:
		EventBus.world_environment_changed.emit(bg_color, clamped_strength)


func get_setting(key: String, default_value: Variant = null) -> Variant:
	if _settings.has(key):
		return _settings[key]
	if DEFAULT_SETTINGS.has(key):
		return DEFAULT_SETTINGS[key]
	return default_value


func get_all_settings() -> Dictionary:
	return _settings.duplicate(true)


func set_setting(key: String, raw_value: Variant, emit_signals: bool = true) -> void:
	if not DEFAULT_SETTINGS.has(key):
		return
	var typed_val: Variant = coerce_setting_value(key, raw_value)
	if _settings.has(key) and _settings[key] == typed_val:
		return
	_settings[key] = typed_val
	_apply_setting_side_effects(key, typed_val, emit_signals)
	if emit_signals and EventBus != null:
		EventBus.setting_changed.emit(key, typed_val)


func apply_settings_bulk(values: Dictionary, emit_reload: bool = true) -> void:
	for raw_key: Variant in values.keys():
		var key: String = str(raw_key)
		if DEFAULT_SETTINGS.has(key):
			var typed_val: Variant = coerce_setting_value(key, values[raw_key])
			_settings[key] = typed_val
			_apply_setting_side_effects(key, typed_val, false)
	apply_engine_target_fps()
	if emit_reload and EventBus != null:
		EventBus.settings_reloaded.emit()
		EventBus.theme_changed.emit(get_theme_preset_index(), get_accent_color())
		EventBus.keymap_changed.emit(str(get_setting("keymap_preset", "Blender")))
		EventBus.overlay_option_changed.emit(0, bool(overlay_options.get(0, true)))
		EventBus.overlay_option_changed.emit(1, bool(overlay_options.get(1, true)))
		EventBus.setting_changed.emit("undo_steps", int(get_setting("undo_steps", 64)))


func get_theme_preset_index() -> int:
	return clampi(int(get_setting("theme_preset", 0)), 0, 2)


func get_accent_color() -> Color:
	var hex_str: String = str(get_setting("accent_color", "#4772B3"))
	return Color.from_string(hex_str, Color(0.278431, 0.447059, 0.701961, 1.0))


func apply_engine_target_fps() -> void:
	var mode: int = int(get_setting("target_fps", 1))
	match mode:
		0:
			Engine.max_fps = 30
		1:
			Engine.max_fps = 60
		_:
			Engine.max_fps = 0


static func coerce_setting_value(key: String, raw: Variant) -> Variant:
	var type_name: String = str(SETTING_TYPES.get(key, "string"))
	match type_name:
		"int":
			var iv: int = int(raw)
			if raw is String:
				iv = (raw as String).to_int()
			return _clamp_int_setting(key, iv)
		"float":
			var fv: float = float(raw)
			if raw is String:
				fv = (raw as String).to_float()
			return _clamp_float_setting(key, fv)
		"bool":
			if raw is bool:
				return raw
			if raw is int or raw is float:
				return float(raw) != 0.0
			var sv: String = str(raw).strip_edges().to_lower()
			return sv in ["true", "1", "yes", "on"]
		_:
			var text: String = str(raw).strip_edges()
			if key == "accent_color":
				if not text.begins_with("#"):
					text = "#" + text
				if not Color.html_is_valid(text):
					return "#4772B3"
				return "#" + Color.from_string(text, Color(0.278431, 0.447059, 0.701961, 1.0)).to_html(false).to_upper()
			if key == "keymap_preset" and not VALID_KEYMAP_PRESETS.has(text):
				return "Blender"
			return text


static func _clamp_int_setting(key: String, value: int) -> int:
	match key:
		"language":
			return clampi(value, 0, 1)
		"theme_preset", "anti_aliasing", "target_fps":
			return clampi(value, 0, 2)
		"orbit_method":
			return clampi(value, 0, 1)
		"drag_threshold_px":
			return clampi(value, 4, 32)
		"double_tap_ms":
			return clampi(value, 150, 600)
		"undo_steps":
			return clampi(value, 16, 256)
		"memory_limit_mb":
			return clampi(value, 256, 8192)
		"auto_save_interval_min":
			return clampi(value, 1, 30)
		"backup_count":
			return clampi(value, 0, 10)
		_:
			return value


static func _clamp_float_setting(key: String, value: float) -> float:
	match key:
		"ui_scale":
			return clampf(value, 0.75, 2.0)
		"orbit_sensitivity":
			return clampf(value, 0.1, 3.0)
		_:
			return value


func _apply_setting_side_effects(key: String, typed_val: Variant, emit_signals: bool) -> void:
	match key:
		"target_fps":
			apply_engine_target_fps()
		"show_grid":
			var grid_on: bool = bool(typed_val)
			overlay_options[0] = grid_on
			if emit_signals and EventBus != null:
				EventBus.overlay_option_changed.emit(0, grid_on)
		"show_axes":
			var axes_on: bool = bool(typed_val)
			overlay_options[1] = axes_on
			if emit_signals and EventBus != null:
				EventBus.overlay_option_changed.emit(1, axes_on)
		"theme_preset", "accent_color":
			if emit_signals and EventBus != null:
				EventBus.theme_changed.emit(get_theme_preset_index(), get_accent_color())
		"keymap_preset":
			if emit_signals and EventBus != null:
				EventBus.keymap_changed.emit(str(typed_val))


func _copy_string_array(source: Array[String]) -> Array[String]:
	var copy: Array[String] = []
	copy.assign(source)
	return copy


func _arrays_equal(a: Array[String], b: Array[String]) -> bool:
	if a.size() != b.size():
		return false
	for i: int in range(a.size()):
		if a[i] != b[i]:
			return false
	return true
```

### `res://src/core/theme_builder.gd` [lines 1-442 of 442 | sha256: 6487c8af8871]
```gdscript
class_name ThemeBuilder
extends RefCounted

# Xay dung Godot Theme tu res://data/tokens/design_tokens.json (3 palette, header 4,2,4,2, scrollbar 8dp).

const TOKENS_PATH: String = "res://data/tokens/design_tokens.json"
const PALETTE_KEYS: Array[String] = ["blender_dark", "blender_light", "high_contrast"]

static var _cached_tokens: Dictionary = {}


static func load_tokens(force_reload: bool = false) -> Dictionary:
	if not force_reload and not _cached_tokens.is_empty():
		return _cached_tokens
	if FileAccess.file_exists(TOKENS_PATH):
		var file: FileAccess = FileAccess.open(TOKENS_PATH, FileAccess.READ)
		if file != null:
			var text: String = file.get_as_text()
			file = null
			var parser: JSON = JSON.new()
			if parser.parse(text) == OK and parser.data is Dictionary:
				_cached_tokens = parser.data as Dictionary
				return _cached_tokens
	_cached_tokens = _fallback_tokens()
	return _cached_tokens


static func get_palette(preset_index: int = 0) -> Dictionary:
	var tokens: Dictionary = load_tokens()
	var palettes: Dictionary = tokens.get("palettes", {}) as Dictionary
	var key: String = PALETTE_KEYS[clampi(preset_index, 0, PALETTE_KEYS.size() - 1)]
	if palettes.has(key) and palettes[key] is Dictionary:
		return (palettes[key] as Dictionary).duplicate(true)
	return (_fallback_tokens().get("palettes", {}) as Dictionary).get("blender_dark", {}) as Dictionary


static func get_semantic_color(key: String, fallback: Color = Color.WHITE) -> Color:
	var tokens: Dictionary = load_tokens()
	var semantic: Dictionary = tokens.get("semantic", {}) as Dictionary
	return _hex(semantic, key, fallback)


static func get_metric(key: String, fallback: float = 0.0) -> float:
	var tokens: Dictionary = load_tokens()
	var metrics: Dictionary = tokens.get("metrics", {}) as Dictionary
	return float(metrics.get(key, fallback))


static func build_theme(preset_index: int = 0, accent_override: Color = Color(0.0, 0.0, 0.0, 0.0)) -> Theme:
	var tokens: Dictionary = load_tokens()
	var metrics: Dictionary = tokens.get("metrics", {}) as Dictionary
	var font_sizes: Dictionary = tokens.get("font_sizes", {}) as Dictionary
	var pal: Dictionary = get_palette(preset_index)

	var bg_dark_bar: Color = _hex(pal, "bg_dark_bar", Color("#1D1D1D"))
	var bg_panel: Color = _hex(pal, "bg_panel", Color("#282828"))
	var bg_card: Color = _hex(pal, "bg_card", Color("#303030"))
	var bg_input: Color = _hex(pal, "bg_input", Color("#222222"))
	var bg_viewport: Color = _hex(pal, "bg_viewport", Color("#3D3D3D"))
	var bg_hover: Color = _hex(pal, "bg_hover", Color("#3F3F3F"))
	var bg_pressed: Color = _hex(pal, "bg_pressed", Color("#3A5F99"))
	var bg_disabled: Color = _hex(pal, "bg_disabled", Color("#242424"))
	var border: Color = _hex(pal, "border", Color("#3F3F3F"))
	var border_strong: Color = _hex(pal, "border_strong", Color("#545454"))
	var accent: Color = _hex(pal, "accent", Color("#4772B3"))
	var accent_hover: Color = _hex(pal, "accent_hover", Color("#5682C4"))
	var accent_pressed: Color = _hex(pal, "accent_pressed", Color("#395E96"))
	var text_primary: Color = _hex(pal, "text_primary", Color("#E6E6E6"))
	var text_secondary: Color = _hex(pal, "text_secondary", Color("#A6A6A6"))
	var text_disabled: Color = _hex(pal, "text_disabled", Color("#6E6E6E"))
	var scroll_track: Color = _hex(pal, "scrollbar_track", Color("#1F1F1F"))
	var scroll_grabber: Color = _hex(pal, "scrollbar_grabber", Color("#555555"))
	var scroll_grabber_hover: Color = _hex(pal, "scrollbar_grabber_hover", Color("#6D6D6D"))
	var shadow_col: Color = _hex(pal, "shadow", Color(0.0, 0.0, 0.0, 0.5))

	if accent_override.a > 0.0:
		accent = accent_override
		accent_hover = accent_override.lightened(0.14)
		accent_pressed = accent_override.darkened(0.16)
		bg_pressed = accent_pressed

	var radius_sm: int = int(metrics.get("corner_radius_sm", 4))
	var radius_md: int = int(metrics.get("corner_radius_md", 6))
	var border_w: int = int(metrics.get("border_width_px", 1))
	var split_sep: int = int(metrics.get("split_separation_dp", 6))
	var scrollbar_size: float = float(metrics.get("scrollbar_size_dp", 8.0))
	var header_margin: Vector4 = _margin_vec(metrics, "header_content_margin", Vector4(4.0, 2.0, 4.0, 2.0))
	var card_margin: Vector4 = _margin_vec(metrics, "card_padding", Vector4(10.0, 8.0, 10.0, 8.0))
	var btn_margin: Vector4 = _margin_vec(metrics, "button_padding", Vector4(8.0, 4.0, 8.0, 4.0))

	var body_size: int = int(font_sizes.get("body", 13))
	var small_size: int = int(font_sizes.get("small", 12))
	var caption_size: int = int(font_sizes.get("caption", 11))
	var subtitle_size: int = int(font_sizes.get("subtitle", 15))
	var title_size: int = int(font_sizes.get("title", 18))

	var theme: Theme = Theme.new()
	theme.default_font_size = body_size

	# Panels & Variations
	var panel_base: StyleBoxFlat = _make_box(bg_panel, border, border_w, 0, Vector4.ZERO)
	theme.set_stylebox("panel", "Panel", panel_base)
	theme.set_stylebox("panel", "PanelContainer", panel_base)

	var header_box: StyleBoxFlat = _make_box(bg_dark_bar, border, 0, 0, header_margin)
	header_box.border_width_bottom = border_w
	theme.set_type_variation("TopBarPanel", "PanelContainer")
	theme.set_stylebox("panel", "TopBarPanel", header_box)
	theme.set_type_variation("HeaderPanel", "PanelContainer")
	theme.set_stylebox("panel", "HeaderPanel", header_box)

	var card_box: StyleBoxFlat = _make_box(bg_card, border_strong, border_w, radius_md, card_margin)
	card_box.shadow_color = shadow_col
	card_box.shadow_size = 6
	theme.set_type_variation("CardPanel", "PanelContainer")
	theme.set_stylebox("panel", "CardPanel", card_box)

	var tooltip_box: StyleBoxFlat = _make_box(bg_dark_bar, border_strong, border_w, radius_md, Vector4.ZERO)
	tooltip_box.shadow_color = shadow_col
	tooltip_box.shadow_size = 6
	theme.set_type_variation("TooltipPanel", "PanelContainer")
	theme.set_stylebox("panel", "TooltipPanel", tooltip_box)

	var drawer_box: StyleBoxFlat = _make_box(Color(bg_panel.r, bg_panel.g, bg_panel.b, 0.94), border_strong, border_w, radius_md, Vector4(6.0, 6.0, 6.0, 6.0))
	drawer_box.shadow_color = shadow_col
	drawer_box.shadow_size = 4
	theme.set_type_variation("DrawerPanel", "PanelContainer")
	theme.set_stylebox("panel", "DrawerPanel", drawer_box)

	var banner_box: StyleBoxFlat = _make_box(bg_viewport, border, border_w, radius_sm, Vector4(12.0, 10.0, 12.0, 10.0))
	theme.set_type_variation("BannerPanel", "PanelContainer")
	theme.set_stylebox("panel", "BannerPanel", banner_box)

	var badge_box: StyleBoxFlat = _make_box(Color(bg_dark_bar.r, bg_dark_bar.g, bg_dark_bar.b, 0.88), border, border_w, radius_sm, Vector4(6.0, 4.0, 6.0, 4.0))
	theme.set_type_variation("OverlayBadgePanel", "PanelContainer")
	theme.set_stylebox("panel", "OverlayBadgePanel", badge_box)

	# Labels & Typography
	theme.set_color("font_color", "Label", text_primary)
	theme.set_font_size("font_size", "Label", body_size)

	theme.set_type_variation("TitleLabel", "Label")
	theme.set_font_size("font_size", "TitleLabel", title_size)
	theme.set_color("font_color", "TitleLabel", text_primary)

	theme.set_type_variation("SubtitleLabel", "Label")
	theme.set_font_size("font_size", "SubtitleLabel", subtitle_size)
	theme.set_color("font_color", "SubtitleLabel", text_primary)

	theme.set_type_variation("SmallLabel", "Label")
	theme.set_font_size("font_size", "SmallLabel", small_size)
	theme.set_color("font_color", "SmallLabel", text_secondary)

	theme.set_type_variation("CaptionLabel", "Label")
	theme.set_font_size("font_size", "CaptionLabel", caption_size)
	theme.set_color("font_color", "CaptionLabel", text_secondary)

	# Buttons (Button, MenuButton, OptionButton)
	var btn_normal: StyleBoxFlat = _make_box(bg_card, border, border_w, radius_sm, btn_margin)
	var btn_hover: StyleBoxFlat = _make_box(bg_hover, border_strong, border_w, radius_sm, btn_margin)
	var btn_pressed: StyleBoxFlat = _make_box(bg_pressed, accent_hover, border_w, radius_sm, btn_margin)
	var btn_disabled: StyleBoxFlat = _make_box(bg_disabled, border, border_w, radius_sm, btn_margin)
	var btn_focus: StyleBoxFlat = _make_box(Color(0.0, 0.0, 0.0, 0.0), accent, border_w, radius_sm, btn_margin)
	var on_accent_text: Color = Color.WHITE if accent.get_luminance() < 0.65 else Color("#111111")

	for btn_type: String in ["Button", "MenuButton", "OptionButton"]:
		theme.set_stylebox("normal", btn_type, btn_normal)
		theme.set_stylebox("hover", btn_type, btn_hover)
		theme.set_stylebox("pressed", btn_type, btn_pressed)
		theme.set_stylebox("hover_pressed", btn_type, btn_pressed)
		theme.set_stylebox("disabled", btn_type, btn_disabled)
		theme.set_stylebox("focus", btn_type, btn_focus)
		theme.set_color("font_color", btn_type, text_primary)
		theme.set_color("font_hover_color", btn_type, text_primary)
		theme.set_color("font_pressed_color", btn_type, on_accent_text)
		theme.set_color("font_hover_pressed_color", btn_type, on_accent_text)
		theme.set_color("font_focus_color", btn_type, text_primary)
		theme.set_color("font_disabled_color", btn_type, text_disabled)
		theme.set_font_size("font_size", btn_type, body_size)

	# AccentButton variation
	theme.set_type_variation("AccentButton", "Button")
	theme.set_stylebox("normal", "AccentButton", _make_box(accent, accent_hover, border_w, radius_sm, btn_margin))
	theme.set_stylebox("hover", "AccentButton", _make_box(accent_hover, accent_hover, border_w, radius_sm, btn_margin))
	theme.set_stylebox("pressed", "AccentButton", _make_box(accent_pressed, accent, border_w, radius_sm, btn_margin))
	theme.set_color("font_color", "AccentButton", on_accent_text)
	theme.set_color("font_hover_color", "AccentButton", on_accent_text)
	theme.set_color("font_pressed_color", "AccentButton", on_accent_text)

	# FlatButton & ToolButton variations
	var flat_normal: StyleBoxFlat = _make_box(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, btn_margin)
	theme.set_type_variation("FlatButton", "Button")
	theme.set_stylebox("normal", "FlatButton", flat_normal)
	theme.set_stylebox("hover", "FlatButton", _make_box(bg_hover, border, border_w, radius_sm, btn_margin))
	theme.set_stylebox("pressed", "FlatButton", _make_box(accent, accent_hover, border_w, radius_sm, btn_margin))

	theme.set_type_variation("ToolButton", "Button")
	theme.set_stylebox("normal", "ToolButton", _make_box(Color(bg_card.r, bg_card.g, bg_card.b, 0.85), border, border_w, radius_sm, Vector4(4.0, 4.0, 4.0, 4.0)))
	theme.set_stylebox("hover", "ToolButton", _make_box(bg_hover, border_strong, border_w, radius_sm, Vector4(4.0, 4.0, 4.0, 4.0)))
	theme.set_stylebox("pressed", "ToolButton", _make_box(accent, accent_hover, border_w, radius_sm, Vector4(4.0, 4.0, 4.0, 4.0)))
	theme.set_font_size("font_size", "ToolButton", small_size)

	# PopupMenu
	var popup_panel: StyleBoxFlat = _make_box(bg_card, border_strong, border_w, radius_sm, Vector4(4.0, 4.0, 4.0, 4.0))
	popup_panel.shadow_color = shadow_col
	popup_panel.shadow_size = 6
	var popup_hover: StyleBoxFlat = _make_box(accent, accent, 0, radius_sm, Vector4(6.0, 4.0, 6.0, 4.0))
	theme.set_stylebox("panel", "PopupMenu", popup_panel)
	theme.set_stylebox("hover", "PopupMenu", popup_hover)
	theme.set_stylebox("separator", "PopupMenu", _make_line(border, 1, false))
	theme.set_color("font_color", "PopupMenu", text_primary)
	theme.set_color("font_hover_color", "PopupMenu", on_accent_text)
	theme.set_color("font_disabled_color", "PopupMenu", text_disabled)
	theme.set_color("font_separator_color", "PopupMenu", text_secondary)
	theme.set_constant("v_separation", "PopupMenu", 8)
	theme.set_constant("item_start_padding", "PopupMenu", 8)
	theme.set_constant("item_end_padding", "PopupMenu", 8)

	# LineEdit & Inputs
	var input_normal: StyleBoxFlat = _make_box(bg_input, border, border_w, radius_sm, Vector4(8.0, 4.0, 8.0, 4.0))
	var input_focus: StyleBoxFlat = _make_box(bg_input, accent, border_w, radius_sm, Vector4(8.0, 4.0, 8.0, 4.0))
	var input_ro: StyleBoxFlat = _make_box(bg_disabled, border, border_w, radius_sm, Vector4(8.0, 4.0, 8.0, 4.0))
	theme.set_stylebox("normal", "LineEdit", input_normal)
	theme.set_stylebox("focus", "LineEdit", input_focus)
	theme.set_stylebox("read_only", "LineEdit", input_ro)
	theme.set_color("font_color", "LineEdit", text_primary)
	theme.set_color("font_placeholder_color", "LineEdit", text_secondary)
	theme.set_color("font_uneditable_color", "LineEdit", text_disabled)
	theme.set_color("caret_color", "LineEdit", accent_hover)
	theme.set_color("selection_color", "LineEdit", Color(accent.r, accent.g, accent.b, 0.45))

	# CheckBox / CheckButton
	for chk_type: String in ["CheckBox", "CheckButton"]:
		theme.set_stylebox("normal", chk_type, flat_normal)
		theme.set_stylebox("hover", chk_type, _make_box(bg_hover, Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, btn_margin))
		theme.set_stylebox("pressed", chk_type, flat_normal)
		theme.set_stylebox("hover_pressed", chk_type, _make_box(bg_hover, Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, btn_margin))
		theme.set_stylebox("focus", chk_type, btn_focus)
		theme.set_color("font_color", chk_type, text_primary)
		theme.set_color("font_hover_color", chk_type, text_primary)
		theme.set_color("font_pressed_color", chk_type, text_primary)
		theme.set_color("font_disabled_color", chk_type, text_disabled)

	# Sliders
	var h_track: StyleBoxFlat = _make_box(bg_input, border, border_w, 3, Vector4(0.0, 3.0, 0.0, 3.0))
	var h_fill: StyleBoxFlat = _make_box(accent, accent, 0, 3, Vector4(0.0, 3.0, 0.0, 3.0))
	var h_fill_hi: StyleBoxFlat = _make_box(accent_hover, accent_hover, 0, 3, Vector4(0.0, 3.0, 0.0, 3.0))
	theme.set_stylebox("slider", "HSlider", h_track)
	theme.set_stylebox("grabber_area", "HSlider", h_fill)
	theme.set_stylebox("grabber_area_highlight", "HSlider", h_fill_hi)

	var v_track: StyleBoxFlat = _make_box(bg_input, border, border_w, 3, Vector4(3.0, 0.0, 3.0, 0.0))
	theme.set_stylebox("slider", "VSlider", v_track)
	theme.set_stylebox("grabber_area", "VSlider", h_fill)
	theme.set_stylebox("grabber_area_highlight", "VSlider", h_fill_hi)

	# Tree & ItemList
	var list_panel: StyleBoxFlat = _make_box(bg_input, border, border_w, radius_sm, Vector4(4.0, 4.0, 4.0, 4.0))
	var list_sel: StyleBoxFlat = _make_box(accent, accent, 0, radius_sm, Vector4(4.0, 2.0, 4.0, 2.0))
	var list_sel_focus: StyleBoxFlat = _make_box(accent_hover, accent_hover, 0, radius_sm, Vector4(4.0, 2.0, 4.0, 2.0))
	var list_hover: StyleBoxFlat = _make_box(bg_hover, Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, Vector4(4.0, 2.0, 4.0, 2.0))

	theme.set_stylebox("panel", "Tree", list_panel)
	theme.set_stylebox("focus", "Tree", btn_focus)
	theme.set_stylebox("selected", "Tree", list_sel)
	theme.set_stylebox("selected_focus", "Tree", list_sel_focus)
	theme.set_stylebox("hovered", "Tree", list_hover)
	theme.set_color("font_color", "Tree", text_primary)
	theme.set_color("font_selected_color", "Tree", on_accent_text)
	theme.set_color("guide_color", "Tree", border)
	theme.set_color("relationship_line_color", "Tree", border_strong)
	theme.set_constant("v_separation", "Tree", 6)
	theme.set_constant("draw_relationship_lines", "Tree", 1)

	theme.set_stylebox("panel", "ItemList", list_panel)
	theme.set_stylebox("focus", "ItemList", btn_focus)
	theme.set_stylebox("selected", "ItemList", list_sel)
	theme.set_stylebox("selected_focus", "ItemList", list_sel_focus)
	theme.set_stylebox("hovered", "ItemList", list_hover)
	theme.set_color("font_color", "ItemList", text_primary)
	theme.set_color("font_selected_color", "ItemList", on_accent_text)
	theme.set_constant("v_separation", "ItemList", 6)

	# TabContainer
	var tab_sel: StyleBoxFlat = _make_box(bg_card, accent, 0, radius_sm, btn_margin)
	tab_sel.border_width_top = 2
	var tab_unsel: StyleBoxFlat = _make_box(bg_dark_bar, border, border_w, radius_sm, btn_margin)
	var tab_hov: StyleBoxFlat = _make_box(bg_hover, border_strong, border_w, radius_sm, btn_margin)
	theme.set_stylebox("panel", "TabContainer", panel_base)
	theme.set_stylebox("tab_selected", "TabContainer", tab_sel)
	theme.set_stylebox("tab_unselected", "TabContainer", tab_unsel)
	theme.set_stylebox("tab_hovered", "TabContainer", tab_hov)
	theme.set_color("font_selected_color", "TabContainer", text_primary)
	theme.set_color("font_unselected_color", "TabContainer", text_secondary)

	# Touch ScrollBars (8dp)
	var half_sb: float = scrollbar_size * 0.5
	var sb_radius: int = int(half_sb)
	var v_track_box: StyleBoxFlat = _make_box(scroll_track, Color(0.0, 0.0, 0.0, 0.0), 0, sb_radius, Vector4(half_sb, 0.0, half_sb, 0.0))
	var v_grab_box: StyleBoxFlat = _make_box(scroll_grabber, Color(0.0, 0.0, 0.0, 0.0), 0, sb_radius, Vector4(half_sb, 0.0, half_sb, 0.0))
	var v_grab_hi: StyleBoxFlat = _make_box(scroll_grabber_hover, Color(0.0, 0.0, 0.0, 0.0), 0, sb_radius, Vector4(half_sb, 0.0, half_sb, 0.0))
	theme.set_stylebox("scroll", "VScrollBar", v_track_box)
	theme.set_stylebox("grabber", "VScrollBar", v_grab_box)
	theme.set_stylebox("grabber_highlight", "VScrollBar", v_grab_hi)
	theme.set_stylebox("grabber_pressed", "VScrollBar", v_grab_hi)

	var h_track_box: StyleBoxFlat = _make_box(scroll_track, Color(0.0, 0.0, 0.0, 0.0), 0, sb_radius, Vector4(0.0, half_sb, 0.0, half_sb))
	var h_grab_box: StyleBoxFlat = _make_box(scroll_grabber, Color(0.0, 0.0, 0.0, 0.0), 0, sb_radius, Vector4(0.0, half_sb, 0.0, half_sb))
	var h_grab_hi: StyleBoxFlat = _make_box(scroll_grabber_hover, Color(0.0, 0.0, 0.0, 0.0), 0, sb_radius, Vector4(0.0, half_sb, 0.0, half_sb))
	theme.set_stylebox("scroll", "HScrollBar", h_track_box)
	theme.set_stylebox("grabber", "HScrollBar", h_grab_box)
	theme.set_stylebox("grabber_highlight", "HScrollBar", h_grab_hi)
	theme.set_stylebox("grabber_pressed", "HScrollBar", h_grab_hi)

	# SplitContainer
	var split_bg: StyleBoxFlat = _make_box(bg_dark_bar, border, 0, 0, Vector4.ZERO)
	for sp_type: String in ["HSplitContainer", "VSplitContainer"]:
		theme.set_constant("separation", sp_type, split_sep)
		theme.set_constant("autohide", sp_type, 0)
		theme.set_stylebox("split_bar_background", sp_type, split_bg)

	# Separators
	theme.set_stylebox("separator", "HSeparator", _make_line(border, 1, false))
	theme.set_stylebox("separator", "VSeparator", _make_line(border, 1, true))

	# ProgressBar
	theme.set_stylebox("background", "ProgressBar", _make_box(bg_input, border, border_w, radius_sm, Vector4.ZERO))
	theme.set_stylebox("fill", "ProgressBar", _make_box(accent, accent, 0, radius_sm, Vector4.ZERO))
	theme.set_color("font_color", "ProgressBar", text_primary)

	# AcceptDialog & Window
	var dialog_panel: StyleBoxFlat = _make_box(bg_panel, border_strong, border_w, radius_md, card_margin)
	theme.set_stylebox("panel", "AcceptDialog", dialog_panel)
	theme.set_color("title_color", "Window", text_primary)
	theme.set_stylebox("embedded_border", "Window", _make_box(bg_dark_bar, border_strong, border_w, radius_md, Vector4.ZERO))

	return theme


static func _make_box(
	bg_color: Color,
	border_color: Color,
	border_width: int,
	corner_radius: int,
	margins: Vector4
) -> StyleBoxFlat:
	var box: StyleBoxFlat = StyleBoxFlat.new()
	box.bg_color = bg_color
	box.border_color = border_color
	box.set_border_width_all(border_width)
	box.set_corner_radius_all(corner_radius)
	box.content_margin_left = margins.x
	box.content_margin_top = margins.y
	box.content_margin_right = margins.z
	box.content_margin_bottom = margins.w
	box.anti_aliasing = true
	return box


static func _make_line(line_color: Color, thickness: int, vertical: bool) -> StyleBoxLine:
	var line: StyleBoxLine = StyleBoxLine.new()
	line.color = line_color
	line.thickness = thickness
	line.vertical = vertical
	return line


static func _hex(dict: Dictionary, key: String, fallback: Color) -> Color:
	if not dict.has(key):
		return fallback
	return Color.from_string(str(dict[key]), fallback)


static func _margin_vec(metrics: Dictionary, key: String, fallback: Vector4) -> Vector4:
	var raw: Variant = metrics.get(key, null)
	if raw is Dictionary:
		var d: Dictionary = raw as Dictionary
		return Vector4(
			float(d.get("left", fallback.x)),
			float(d.get("top", fallback.y)),
			float(d.get("right", fallback.z)),
			float(d.get("bottom", fallback.w))
		)
	return fallback


static func _fallback_tokens() -> Dictionary:
	return {
		"metrics": {
			"touch_target_min_dp": 44,
			"header_height_dp": 48,
			"header_content_margin": {"left": 4, "top": 2, "right": 4, "bottom": 2},
			"card_padding": {"left": 10, "top": 8, "right": 10, "bottom": 8},
			"button_padding": {"left": 8, "top": 4, "right": 8, "bottom": 4},
			"scrollbar_size_dp": 8,
			"split_separation_dp": 6,
			"corner_radius_sm": 4,
			"corner_radius_md": 6,
			"border_width_px": 1,
		},
		"font_sizes": {
			"title": 18,
			"subtitle": 15,
			"body": 13,
			"small": 12,
			"caption": 11,
		},
		"semantic": {
			"keyframe_gold": "#F5C542",
			"axis_x": "#E05252",
			"axis_y": "#78B84A",
			"axis_z": "#4A8FE0",
			"warning": "#E09F3E",
			"error": "#D9534F",
			"success": "#5CB85C",
		},
		"palettes": {
			"blender_dark": {
				"bg_dark_bar": "#1D1D1D",
				"bg_panel": "#282828",
				"bg_card": "#303030",
				"bg_input": "#222222",
				"bg_viewport": "#3D3D3D",
				"bg_hover": "#3F3F3F",
				"bg_pressed": "#3A5F99",
				"bg_disabled": "#242424",
				"border": "#3F3F3F",
				"border_strong": "#545454",
				"accent": "#4772B3",
				"accent_hover": "#5682C4",
				"accent_pressed": "#395E96",
				"text_primary": "#E6E6E6",
				"text_secondary": "#A6A6A6",
				"text_disabled": "#6E6E6E",
				"scrollbar_track": "#1F1F1F",
				"scrollbar_grabber": "#555555",
				"scrollbar_grabber_hover": "#6D6D6D",
				"modal_backdrop": "#00000099",
				"shadow": "#00000080",
			},
		},
	}
```

### `res://scenes/blender_ui.tscn` [lines 1-103 of 103 | sha256: 7696905dd36b]
```ini
[gd_scene format=3]

[ext_resource type="PackedScene" path="res://scenes/ui/top_bar.tscn" id="1_topbar"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/viewport.tscn" id="2_viewport"]
[ext_resource type="PackedScene" path="res://scenes/ui/timeline.tscn" id="3_timeline"]
[ext_resource type="PackedScene" path="res://scenes/ui/outliner.tscn" id="4_outliner"]
[ext_resource type="PackedScene" path="res://scenes/ui/properties.tscn" id="5_properties"]
[ext_resource type="PackedScene" path="res://scenes/ui/status_bar.tscn" id="6_status"]
[ext_resource type="PackedScene" path="res://scenes/ui/modals/preferences.tscn" id="7_prefs"]
[ext_resource type="PackedScene" path="res://scenes/ui/modals/splash_screen.tscn" id="8_splash"]
[ext_resource type="PackedScene" path="res://scenes/ui/modals/context_menu.tscn" id="9_context"]
[ext_resource type="PackedScene" path="res://scenes/ui/modals/tooltip.tscn" id="10_tooltip"]

[node name="BlenderUI" type="Control"]
layout_mode = 3
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 1

[node name="Layout" type="VBoxContainer" parent="."]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
theme_override_constants/separation = 0

[node name="TopBar" parent="Layout" instance=ExtResource("1_topbar")]
layout_mode = 2

[node name="Columns" type="HSplitContainer" parent="Layout"]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

[node name="Primary" type="VSplitContainer" parent="Layout/Columns"]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
size_flags_stretch_ratio = 3.0

[node name="Viewport" parent="Layout/Columns/Primary" instance=ExtResource("2_viewport")]
layout_mode = 2

[node name="Timeline" parent="Layout/Columns/Primary" instance=ExtResource("3_timeline")]
visible = false
process_mode = 4
layout_mode = 2

[node name="Side" type="VSplitContainer" parent="Layout/Columns"]
visible = false
process_mode = 4
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

[node name="Outliner" parent="Layout/Columns/Side" instance=ExtResource("4_outliner")]
visible = false
process_mode = 4
layout_mode = 2

[node name="Properties" parent="Layout/Columns/Side" instance=ExtResource("5_properties")]
visible = false
process_mode = 4
layout_mode = 2

[node name="StatusBar" parent="Layout" instance=ExtResource("6_status")]
visible = false
process_mode = 4
layout_mode = 2

[node name="ModalLayer" type="Control" parent="."]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Preferences" parent="ModalLayer" instance=ExtResource("7_prefs")]
visible = false
process_mode = 4
layout_mode = 1

[node name="SplashScreen" parent="ModalLayer" instance=ExtResource("8_splash")]
visible = false
process_mode = 4
layout_mode = 1

[node name="ContextMenu" parent="ModalLayer" instance=ExtResource("9_context")]
visible = false
process_mode = 4
layout_mode = 1

[node name="Tooltip" parent="ModalLayer" instance=ExtResource("10_tooltip")]
visible = false
process_mode = 4
layout_mode = 1
```

### `res://scenes/ui/modals/context_menu.tscn` [lines 1-43 of 43 | sha256: 7943dfe7eb51]
```ini
[gd_scene format=3]

[node name="ContextMenu" type="Control"]
layout_mode = 3
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Backdrop" type="ColorRect" parent="."]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
color = Color(0, 0, 0, 0)

[node name="Card" type="PanelContainer" parent="."]
custom_minimum_size = Vector2(220, 0)
layout_mode = 1
offset_left = 100.0
offset_top = 100.0
offset_right = 320.0
offset_bottom = 160.0

[node name="Actions" type="VBoxContainer" parent="Card"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Title" type="Label" parent="Card/Actions"]
layout_mode = 2
text = "Object Context Menu"
vertical_alignment = 1

[node name="Divider" type="HSeparator" parent="Card/Actions"]
layout_mode = 2

[node name="List" type="VBoxContainer" parent="Card/Actions"]
layout_mode = 2
theme_override_constants/separation = 2
```

<!-- END_OF_PART: bundle_05.md | PART: 5/9 | ENTRIES: 4 | NEXT: bundle_06.md -->
