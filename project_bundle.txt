Tôi đã đọc kỹ toàn bộ đặc tả `Godot4.8.md` và phần tải được của `project_bundle.txt`. Trước khi xuất code, dưới đây là **báo cáo kiểm toán nhanh tài liệu đầu vào** phát hiện các điểm quan trọng cần đồng bộ ngay:

### 1. Báo cáo kiểm toán tài liệu đầu vào
1. **Nội dung `project_bundle.txt` bị cắt cụt khi nạp:**
   - Phản hồi đọc file dừng lại giữa `res://scenes/ui/properties.tscn` (tại `Body/Pages/Scene/Content/Units/System/Selector` → `popup/item_1/id = 1`).
   - **Đã đọc nguyên vẹn (6/15 `.tscn` + `project.godot`):** `blender_ui.tscn`, `context_menu.tscn`, `preferences.tscn`, `splash_screen.tscn`, `tooltip.tscn`, `outliner.tscn`.
   - **Chưa thấy nội dung gốc:** phần cuối `properties.tscn` và 8 scene còn lại (`status_bar.tscn`, `timeline.tscn`, `top_bar.tscn`, `viewport.tscn`, `viewport_header.tscn`, `toolbar.tscn`, `sidebar.tscn`, `adjust_last_operation.tscn`).
2. **Sai lệch thực tế giữa `Godot4.8.md` và `project_bundle.txt`:**
   - **`tooltip.tscn` NodePath:** Đặc tả mục 4.5 ghi `Body/{Title, Description, Shortcut}`, nhưng `.tscn` thực tế là **`Margin/Content/{Title, Description, Divider, Shortcut}`**.
   - **Renderer trong `project.godot`:** Đặc tả yêu cầu `Mobile` (`PackedStringArray("4.8", "Mobile")`), nhưng `project.godot` đang cấu hình **`gl_compatibility`** (`config/features=PackedStringArray("4.8", "GL Compatibility")`, `renderer/rendering_method="gl_compatibility"`, `renderer/rendering_method.mobile="gl_compatibility"`). Tôi sẽ giữ nguyên cấu hình hiện có cho tới khi bạn chốt giữ `gl_compatibility` hay chuyển sang `mobile`.
   - **Autoload & Android Input:** `project.godot` chưa có mục `[autoload]` (sẽ xuất hướng dẫn chuẩn ở Lô 4) và đang bật `pointing/android/enable_long_press_as_right_click=true` — cần tính đến khi viết `gesture_arbitrator.gd` ở Lô 2.
   - **`properties.tscn`:** `Body/Pages/Scene/Content/Units/System/Selector` khai báo `item_count = 3` (mục `item_2` bị cắt cụt).

> **Chiến lược build an toàn:** Vì **Lô 1 (Data + Core Autoloads + ThemeBuilder)** độc lập hoàn toàn với NodePath của 15 `.tscn`, tôi tiến hành xuất **hoàn chỉnh 8/8 file Lô 1 ngay bây giờ**. Với Lô 2–4, bạn hãy dán/gửi tiếp phần còn lại của `project_bundle.txt` (từ `res://scenes/ui/properties.tscn` trở đi) để mọi `NodePath` được kiểm chứng 100% trên file `.tscn` thật, không suy đoán.

---

## LÔ 1 — DATA + CORE AUTOLOADS + THEME BUILDER (8/8 FILE HOÀN CHỈNH)

*Tuân thủ tuyệt đối Godot 4.8-stable:* 100% Static Typing GDScript, không dùng `"""..."""` comment, không kế thừa inner class của chính script chứa nó, không dùng `OS.alert()`, không đặt `class_name` trùng tên Autoload, không chứa emoji.

### 1/8. `res://data/schemas/database.sql`
```sql
-- Schema SQLite chuan cho Blender 3D Mobile (Godot 4.8-stable)
-- Dung cho SqliteAdapter (godot-sqlite GDExtension) hoac tham chieu cau truc JsonAtomicAdapter.

PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;

-- 1. Bang luu cau hinh ung dung (key-value)
CREATE TABLE IF NOT EXISTS app_settings (
    setting_key TEXT PRIMARY KEY NOT NULL,
    setting_value TEXT NOT NULL,
    value_type TEXT NOT NULL DEFAULT 'string',
    updated_at INTEGER NOT NULL DEFAULT (strftime('%s', 'now'))
);

-- 2. Bang luu danh sach du an gan day
CREATE TABLE IF NOT EXISTS recent_projects (
    file_path TEXT PRIMARY KEY NOT NULL,
    title TEXT NOT NULL,
    template_type TEXT NOT NULL DEFAULT 'General',
    thumbnail_path TEXT NOT NULL DEFAULT '',
    file_size_bytes INTEGER NOT NULL DEFAULT 0,
    is_pinned INTEGER NOT NULL DEFAULT 0,
    last_opened_at INTEGER NOT NULL DEFAULT (strftime('%s', 'now'))
);

CREATE INDEX IF NOT EXISTS idx_recent_projects_opened
    ON recent_projects (last_opened_at DESC);

-- 3. Bang luu anh xa phim tat & thao tac (khoa chinh to hop bat buoc)
CREATE TABLE IF NOT EXISTS keymap_bindings (
    preset_name TEXT NOT NULL,
    action_id TEXT NOT NULL,
    context_scope TEXT NOT NULL,
    shortcut_display TEXT NOT NULL,
    description TEXT NOT NULL DEFAULT '',
    is_custom INTEGER NOT NULL DEFAULT 0,
    updated_at INTEGER NOT NULL DEFAULT (strftime('%s', 'now')),
    PRIMARY KEY (preset_name, action_id, context_scope)
);

-- Du lieu khoi tao an toan (idempotent)
INSERT OR IGNORE INTO app_settings (setting_key, setting_value, value_type) VALUES
    ('schema_version', '1', 'int'),
    ('ui_scale', '1.0', 'float'),
    ('language', '0', 'int'),
    ('show_tooltips', 'true', 'bool'),
    ('respect_safe_area', 'true', 'bool'),
    ('theme_preset', '0', 'int'),
    ('accent_color', '#4772B3', 'string'),
    ('anti_aliasing', '1', 'int'),
    ('show_grid', 'true', 'bool'),
    ('show_axes', 'true', 'bool'),
    ('emulate_3_button_mouse', 'true', 'bool'),
    ('drag_threshold_px', '8', 'int'),
    ('double_tap_ms', '300', 'int'),
    ('orbit_method', '0', 'int'),
    ('orbit_sensitivity', '1.0', 'float'),
    ('zoom_to_pointer', 'true', 'bool'),
    ('invert_zoom', 'false', 'bool'),
    ('keymap_preset', 'Blender', 'string'),
    ('undo_steps', '64', 'int'),
    ('memory_limit_mb', '1024', 'int'),
    ('target_fps', '1', 'int'),
    ('auto_save', 'true', 'bool'),
    ('auto_save_interval_min', '2', 'int'),
    ('backup_count', '2', 'int'),
    ('load_ui_layout', 'true', 'bool');

INSERT OR IGNORE INTO keymap_bindings (preset_name, action_id, context_scope, shortcut_display, description, is_custom) VALUES
    ('Blender', 'view.orbit', '3D Viewport', 'MMB Drag', 'Xoay camera quanh diem nhin', 0),
    ('Blender', 'view.pan', '3D Viewport', 'Shift + MMB Drag', 'Di chuyen camera theo mat phang', 0),
    ('Blender', 'view.zoom', '3D Viewport', 'Mouse Wheel', 'Phong to / thu nho goc nhin', 0),
    ('Blender', 'view.frame_selected', '3D Viewport', 'Numpad .', 'Can giua doi tuong dang chon', 0),
    ('Blender', 'transform.move', 'Object Mode', 'G', 'Di chuyen doi tuong', 0),
    ('Blender', 'transform.rotate', 'Object Mode', 'R', 'Xoay doi tuong', 0),
    ('Blender', 'transform.scale', 'Object Mode', 'S', 'Thay doi ti le doi tuong', 0),
    ('Blender', 'object.add_menu', '3D Viewport', 'Shift + A', 'Them doi tuong moi', 0),
    ('Blender', 'object.duplicate', 'Object Mode', 'Shift + D', 'Nhan ban doi tuong', 0),
    ('Blender', 'object.delete', 'Object Mode', 'X', 'Xoa doi tuong dang chon', 0),
    ('Blender', 'edit.undo', 'Global', 'Ctrl + Z', 'Hoan tac thao tac', 0),
    ('Blender', 'edit.redo', 'Global', 'Ctrl + Shift + Z', 'Lam lai thao tac', 0),
    ('Blender', 'edit.adjust_last_op', '3D Viewport', 'F9', 'Chinh sua tham so lenh cuoi', 0),
    ('Blender', 'timeline.play_toggle', 'Timeline', 'Space', 'Chay / tam dung hoat anh', 0),
    ('Industry', 'view.orbit', '3D Viewport', 'Alt + LMB Drag', 'Xoay camera kieu Industry', 0),
    ('Industry', 'view.pan', '3D Viewport', 'Alt + MMB Drag', 'Di chuyen camera kieu Industry', 0),
    ('Industry', 'view.zoom', '3D Viewport', 'Alt + RMB Drag', 'Zoom camera kieu Industry', 0),
    ('Industry', 'transform.move', 'Object Mode', 'W', 'Cong cu Move', 0),
    ('Industry', 'transform.rotate', 'Object Mode', 'E', 'Cong cu Rotate', 0),
    ('Industry', 'transform.scale', 'Object Mode', 'R', 'Cong cu Scale', 0),
    ('Industry', 'view.frame_selected', '3D Viewport', 'F', 'Can giua doi tuong dang chon', 0),
    ('Industry', 'edit.undo', 'Global', 'Ctrl + Z', 'Hoan tac thao tac', 0),
    ('Industry', 'edit.redo', 'Global', 'Ctrl + Y', 'Lam lai thao tac', 0),
    ('MobileTouch', 'view.orbit', '3D Viewport', '1-Finger Drag', 'Keo 1 ngon de xoay camera', 0),
    ('MobileTouch', 'view.pan', '3D Viewport', '2-Finger Drag', 'Keo 2 ngon de di chuyen camera', 0),
    ('MobileTouch', 'view.zoom', '3D Viewport', '2-Finger Pinch', 'Chum / mo 2 ngon de zoom', 0),
    ('MobileTouch', 'select.pick', '3D Viewport', 'Tap', 'Cham ngan de chon doi tuong', 0),
    ('MobileTouch', 'menu.context', '3D Viewport', 'Long Press', 'Nhan giu mo menu ngu canh', 0),
    ('MobileTouch', 'transform.gizmo_drag', 'Object Mode', 'Drag Axis Handle', 'Keo mui ten Gizmo de bien doi', 0),
    ('MobileTouch', 'edit.undo', 'Global', 'Menu Edit -> Undo', 'Hoan tac thao tac', 0);
```

---

### 2/8. `res://data/tokens/design_tokens.json`
```json
{
  "meta": {
    "name": "Blender 3D Mobile Design Tokens",
    "version": "1.0.0"
  },
  "metrics": {
    "touch_target_min_dp": 44,
    "header_height_dp": 48,
    "header_content_margin": {
      "left": 4,
      "top": 2,
      "right": 4,
      "bottom": 2
    },
    "card_padding": {
      "left": 10,
      "top": 8,
      "right": 10,
      "bottom": 8
    },
    "button_padding": {
      "left": 8,
      "top": 4,
      "right": 8,
      "bottom": 4
    },
    "scrollbar_size_dp": 8,
    "scroll_deadzone_px": 8,
    "split_separation_dp": 6,
    "corner_radius_sm": 4,
    "corner_radius_md": 6,
    "corner_radius_lg": 8,
    "border_width_px": 1,
    "tooltip_delay_ms": 450,
    "undo_steps_default": 64
  },
  "font_sizes": {
    "title": 18,
    "subtitle": 15,
    "body": 13,
    "small": 12,
    "caption": 11
  },
  "semantic": {
    "keyframe_gold": "#F5C542",
    "axis_x": "#E05252",
    "axis_y": "#78B84A",
    "axis_z": "#4A8FE0",
    "warning": "#E09F3E",
    "error": "#D9534F",
    "success": "#5CB85C"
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
      "shadow": "#00000080"
    },
    "blender_light": {
      "bg_dark_bar": "#D8D8D8",
      "bg_panel": "#E6E6E6",
      "bg_card": "#F0F0F0",
      "bg_input": "#FFFFFF",
      "bg_viewport": "#9A9A9A",
      "bg_hover": "#D2D2D2",
      "bg_pressed": "#4772B3",
      "bg_disabled": "#DCDCDC",
      "border": "#B8B8B8",
      "border_strong": "#8F8F8F",
      "accent": "#4772B3",
      "accent_hover": "#5682C4",
      "accent_pressed": "#35588E",
      "text_primary": "#1A1A1A",
      "text_secondary": "#4D4D4D",
      "text_disabled": "#8A8A8A",
      "scrollbar_track": "#DCDCDC",
      "scrollbar_grabber": "#A0A0A0",
      "scrollbar_grabber_hover": "#858585",
      "modal_backdrop": "#00000066",
      "shadow": "#00000040"
    },
    "high_contrast": {
      "bg_dark_bar": "#0B0B0B",
      "bg_panel": "#141414",
      "bg_card": "#1F1F1F",
      "bg_input": "#000000",
      "bg_viewport": "#2B2B2B",
      "bg_hover": "#333333",
      "bg_pressed": "#5C9CFF",
      "bg_disabled": "#101010",
      "border": "#7A7A7A",
      "border_strong": "#FFFFFF",
      "accent": "#5C9CFF",
      "accent_hover": "#7FB2FF",
      "accent_pressed": "#3E7EE0",
      "text_primary": "#FFFFFF",
      "text_secondary": "#D4D4D4",
      "text_disabled": "#7A7A7A",
      "scrollbar_track": "#0F0F0F",
      "scrollbar_grabber": "#9A9A9A",
      "scrollbar_grabber_hover": "#FFFFFF",
      "modal_backdrop": "#000000CC",
      "shadow": "#000000B0"
    }
  }
}
```

---

### 3/8. `res://src/core/scene_document.gd`
```gdscript
class_name SceneDocument
extends RefCounted

# Mo hinh du lieu doc lap UI cho tai lieu 3D (SceneObjectRecord, CollectionRecord, KeyframeRecord)

const FORMAT_VERSION: int = 1

class SceneObjectRecord extends RefCounted:
	var id: String = ""
	var display_name: String = "Object"
	var object_type: String = "mesh"
	var primitive_type: String = "cube"
	var collection_id: String = "col_default"
	var location: Vector3 = Vector3.ZERO
	var rotation_deg: Vector3 = Vector3.ZERO
	var scale: Vector3 = Vector3.ONE
	var dimensions: Vector3 = Vector3(2.0, 2.0, 2.0)
	var visible_viewport: bool = true
	var selectable: bool = true
	var disable_viewport: bool = false
	var disable_render: bool = false
	var shade_smooth: bool = false
	var base_color: Color = Color(0.8, 0.8, 0.8, 1.0)
	var metallic: float = 0.0
	var roughness: float = 0.5
	var primitive_params: Dictionary = {}
	var modifiers: Array[Dictionary] = []
	var physics: Dictionary = {}
	var constraints: Array[Dictionary] = []

	func clone_record(new_id: String, new_name: String) -> SceneObjectRecord:
		var copy: SceneObjectRecord = SceneObjectRecord.new()
		copy.id = new_id
		copy.display_name = new_name
		copy.object_type = object_type
		copy.primitive_type = primitive_type
		copy.collection_id = collection_id
		copy.location = location
		copy.rotation_deg = rotation_deg
		copy.scale = scale
		copy.dimensions = dimensions
		copy.visible_viewport = visible_viewport
		copy.selectable = selectable
		copy.disable_viewport = disable_viewport
		copy.disable_render = disable_render
		copy.shade_smooth = shade_smooth
		copy.base_color = base_color
		copy.metallic = metallic
		copy.roughness = roughness
		copy.primitive_params = primitive_params.duplicate(true)
		copy.modifiers = []
		for mod_dict: Dictionary in modifiers:
			copy.modifiers.append(mod_dict.duplicate(true))
		copy.physics = physics.duplicate(true)
		copy.constraints = []
		for cns_dict: Dictionary in constraints:
			copy.constraints.append(cns_dict.duplicate(true))
		return copy

	func to_dict() -> Dictionary:
		var mods_out: Array[Dictionary] = []
		for mod_dict: Dictionary in modifiers:
			mods_out.append(mod_dict.duplicate(true))
		var cns_out: Array[Dictionary] = []
		for cns_dict: Dictionary in constraints:
			cns_out.append(cns_dict.duplicate(true))
		return {
			"id": id,
			"display_name": display_name,
			"object_type": object_type,
			"primitive_type": primitive_type,
			"collection_id": collection_id,
			"location": SceneDocument.vec3_to_array(location),
			"rotation_deg": SceneDocument.vec3_to_array(rotation_deg),
			"scale": SceneDocument.vec3_to_array(scale),
			"dimensions": SceneDocument.vec3_to_array(dimensions),
			"visible_viewport": visible_viewport,
			"selectable": selectable,
			"disable_viewport": disable_viewport,
			"disable_render": disable_render,
			"shade_smooth": shade_smooth,
			"base_color": base_color.to_html(true),
			"metallic": metallic,
			"roughness": roughness,
			"primitive_params": primitive_params.duplicate(true),
			"modifiers": mods_out,
			"physics": physics.duplicate(true),
			"constraints": cns_out,
		}

	static func from_dict(data: Dictionary) -> SceneObjectRecord:
		var rec: SceneObjectRecord = SceneObjectRecord.new()
		rec.id = str(data.get("id", ""))
		rec.display_name = str(data.get("display_name", "Object"))
		rec.object_type = str(data.get("object_type", "mesh"))
		rec.primitive_type = str(data.get("primitive_type", "cube"))
		rec.collection_id = str(data.get("collection_id", "col_default"))
		rec.location = SceneDocument.array_to_vec3(data.get("location", []), Vector3.ZERO)
		rec.rotation_deg = SceneDocument.array_to_vec3(data.get("rotation_deg", []), Vector3.ZERO)
		rec.scale = SceneDocument.array_to_vec3(data.get("scale", []), Vector3.ONE)
		rec.dimensions = SceneDocument.array_to_vec3(data.get("dimensions", []), Vector3(2.0, 2.0, 2.0))
		rec.visible_viewport = bool(data.get("visible_viewport", true))
		rec.selectable = bool(data.get("selectable", true))
		rec.disable_viewport = bool(data.get("disable_viewport", false))
		rec.disable_render = bool(data.get("disable_render", false))
		rec.shade_smooth = bool(data.get("shade_smooth", false))
		rec.base_color = SceneDocument.variant_to_color(data.get("base_color", "#CCCCCCFF"), Color(0.8, 0.8, 0.8, 1.0))
		rec.metallic = clampf(float(data.get("metallic", 0.0)), 0.0, 1.0)
		rec.roughness = clampf(float(data.get("roughness", 0.5)), 0.0, 1.0)
		var raw_params: Variant = data.get("primitive_params", {})
		if raw_params is Dictionary:
			rec.primitive_params = (raw_params as Dictionary).duplicate(true)
		var raw_mods: Variant = data.get("modifiers", [])
		if raw_mods is Array:
			for entry: Variant in (raw_mods as Array):
				if entry is Dictionary:
					rec.modifiers.append((entry as Dictionary).duplicate(true))
		var raw_phy: Variant = data.get("physics", {})
		if raw_phy is Dictionary:
			rec.physics = (raw_phy as Dictionary).duplicate(true)
		var raw_cns: Variant = data.get("constraints", [])
		if raw_cns is Array:
			for entry: Variant in (raw_cns as Array):
				if entry is Dictionary:
					rec.constraints.append((entry as Dictionary).duplicate(true))
		return rec


class CollectionRecord extends RefCounted:
	var id: String = ""
	var display_name: String = "Collection"
	var parent_id: String = ""
	var visible_viewport: bool = true
	var selectable: bool = true
	var disable_viewport: bool = false
	var disable_render: bool = false
	var expanded: bool = true

	func to_dict() -> Dictionary:
		return {
			"id": id,
			"display_name": display_name,
			"parent_id": parent_id,
			"visible_viewport": visible_viewport,
			"selectable": selectable,
			"disable_viewport": disable_viewport,
			"disable_render": disable_render,
			"expanded": expanded,
		}

	static func from_dict(data: Dictionary) -> CollectionRecord:
		var rec: CollectionRecord = CollectionRecord.new()
		rec.id = str(data.get("id", ""))
		rec.display_name = str(data.get("display_name", "Collection"))
		rec.parent_id = str(data.get("parent_id", ""))
		rec.visible_viewport = bool(data.get("visible_viewport", true))
		rec.selectable = bool(data.get("selectable", true))
		rec.disable_viewport = bool(data.get("disable_viewport", false))
		rec.disable_render = bool(data.get("disable_render", false))
		rec.expanded = bool(data.get("expanded", true))
		return rec


class KeyframeRecord extends RefCounted:
	var id: String = ""
	var object_id: String = ""
	var property_path: String = "location"
	var frame: int = 1
	var value: Variant = Vector3.ZERO
	var interpolation: String = "linear"

	func to_dict() -> Dictionary:
		var encoded_value: Variant = value
		if value is Vector3:
			encoded_value = { "__type": "vec3", "v": SceneDocument.vec3_to_array(value as Vector3) }
		elif value is Color:
			encoded_value = { "__type": "color", "v": (value as Color).to_html(true) }
		return {
			"id": id,
			"object_id": object_id,
			"property_path": property_path,
			"frame": frame,
			"value": encoded_value,
			"interpolation": interpolation,
		}

	static func from_dict(data: Dictionary) -> KeyframeRecord:
		var rec: KeyframeRecord = KeyframeRecord.new()
		rec.id = str(data.get("id", ""))
		rec.object_id = str(data.get("object_id", ""))
		rec.property_path = str(data.get("property_path", "location"))
		rec.frame = int(data.get("frame", 1))
		rec.interpolation = str(data.get("interpolation", "linear"))
		var raw_val: Variant = data.get("value", 0.0)
		if raw_val is Dictionary:
			var val_dict: Dictionary = raw_val as Dictionary
			var tag: String = str(val_dict.get("__type", ""))
			if tag == "vec3":
				rec.value = SceneDocument.array_to_vec3(val_dict.get("v", []), Vector3.ZERO)
			elif tag == "color":
				rec.value = SceneDocument.variant_to_color(val_dict.get("v", "#FFFFFFFF"), Color.WHITE)
			else:
				rec.value = val_dict.duplicate(true)
		else:
			rec.value = raw_val
		return rec


var doc_id: String = ""
var doc_name: String = "Untitled"
var file_path: String = ""
var template_type: String = "General"
var scene_name: String = "Scene"
var view_layer_name: String = "ViewLayer"
var scenes_list: Array[String] = ["Scene"]
var view_layers_list: Array[String] = ["ViewLayer"]
var unit_system: int = 0
var unit_scale: float = 1.0
var world_bg_color: Color = Color(0.051, 0.051, 0.051, 1.0)
var world_bg_strength: float = 1.0
var frame_start: int = 1
var frame_end: int = 250
var frame_current: int = 1
var fps: float = 24.0
var collections: Array[CollectionRecord] = []
var objects: Array[SceneObjectRecord] = []
var keyframes: Array[KeyframeRecord] = []
var dirty: bool = false
var revision: int = 0
var _id_counter: int = 0


func _init() -> void:
	doc_id = generate_id("doc")


func generate_id(prefix: String) -> String:
	_id_counter += 1
	var msec: int = Time.get_ticks_msec()
	return "%s_%d_%d" % [prefix, msec, _id_counter]


func mark_dirty() -> void:
	dirty = true
	revision += 1


func mark_saved(saved_path: String) -> void:
	file_path = saved_path
	if not saved_path.is_empty():
		var base: String = saved_path.get_file().get_basename()
		if not base.is_empty():
			doc_name = base
	dirty = false


func is_dirty() -> bool:
	return dirty


static func create_default_general() -> SceneDocument:
	var doc: SceneDocument = SceneDocument.new()
	doc.doc_name = "Untitled"
	doc.template_type = "General"

	var default_col: CollectionRecord = CollectionRecord.new()
	default_col.id = "col_default"
	default_col.display_name = "Collection"
	doc.collections.append(default_col)

	var cube: SceneObjectRecord = SceneObjectRecord.new()
	cube.id = "obj_cube"
	cube.display_name = "Cube"
	cube.object_type = "mesh"
	cube.primitive_type = "cube"
	cube.collection_id = default_col.id
	cube.location = Vector3.ZERO
	cube.rotation_deg = Vector3.ZERO
	cube.scale = Vector3.ONE
	cube.dimensions = Vector3(2.0, 2.0, 2.0)
	cube.base_color = Color(0.8, 0.8, 0.8, 1.0)
	cube.metallic = 0.0
	cube.roughness = 0.5
	cube.primitive_params = {
		"size": 2.0,
		"align": 0,
		"generate_uvs": true,
	}
	doc.objects.append(cube)

	var sun: SceneObjectRecord = SceneObjectRecord.new()
	sun.id = "obj_sun"
	sun.display_name = "Light"
	sun.object_type = "light"
	sun.primitive_type = "light"
	sun.collection_id = default_col.id
	sun.location = Vector3(4.0, 6.0, 3.0)
	sun.rotation_deg = Vector3(-45.0, 35.0, 0.0)
	sun.scale = Vector3.ONE
	sun.dimensions = Vector3(0.5, 0.5, 0.5)
	sun.base_color = Color(1.0, 0.98, 0.95, 1.0)
	doc.objects.append(sun)

	var cam: SceneObjectRecord = SceneObjectRecord.new()
	cam.id = "obj_camera"
	cam.display_name = "Camera"
	cam.object_type = "camera"
	cam.primitive_type = "camera"
	cam.collection_id = default_col.id
	cam.location = Vector3(7.35, 4.95, 6.92)
	cam.rotation_deg = Vector3(-26.5, 46.7, 0.0)
	cam.scale = Vector3.ONE
	cam.dimensions = Vector3(0.8, 0.6, 1.0)
	doc.objects.append(cam)

	doc.dirty = false
	return doc


static func create_template(template_name: String) -> SceneDocument:
	var doc: SceneDocument = create_default_general()
	doc.template_type = template_name
	match template_name:
		"Sculpting":
			var cube: SceneObjectRecord = doc.get_object("obj_cube")
			if cube != null:
				cube.display_name = "SculptSphere"
				cube.primitive_type = "uv_sphere"
				cube.shade_smooth = true
				cube.primitive_params = {
					"size": 2.0,
					"align": 0,
					"generate_uvs": true,
					"segments": 32,
					"rings": 16,
				}
		"2D Animation":
			var cube: SceneObjectRecord = doc.get_object("obj_cube")
			if cube != null:
				cube.display_name = "CanvasPlane"
				cube.primitive_type = "plane"
				cube.dimensions = Vector3(4.0, 0.0, 4.0)
				cube.primitive_params = {
					"size": 4.0,
					"align": 0,
					"generate_uvs": true,
				}
			doc.world_bg_color = Color(0.95, 0.95, 0.95, 1.0)
		"VFX":
			doc.frame_end = 120
			doc.fps = 30.0
			var plane: SceneObjectRecord = SceneObjectRecord.new()
			plane.id = doc.generate_id("obj")
			plane.display_name = "GroundPlane"
			plane.object_type = "mesh"
			plane.primitive_type = "plane"
			plane.collection_id = "col_default"
			plane.location = Vector3(0.0, -1.0, 0.0)
			plane.dimensions = Vector3(12.0, 0.0, 12.0)
			plane.primitive_params = {
				"size": 12.0,
				"align": 0,
				"generate_uvs": true,
			}
			doc.objects.append(plane)
		_:
			pass
	doc.dirty = false
	return doc


func generate_unique_name(base_name: String) -> String:
	var candidate: String = base_name
	var existing: Dictionary = {}
	for obj: SceneObjectRecord in objects:
		existing[obj.display_name] = true
	if not existing.has(candidate):
		return candidate
	var suffix: int = 1
	while suffix < 10000:
		candidate = "%s.%03d" % [base_name, suffix]
		if not existing.has(candidate):
			return candidate
		suffix += 1
	return "%s_%d" % [base_name, Time.get_ticks_msec()]


func get_collection(col_id: String) -> CollectionRecord:
	for col: CollectionRecord in collections:
		if col.id == col_id:
			return col
	return null


func add_collection(display_name: String, parent_id: String = "") -> CollectionRecord:
	var col: CollectionRecord = CollectionRecord.new()
	col.id = generate_id("col")
	col.display_name = display_name
	col.parent_id = parent_id
	collections.append(col)
	mark_dirty()
	return col


func remove_collection(col_id: String) -> bool:
	if col_id == "col_default":
		return false
	var idx: int = -1
	for i: int in range(collections.size()):
		if collections[i].id == col_id:
			idx = i
			break
	if idx == -1:
		return false
	for obj: SceneObjectRecord in objects:
		if obj.collection_id == col_id:
			obj.collection_id = "col_default"
	collections.remove_at(idx)
	mark_dirty()
	return true


func get_object(object_id: String) -> SceneObjectRecord:
	for obj: SceneObjectRecord in objects:
		if obj.id == object_id:
			return obj
	return null


func get_object_by_name(obj_name: String) -> SceneObjectRecord:
	for obj: SceneObjectRecord in objects:
		if obj.display_name == obj_name:
			return obj
	return null


func add_object(record: SceneObjectRecord) -> void:
	if record.id.is_empty():
		record.id = generate_id("obj")
	if record.collection_id.is_empty() or get_collection(record.collection_id) == null:
		if collections.size() > 0:
			record.collection_id = collections[0].id
		else:
			var col: CollectionRecord = CollectionRecord.new()
			col.id = "col_default"
			col.display_name = "Collection"
			collections.append(col)
			record.collection_id = col.id
	objects.append(record)
	mark_dirty()


func remove_object(object_id: String) -> SceneObjectRecord:
	for i: int in range(objects.size()):
		if objects[i].id == object_id:
			var removed: SceneObjectRecord = objects[i]
			objects.remove_at(i)
			mark_dirty()
			return removed
	return null


func duplicate_object(object_id: String) -> SceneObjectRecord:
	var src: SceneObjectRecord = get_object(object_id)
	if src == null:
		return null
	var new_id: String = generate_id("obj")
	var new_name: String = generate_unique_name(src.display_name)
	var copy: SceneObjectRecord = src.clone_record(new_id, new_name)
	objects.append(copy)
	mark_dirty()
	return copy


func set_keyframe(
	object_id: String,
	property_path: String,
	frame: int,
	value: Variant,
	interpolation: String = "linear"
) -> KeyframeRecord:
	for kf: KeyframeRecord in keyframes:
		if kf.object_id == object_id and kf.property_path == property_path and kf.frame == frame:
			kf.value = value
			kf.interpolation = interpolation
			mark_dirty()
			return kf
	var created: KeyframeRecord = KeyframeRecord.new()
	created.id = generate_id("kf")
	created.object_id = object_id
	created.property_path = property_path
	created.frame = frame
	created.value = value
	created.interpolation = interpolation
	keyframes.append(created)
	mark_dirty()
	return created


func remove_keyframe(object_id: String, property_path: String, frame: int) -> bool:
	for i: int in range(keyframes.size()):
		var kf: KeyframeRecord = keyframes[i]
		if kf.object_id == object_id and kf.property_path == property_path and kf.frame == frame:
			keyframes.remove_at(i)
			mark_dirty()
			return true
	return false


func remove_keyframes_for_object(object_id: String) -> Array[KeyframeRecord]:
	var removed: Array[KeyframeRecord] = []
	for i: int in range(keyframes.size() - 1, -1, -1):
		if keyframes[i].object_id == object_id:
			removed.append(keyframes[i])
			keyframes.remove_at(i)
	if removed.size() > 0:
		mark_dirty()
	return removed


func restore_keyframes(records: Array[KeyframeRecord]) -> void:
	for rec: KeyframeRecord in records:
		keyframes.append(rec)
	if records.size() > 0:
		mark_dirty()


func get_keyframes_for_object(object_id: String) -> Array[KeyframeRecord]:
	var out: Array[KeyframeRecord] = []
	for kf: KeyframeRecord in keyframes:
		if kf.object_id == object_id:
			out.append(kf)
	out.sort_custom(func(a: KeyframeRecord, b: KeyframeRecord) -> bool:
		return a.frame < b.frame
	)
	return out


func get_all_keyframe_frames() -> Array[int]:
	var unique_map: Dictionary = {}
	for kf: KeyframeRecord in keyframes:
		unique_map[kf.frame] = true
	var frames: Array[int] = []
	for key: Variant in unique_map.keys():
		frames.append(int(key))
	frames.sort()
	return frames


func evaluate_property_at_frame(object_id: String, property_path: String, frame: float) -> Variant:
	var matching: Array[KeyframeRecord] = []
	for kf: KeyframeRecord in keyframes:
		if kf.object_id == object_id and kf.property_path == property_path:
			matching.append(kf)
	if matching.is_empty():
		return null
	matching.sort_custom(func(a: KeyframeRecord, b: KeyframeRecord) -> bool:
		return a.frame < b.frame
	)
	if frame <= float(matching[0].frame):
		return matching[0].value
	var last_idx: int = matching.size() - 1
	if frame >= float(matching[last_idx].frame):
		return matching[last_idx].value
	for i: int in range(last_idx):
		var a: KeyframeRecord = matching[i]
		var b: KeyframeRecord = matching[i + 1]
		if frame >= float(a.frame) and frame <= float(b.frame):
			if a.interpolation == "constant" or a.frame == b.frame:
				return a.value
			var t: float = (frame - float(a.frame)) / float(b.frame - a.frame)
			if a.interpolation == "bezier":
				t = t * t * (3.0 - 2.0 * t)
			if a.value is Vector3 and b.value is Vector3:
				return (a.value as Vector3).lerp(b.value as Vector3, t)
			if a.value is Color and b.value is Color:
				return (a.value as Color).lerp(b.value as Color, t)
			if (a.value is float or a.value is int) and (b.value is float or b.value is int):
				return lerpf(float(a.value), float(b.value), t)
			return a.value
	return matching[last_idx].value


func to_dict() -> Dictionary:
	var cols_out: Array[Dictionary] = []
	for col: CollectionRecord in collections:
		cols_out.append(col.to_dict())
	var objs_out: Array[Dictionary] = []
	for obj: SceneObjectRecord in objects:
		objs_out.append(obj.to_dict())
	var kfs_out: Array[Dictionary] = []
	for kf: KeyframeRecord in keyframes:
		kfs_out.append(kf.to_dict())
	return {
		"format_version": FORMAT_VERSION,
		"doc_id": doc_id,
		"doc_name": doc_name,
		"file_path": file_path,
		"template_type": template_type,
		"scene_name": scene_name,
		"view_layer_name": view_layer_name,
		"scenes_list": scenes_list.duplicate(),
		"view_layers_list": view_layers_list.duplicate(),
		"unit_system": unit_system,
		"unit_scale": unit_scale,
		"world_bg_color": world_bg_color.to_html(true),
		"world_bg_strength": world_bg_strength,
		"frame_start": frame_start,
		"frame_end": frame_end,
		"frame_current": frame_current,
		"fps": fps,
		"collections": cols_out,
		"objects": objs_out,
		"keyframes": kfs_out,
	}


static func from_dict(data: Dictionary) -> SceneDocument:
	var doc: SceneDocument = SceneDocument.new()
	doc.doc_id = str(data.get("doc_id", doc.doc_id))
	doc.doc_name = str(data.get("doc_name", "Untitled"))
	doc.file_path = str(data.get("file_path", ""))
	doc.template_type = str(data.get("template_type", "General"))
	doc.scene_name = str(data.get("scene_name", "Scene"))
	doc.view_layer_name = str(data.get("view_layer_name", "ViewLayer"))
	doc.scenes_list = []
	var raw_scenes: Variant = data.get("scenes_list", ["Scene"])
	if raw_scenes is Array:
		for item: Variant in (raw_scenes as Array):
			doc.scenes_list.append(str(item))
	if doc.scenes_list.is_empty():
		doc.scenes_list.append("Scene")
	doc.view_layers_list = []
	var raw_layers: Variant = data.get("view_layers_list", ["ViewLayer"])
	if raw_layers is Array:
		for item: Variant in (raw_layers as Array):
			doc.view_layers_list.append(str(item))
	if doc.view_layers_list.is_empty():
		doc.view_layers_list.append("ViewLayer")
	doc.unit_system = int(data.get("unit_system", 0))
	doc.unit_scale = maxf(0.001, float(data.get("unit_scale", 1.0)))
	doc.world_bg_color = variant_to_color(data.get("world_bg_color", "#0D0D0DFF"), Color(0.051, 0.051, 0.051, 1.0))
	doc.world_bg_strength = maxf(0.0, float(data.get("world_bg_strength", 1.0)))
	doc.frame_start = int(data.get("frame_start", 1))
	doc.frame_end = maxi(doc.frame_start, int(data.get("frame_end", 250)))
	doc.frame_current = clampi(int(data.get("frame_current", doc.frame_start)), doc.frame_start, doc.frame_end)
	doc.fps = maxf(1.0, float(data.get("fps", 24.0)))
	doc.collections = []
	var raw_cols: Variant = data.get("collections", [])
	if raw_cols is Array:
		for entry: Variant in (raw_cols as Array):
			if entry is Dictionary:
				doc.collections.append(CollectionRecord.from_dict(entry as Dictionary))
	if doc.collections.is_empty():
		var default_col: CollectionRecord = CollectionRecord.new()
		default_col.id = "col_default"
		default_col.display_name = "Collection"
		doc.collections.append(default_col)
	doc.objects = []
	var raw_objs: Variant = data.get("objects", [])
	if raw_objs is Array:
		for entry: Variant in (raw_objs as Array):
			if entry is Dictionary:
				doc.objects.append(SceneObjectRecord.from_dict(entry as Dictionary))
	doc.keyframes = []
	var raw_kfs: Variant = data.get("keyframes", [])
	if raw_kfs is Array:
		for entry: Variant in (raw_kfs as Array):
			if entry is Dictionary:
				doc.keyframes.append(KeyframeRecord.from_dict(entry as Dictionary))
	doc.dirty = false
	return doc


func save_to_file(target_path: String) -> Error:
	var dir_path: String = target_path.get_base_dir()
	if not dir_path.is_empty() and not DirAccess.dir_exists_absolute(dir_path):
		var mk_err: Error = DirAccess.make_dir_recursive_absolute(dir_path)
		if mk_err != OK:
			return mk_err
	var tmp_path: String = target_path + ".tmp"
	var payload: Dictionary = to_dict()
	payload["file_path"] = target_path
	var json_text: String = JSON.stringify(payload, "\t")
	var file: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
	if file == null:
		return FileAccess.get_open_error()
	file.store_string(json_text)
	file.flush()
	file = null
	if FileAccess.file_exists(target_path):
		var rm_err: Error = DirAccess.remove_absolute(target_path)
		if rm_err != OK:
			var cp_err: Error = DirAccess.copy_absolute(tmp_path, target_path)
			DirAccess.remove_absolute(tmp_path)
			if cp_err == OK:
				mark_saved(target_path)
			return cp_err
	var rn_err: Error = DirAccess.rename_absolute(tmp_path, target_path)
	if rn_err != OK:
		return rn_err
	mark_saved(target_path)
	return OK


static func load_from_file(source_path: String) -> Dictionary:
	if not FileAccess.file_exists(source_path):
		return { "ok": false, "error": "File does not exist: " + source_path, "document": null }
	var file: FileAccess = FileAccess.open(source_path, FileAccess.READ)
	if file == null:
		return { "ok": false, "error": "Cannot open file: " + source_path, "document": null }
	var text: String = file.get_as_text()
	file = null
	var parser: JSON = JSON.new()
	var err: Error = parser.parse(text)
	if err != OK:
		return { "ok": false, "error": "Invalid JSON: " + parser.get_error_message(), "document": null }
	if not (parser.data is Dictionary):
		return { "ok": false, "error": "Root JSON payload must be an object.", "document": null }
	var doc: SceneDocument = from_dict(parser.data as Dictionary)
	doc.mark_saved(source_path)
	return { "ok": true, "error": "", "document": doc }


static func vec3_to_array(v: Vector3) -> Array[float]:
	return [v.x, v.y, v.z]


static func array_to_vec3(raw: Variant, fallback: Vector3) -> Vector3:
	if raw is Array:
		var arr: Array = raw as Array
		if arr.size() >= 3:
			return Vector3(float(arr[0]), float(arr[1]), float(arr[2]))
	return fallback


static func variant_to_color(raw: Variant, fallback: Color) -> Color:
	if raw is Color:
		return raw as Color
	if raw is String:
		var hex: String = str(raw).strip_edges()
		if Color.html_is_valid(hex):
			return Color.html(hex)
	if raw is Array:
		var arr: Array = raw as Array
		if arr.size() >= 3:
			var a: float = float(arr[3]) if arr.size() >= 4 else 1.0
			return Color(float(arr[0]), float(arr[1]), float(arr[2]), a)
	return fallback
```

---

### 4/8. `res://src/core/event_bus.gd`
```gdscript
extends Node

# Autoload: EventBus
# Signal bus thuan typed - khong chua logic nghiep vu.

# Thong bao, trang thai, tien trinh
signal toast_requested(message: String, severity: String, duration_sec: float)
signal status_message_changed(message: String)
signal status_hint_changed(hint: String)
signal progress_updated(ratio: float, is_visible: bool)
signal dialog_alert_requested(title: String, body: String)

# Tai lieu & doi tuong 3D
signal document_replaced()
signal scene_structure_changed()
signal selection_changed(selected_ids: Array[String], active_id: String)
signal object_transform_changed(object_id: String, source: String)
signal object_material_changed(object_id: String, source: String)
signal object_visibility_changed(object_id: String)
signal world_settings_changed(source: String)
signal stats_updated(vertices: int, edges: int, faces: int, objects_count: int, memory_mb: float)

# Workspace, che do & cong cu
signal workspace_changed(workspace_name: String)
signal interaction_mode_changed(mode_index: int)
signal active_tool_changed(tool_id: String)
signal editor_type_changed(panel_id: String, editor_type_index: int)
signal transform_options_changed()

# 3D Viewport & shading
signal shading_mode_changed(shading_index: int)
signal xray_toggled(enabled: bool)
signal gizmo_settings_changed()
signal overlay_settings_changed()
signal camera_settings_changed()
signal camera_command_requested(command_id: String, payload: Dictionary)
signal viewport_render_paused_changed(paused: bool)
signal render_action_requested(action_id: String)

# Undo/Redo & F9 Adjust Last Operation
signal command_executed(command_label: String, can_undo: bool, can_redo: bool)
signal command_stack_changed(undo_count: int, redo_count: int, undo_label: String, redo_label: String)
signal adjust_last_operation_updated(params: Dictionary, available: bool, title: String)
signal adjust_last_operation_visibility_requested(is_visible: bool)

# Timeline & hoat anh
signal frame_changed(frame: int)
signal playback_state_changed(is_playing: bool)
signal frame_range_changed(start_frame: int, end_frame: int)
signal auto_keying_changed(enabled: bool)
signal keyframes_changed()

# UI Panels, Drawer, Modals & Overlay
signal window_panel_toggled(panel_id: String, is_visible: bool)
signal drawer_toggled(drawer_id: String, is_visible: bool)
signal navigation_gizmo_toggled(is_visible: bool)
signal modal_requested(modal_id: String, payload: Dictionary)
signal modal_closed(modal_id: String)
signal context_menu_requested(screen_pos: Vector2, context_kind: String, payload: Dictionary)
signal tooltip_requested(anchor_pos: Vector2, title: String, description: String, shortcut: String)
signal tooltip_hide_requested()

# Theme, cau hinh & Safe Area
signal theme_changed(preset_id: int, accent_color: Color)
signal settings_changed(changed_keys: Array[String])
signal safe_area_changed(insets: Rect2)
signal file_action_requested(action_id: String, payload: Dictionary)
```

---

### 5/8. `res://src/core/state_store.gd`
```gdscript
extends Node

# Autoload: StateStore
# Single Source of Truth cho trang thai ung dung + phat diff signals qua EventBus.

signal state_changed(key: String, old_value: Variant, new_value: Variant)

var document: SceneDocument = null

# Lua chon doi tuong
var selected_object_ids: Array[String] = []
var active_object_id: String = ""
var pinned_properties_object_id: String = ""

# Workspace & cong cu
var active_workspace: String = "Layout"
var interaction_mode: int = 0
var active_tool: String = "select"
var drag_mode: int = 0

# Transform options
var transform_orientation: int = 0
var pivot_point: int = 0
var snap_enabled: bool = false
var snap_target: int = 0
var proportional_enabled: bool = false
var proportional_falloff: int = 0

# Viewport & Shading
var shading_mode: int = 1
var shading_options: Dictionary = {
	"studio_lighting": true,
	"cavity": false,
	"shadows": true,
	"backface_culling": false,
}
var xray_enabled: bool = false
var gizmos_enabled: bool = true
var gizmo_options: Dictionary = {
	"move": true,
	"rotate": false,
	"scale": false,
	"bounds": false,
}
var overlays_enabled: bool = true
var overlay_options: Dictionary = {
	"floor_grid": true,
	"axes": true,
	"text_info": false,
	"statistics": false,
	"wireframe": false,
}
var camera_focal_length: float = 50.0
var camera_clip_start: float = 0.1
var camera_clip_end: float = 1000.0

# Panel visibility (Clean Mobile View mac dinh: an het panel phu)
var show_timeline: bool = false
var show_outliner: bool = false
var show_properties: bool = false
var show_status_bar: bool = false
var show_toolbar: bool = false
var show_sidebar: bool = false
var show_adjust_last_op: bool = false
var show_nav_gizmo: bool = true

# Timeline
var is_playing: bool = false
var auto_keying: bool = false

# Outliner
var outliner_display_mode: int = 0
var outliner_search: String = ""
var outliner_filter_flags: Dictionary = {
	"selectable": false,
	"hide_viewport": true,
	"disable_viewport": false,
	"disable_render": true,
}

# Cau hinh he thong (dong bo voi preferences.tscn & PersistenceService)
var settings: Dictionary = {}


func _ready() -> void:
	settings = get_default_settings()
	set_document(SceneDocument.create_default_general(), false)


static func get_default_settings() -> Dictionary:
	return {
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
		"pause_viewport_on_fullscreen_modal": false,
	}


func set_document(new_doc: SceneDocument, emit_events: bool = true) -> void:
	document = new_doc
	selected_object_ids = []
	active_object_id = ""
	pinned_properties_object_id = ""
	is_playing = false
	if document != null and document.objects.size() > 0:
		var first_id: String = document.objects[0].id
		selected_object_ids.append(first_id)
		active_object_id = first_id
	if emit_events:
		EventBus.document_replaced.emit()
		EventBus.scene_structure_changed.emit()
		EventBus.selection_changed.emit(selected_object_ids.duplicate(), active_object_id)
		if document != null:
			EventBus.frame_range_changed.emit(document.frame_start, document.frame_end)
			EventBus.frame_changed.emit(document.frame_current)
			EventBus.world_settings_changed.emit("state_store")


func get_active_object() -> SceneDocument.SceneObjectRecord:
	if document == null or active_object_id.is_empty():
		return null
	return document.get_object(active_object_id)


func get_properties_target_object() -> SceneDocument.SceneObjectRecord:
	if document == null:
		return null
	if not pinned_properties_object_id.is_empty():
		var pinned: SceneDocument.SceneObjectRecord = document.get_object(pinned_properties_object_id)
		if pinned != null:
			return pinned
	return get_active_object()


func set_selection(new_ids: Array[String], new_active_id: String = "") -> void:
	var cleaned: Array[String] = []
	if document != null:
		for obj_id: String in new_ids:
			if document.get_object(obj_id) != null and not cleaned.has(obj_id):
				cleaned.append(obj_id)
	var resolved_active: String = new_active_id
	if not resolved_active.is_empty() and not cleaned.has(resolved_active):
		cleaned.append(resolved_active)
	if resolved_active.is_empty() and cleaned.size() > 0:
		resolved_active = cleaned[0]
	if _string_arrays_equal(selected_object_ids, cleaned) and active_object_id == resolved_active:
		return
	var old_val: Dictionary = { "ids": selected_object_ids.duplicate(), "active": active_object_id }
	selected_object_ids = cleaned
	active_object_id = resolved_active
	state_changed.emit("selection", old_val, { "ids": selected_object_ids.duplicate(), "active": active_object_id })
	EventBus.selection_changed.emit(selected_object_ids.duplicate(), active_object_id)


func clear_selection() -> void:
	var empty: Array[String] = []
	set_selection(empty, "")


func select_all_objects() -> void:
	if document == null:
		return
	var ids: Array[String] = []
	for obj: SceneDocument.SceneObjectRecord in document.objects:
		if obj.selectable and not obj.disable_viewport:
			ids.append(obj.id)
	var act: String = active_object_id if ids.has(active_object_id) else (ids[0] if ids.size() > 0 else "")
	set_selection(ids, act)


func invert_selection() -> void:
	if document == null:
		return
	var ids: Array[String] = []
	for obj: SceneDocument.SceneObjectRecord in document.objects:
		if obj.selectable and not obj.disable_viewport and not selected_object_ids.has(obj.id):
			ids.append(obj.id)
	var act: String = ids[0] if ids.size() > 0 else ""
	set_selection(ids, act)


func set_workspace(workspace_name: String) -> void:
	if active_workspace == workspace_name:
		return
	var old_val: String = active_workspace
	active_workspace = workspace_name
	state_changed.emit("active_workspace", old_val, workspace_name)
	EventBus.workspace_changed.emit(workspace_name)


func set_interaction_mode(mode_index: int) -> void:
	var clamped: int = clampi(mode_index, 0, 5)
	if interaction_mode == clamped:
		return
	var old_val: int = interaction_mode
	interaction_mode = clamped
	state_changed.emit("interaction_mode", old_val, clamped)
	EventBus.interaction_mode_changed.emit(clamped)


func set_active_tool(tool_id: String) -> void:
	if active_tool == tool_id:
		return
	var old_val: String = active_tool
	active_tool = tool_id
	state_changed.emit("active_tool", old_val, tool_id)
	EventBus.active_tool_changed.emit(tool_id)


func set_drag_mode(new_drag_mode: int) -> void:
	var clamped: int = clampi(new_drag_mode, 0, 2)
	if drag_mode == clamped:
		return
	var old_val: int = drag_mode
	drag_mode = clamped
	state_changed.emit("drag_mode", old_val, clamped)


func set_transform_option(key: String, value: Variant) -> void:
	match key:
		"orientation":
			var v: int = int(value)
			if transform_orientation == v:
				return
			transform_orientation = v
		"pivot":
			var v: int = int(value)
			if pivot_point == v:
				return
			pivot_point = v
		"snap_enabled":
			var v: bool = bool(value)
			if snap_enabled == v:
				return
			snap_enabled = v
		"snap_target":
			var v: int = int(value)
			if snap_target == v:
				return
			snap_target = v
		"proportional_enabled":
			var v: bool = bool(value)
			if proportional_enabled == v:
				return
			proportional_enabled = v
		"proportional_falloff":
			var v: int = int(value)
			if proportional_falloff == v:
				return
			proportional_falloff = v
		_:
			return
	state_changed.emit(key, null, value)
	EventBus.transform_options_changed.emit()


func set_shading_mode(mode_index: int) -> void:
	var clamped: int = clampi(mode_index, 0, 3)
	if shading_mode == clamped:
		return
	var old_val: int = shading_mode
	shading_mode = clamped
	state_changed.emit("shading_mode", old_val, clamped)
	EventBus.shading_mode_changed.emit(clamped)


func set_shading_option(option_key: String, enabled: bool) -> void:
	if bool(shading_options.get(option_key, false)) == enabled:
		return
	shading_options[option_key] = enabled
	state_changed.emit("shading_options." + option_key, not enabled, enabled)
	EventBus.shading_mode_changed.emit(shading_mode)


func set_xray_enabled(enabled: bool) -> void:
	if xray_enabled == enabled:
		return
	xray_enabled = enabled
	state_changed.emit("xray_enabled", not enabled, enabled)
	EventBus.xray_toggled.emit(enabled)


func set_gizmos_enabled(enabled: bool) -> void:
	if gizmos_enabled == enabled:
		return
	gizmos_enabled = enabled
	state_changed.emit("gizmos_enabled", not enabled, enabled)
	EventBus.gizmo_settings_changed.emit()


func set_gizmo_option(option_key: String, enabled: bool) -> void:
	if bool(gizmo_options.get(option_key, false)) == enabled:
		return
	gizmo_options[option_key] = enabled
	state_changed.emit("gizmo_options." + option_key, not enabled, enabled)
	EventBus.gizmo_settings_changed.emit()


func set_overlays_enabled(enabled: bool) -> void:
	if overlays_enabled == enabled:
		return
	overlays_enabled = enabled
	state_changed.emit("overlays_enabled", not enabled, enabled)
	EventBus.overlay_settings_changed.emit()


func set_overlay_option(option_key: String, enabled: bool) -> void:
	if bool(overlay_options.get(option_key, false)) == enabled:
		return
	overlay_options[option_key] = enabled
	state_changed.emit("overlay_options." + option_key, not enabled, enabled)
	EventBus.overlay_settings_changed.emit()


func set_camera_lens(focal_length: float, clip_start: float, clip_end: float) -> void:
	var f: float = clampf(focal_length, 10.0, 250.0)
	var cs: float = clampf(clip_start, 0.001, 10.0)
	var ce: float = clampf(clip_end, cs + 1.0, 100000.0)
	if is_equal_approx(camera_focal_length, f) and is_equal_approx(camera_clip_start, cs) and is_equal_approx(camera_clip_end, ce):
		return
	camera_focal_length = f
	camera_clip_start = cs
	camera_clip_end = ce
	EventBus.camera_settings_changed.emit()


func set_panel_visible(panel_id: String, is_visible: bool) -> void:
	match panel_id:
		"timeline":
			if show_timeline == is_visible:
				return
			show_timeline = is_visible
			EventBus.window_panel_toggled.emit(panel_id, is_visible)
		"outliner":
			if show_outliner == is_visible:
				return
			show_outliner = is_visible
			EventBus.window_panel_toggled.emit(panel_id, is_visible)
		"properties":
			if show_properties == is_visible:
				return
			show_properties = is_visible
			EventBus.window_panel_toggled.emit(panel_id, is_visible)
		"status_bar":
			if show_status_bar == is_visible:
				return
			show_status_bar = is_visible
			EventBus.window_panel_toggled.emit(panel_id, is_visible)
		"toolbar":
			if show_toolbar == is_visible:
				return
			show_toolbar = is_visible
			EventBus.drawer_toggled.emit(panel_id, is_visible)
		"sidebar":
			if show_sidebar == is_visible:
				return
			show_sidebar = is_visible
			EventBus.drawer_toggled.emit(panel_id, is_visible)
		"adjust_last_op":
			if show_adjust_last_op == is_visible:
				return
			show_adjust_last_op = is_visible
			EventBus.adjust_last_operation_visibility_requested.emit(is_visible)
		"nav_gizmo":
			if show_nav_gizmo == is_visible:
				return
			show_nav_gizmo = is_visible
			EventBus.navigation_gizmo_toggled.emit(is_visible)
		_:
			return
	state_changed.emit("panel." + panel_id, not is_visible, is_visible)


func set_current_frame(frame: int) -> void:
	if document == null:
		return
	var clamped: int = clampi(frame, document.frame_start, document.frame_end)
	if document.frame_current == clamped:
		return
	var old_val: int = document.frame_current
	document.frame_current = clamped
	state_changed.emit("frame_current", old_val, clamped)
	EventBus.frame_changed.emit(clamped)


func set_frame_range(start_frame: int, end_frame: int) -> void:
	if document == null:
		return
	var s: int = maxi(0, start_frame)
	var e: int = maxi(s + 1, end_frame)
	if document.frame_start == s and document.frame_end == e:
		return
	document.frame_start = s
	document.frame_end = e
	document.mark_dirty()
	EventBus.frame_range_changed.emit(s, e)
	var clamped: int = clampi(document.frame_current, s, e)
	if clamped != document.frame_current:
		document.frame_current = clamped
		EventBus.frame_changed.emit(clamped)


func set_playing(playing: bool) -> void:
	if is_playing == playing:
		return
	is_playing = playing
	state_changed.emit("is_playing", not playing, playing)
	EventBus.playback_state_changed.emit(playing)


func set_auto_keying(enabled: bool) -> void:
	if auto_keying == enabled:
		return
	auto_keying = enabled
	state_changed.emit("auto_keying", not enabled, enabled)
	EventBus.auto_keying_changed.emit(enabled)


func apply_settings_dict(incoming: Dictionary, emit_events: bool = true) -> void:
	var defaults: Dictionary = get_default_settings()
	var changed_keys: Array[String] = []
	for raw_key: Variant in defaults.keys():
		var key: String = str(raw_key)
		var next_val: Variant = incoming.get(key, settings.get(key, defaults[key]))
		if not settings.has(key) or settings[key] != next_val:
			settings[key] = next_val
			changed_keys.append(key)

	# Dong bo ngay cac co hien thi luoi/truc & gioi han FPS
	overlay_options["floor_grid"] = bool(settings.get("show_grid", true))
	overlay_options["axes"] = bool(settings.get("show_axes", true))
	apply_target_fps(int(settings.get("target_fps", 1)))

	if emit_events and changed_keys.size() > 0:
		EventBus.settings_changed.emit(changed_keys)
		if changed_keys.has("show_grid") or changed_keys.has("show_axes"):
			EventBus.overlay_settings_changed.emit()
		if changed_keys.has("theme_preset") or changed_keys.has("accent_color"):
			EventBus.theme_changed.emit(
				int(settings.get("theme_preset", 0)),
				get_accent_color()
			)


func export_settings_dict() -> Dictionary:
	return settings.duplicate(true)


func get_setting(key: String, fallback: Variant = null) -> Variant:
	return settings.get(key, fallback)


func set_setting(key: String, value: Variant, emit_events: bool = true) -> void:
	if settings.has(key) and settings[key] == value:
		return
	var old_val: Variant = settings.get(key, null)
	settings[key] = value
	if key == "show_grid":
		overlay_options["floor_grid"] = bool(value)
	elif key == "show_axes":
		overlay_options["axes"] = bool(value)
	elif key == "target_fps":
		apply_target_fps(int(value))
	state_changed.emit("settings." + key, old_val, value)
	if emit_events:
		var keys: Array[String] = [key]
		EventBus.settings_changed.emit(keys)
		if key == "show_grid" or key == "show_axes":
			EventBus.overlay_settings_changed.emit()
		elif key == "theme_preset" or key == "accent_color":
			EventBus.theme_changed.emit(int(settings.get("theme_preset", 0)), get_accent_color())


func get_accent_color() -> Color:
	return SceneDocument.variant_to_color(settings.get("accent_color", "#4772B3"), Color.html("#4772B3"))


func apply_target_fps(cap_index: int) -> void:
	match cap_index:
		0:
			Engine.max_fps = 30
		1:
			Engine.max_fps = 60
		_:
			Engine.max_fps = 0


func _string_arrays_equal(a: Array[String], b: Array[String]) -> bool:
	if a.size() != b.size():
		return false
	for i: int in range(a.size()):
		if a[i] != b[i]:
			return false
	return true
```

---

### 6/8. `res://src/core/command_bus.gd`
```gdscript
extends Node

# Autoload: CommandBus
# Quan ly Undo/Redo stack (RefCounted) voi gioi han max_steps va cap nhat live F9.

class UndoableCommand extends RefCounted:
	func get_command_id() -> String:
		return ""

	func get_label() -> String:
		return "Command"

	func execute() -> bool:
		return false

	func undo() -> bool:
		return false

	func redo() -> bool:
		return execute()

	func supports_adjust_last() -> bool:
		return false

	func get_adjust_params() -> Dictionary:
		return {}

	func apply_adjust_params(_params: Dictionary) -> bool:
		return false

	func can_merge_with(_other: UndoableCommand) -> bool:
		return false

	func merge_with(_other: UndoableCommand) -> bool:
		return false

	func get_memory_bytes() -> int:
		return 256


var max_steps: int = 64
var max_memory_bytes: int = 1024 * 1024 * 1024

var _undo_stack: Array[UndoableCommand] = []
var _redo_stack: Array[UndoableCommand] = []


func _ready() -> void:
	if not EventBus.settings_changed.is_connected(_on_settings_changed):
		EventBus.settings_changed.connect(_on_settings_changed)
	_sync_limits_from_state()


func _exit_tree() -> void:
	if EventBus.settings_changed.is_connected(_on_settings_changed):
		EventBus.settings_changed.disconnect(_on_settings_changed)


func _on_settings_changed(changed_keys: Array[String]) -> void:
	if changed_keys.has("undo_steps") or changed_keys.has("memory_limit_mb"):
		_sync_limits_from_state()
		_enforce_limits()
		_emit_stack_state()


func _sync_limits_from_state() -> void:
	max_steps = clampi(int(StateStore.get_setting("undo_steps", 64)), 16, 256)
	var limit_mb: int = clampi(int(StateStore.get_setting("memory_limit_mb", 1024)), 256, 8192)
	max_memory_bytes = limit_mb * 1024 * 1024


func execute_command(cmd: UndoableCommand, allow_merge: bool = false) -> bool:
	if cmd == null:
		return false
	if not cmd.execute():
		return false
	if allow_merge and _undo_stack.size() > 0:
		var top_cmd: UndoableCommand = _undo_stack[_undo_stack.size() - 1]
		if top_cmd.can_merge_with(cmd) and top_cmd.merge_with(cmd):
			_redo_stack.clear()
			_emit_after_change(top_cmd.get_label())
			return true
	_undo_stack.append(cmd)
	_redo_stack.clear()
	_enforce_limits()
	_emit_after_change(cmd.get_label())
	return true


func undo() -> bool:
	if _undo_stack.is_empty():
		return false
	var cmd: UndoableCommand = _undo_stack.pop_back() as UndoableCommand
	if cmd == null:
		return false
	var ok: bool = cmd.undo()
	if ok:
		_redo_stack.append(cmd)
		_emit_after_change("Undo: " + cmd.get_label())
	else:
		_undo_stack.append(cmd)
	return ok


func redo() -> bool:
	if _redo_stack.is_empty():
		return false
	var cmd: UndoableCommand = _redo_stack.pop_back() as UndoableCommand
	if cmd == null:
		return false
	var ok: bool = cmd.redo()
	if ok:
		_undo_stack.append(cmd)
		_enforce_limits()
		_emit_after_change("Redo: " + cmd.get_label())
	else:
		_redo_stack.append(cmd)
	return ok


func undo_to_index(target_count: int) -> bool:
	var clamped: int = clampi(target_count, 0, _undo_stack.size() + _redo_stack.size())
	var changed: bool = false
	while _undo_stack.size() > clamped:
		if not undo():
			break
		changed = true
	while _undo_stack.size() < clamped:
		if not redo():
			break
		changed = true
	return changed


func adjust_last_operation(params: Dictionary) -> bool:
	var last_cmd: UndoableCommand = get_last_adjustable_command()
	if last_cmd == null:
		return false
	# Cap nhat in-place lenh cuoi, khong day ban sao moi vao stack Undo
	var ok: bool = last_cmd.apply_adjust_params(params)
	if ok:
		EventBus.adjust_last_operation_updated.emit(
			last_cmd.get_adjust_params(),
			true,
			last_cmd.get_label()
		)
	return ok


func get_last_adjustable_command() -> UndoableCommand:
	if _undo_stack.is_empty():
		return null
	var top_cmd: UndoableCommand = _undo_stack[_undo_stack.size() - 1]
	if top_cmd != null and top_cmd.supports_adjust_last():
		return top_cmd
	return null


func can_undo() -> bool:
	return not _undo_stack.is_empty()


func can_redo() -> bool:
	return not _redo_stack.is_empty()


func get_undo_count() -> int:
	return _undo_stack.size()


func get_redo_count() -> int:
	return _redo_stack.size()


func get_undo_label() -> String:
	if _undo_stack.is_empty():
		return ""
	return _undo_stack[_undo_stack.size() - 1].get_label()


func get_redo_label() -> String:
	if _redo_stack.is_empty():
		return ""
	return _redo_stack[_redo_stack.size() - 1].get_label()


func get_history_entries() -> Array[Dictionary]:
	var entries: Array[Dictionary] = []
	for i: int in range(_undo_stack.size()):
		entries.append({
			"index": i + 1,
			"label": _undo_stack[i].get_label(),
			"is_current": i == _undo_stack.size() - 1,
			"is_undone": false,
		})
	for j: int in range(_redo_stack.size() - 1, -1, -1):
		entries.append({
			"index": _undo_stack.size() + (_redo_stack.size() - j),
			"label": _redo_stack[j].get_label(),
			"is_current": false,
			"is_undone": true,
		})
	return entries


func clear() -> void:
	_undo_stack.clear()
	_redo_stack.clear()
	_emit_stack_state()
	EventBus.adjust_last_operation_updated.emit({}, false, "")


func _enforce_limits() -> void:
	while _undo_stack.size() > max_steps:
		_undo_stack.remove_at(0)
	var total_bytes: int = 0
	for cmd: UndoableCommand in _undo_stack:
		total_bytes += cmd.get_memory_bytes()
	while _undo_stack.size() > 1 and total_bytes > max_memory_bytes:
		var removed: UndoableCommand = _undo_stack[0]
		total_bytes -= removed.get_memory_bytes()
		_undo_stack.remove_at(0)


func _emit_after_change(label: String) -> void:
	EventBus.command_executed.emit(label, can_undo(), can_redo())
	_emit_stack_state()
	var adj: UndoableCommand = get_last_adjustable_command()
	if adj != null:
		EventBus.adjust_last_operation_updated.emit(adj.get_adjust_params(), true, adj.get_label())
	else:
		EventBus.adjust_last_operation_updated.emit({}, false, "")


func _emit_stack_state() -> void:
	EventBus.command_stack_changed.emit(
		_undo_stack.size(),
		_redo_stack.size(),
		get_undo_label(),
		get_redo_label()
	)
```

---

### 7/8. `res://src/core/persistence_service.gd`
```gdscript
extends Node

# Autoload: PersistenceService
# Luu/nap cau hinh, recent projects, keymap bindings va recovery snapshot.
# Mac dinh dung JsonAtomicAdapter (user://state.json.tmp -> rename), san sang doi sang SqliteAdapter.

enum BackendMode {
	JSON_ATOMIC = 0,
	SQLITE = 1,
}

const BACKEND_CONFIG: int = BackendMode.JSON_ATOMIC
const STATE_PATH: String = "user://state.json"
const RECOVERY_PATH: String = "user://recovery_last_session.json"
const SCHEMA_PATH: String = "res://data/schemas/database.sql"


# Backend JSON Atomic Write (khong can plugin ngoai, chong hong file tren Android/Desktop)
class JsonAtomicAdapter extends RefCounted:
	var _state_path: String = STATE_PATH

	func open() -> bool:
		return true

	func load_state() -> Dictionary:
		var loaded: Dictionary = _read_json_file(_state_path)
		if not loaded.is_empty():
			return loaded
		var backup_path: String = _state_path + ".bak"
		return _read_json_file(backup_path)

	func save_state(payload: Dictionary) -> bool:
		var tmp_path: String = _state_path + ".tmp"
		var backup_path: String = _state_path + ".bak"
		var json_text: String = JSON.stringify(payload, "\t")
		var file: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
		if file == null:
			push_error("PersistenceService: Khong mo duoc file tam " + tmp_path)
			return false
		file.store_string(json_text)
		file.flush()
		var written_len: int = int(file.get_length())
		file = null
		if written_len <= 0:
			DirAccess.remove_absolute(tmp_path)
			return false
		if FileAccess.file_exists(_state_path):
			DirAccess.copy_absolute(_state_path, backup_path)
			var rm_err: Error = DirAccess.remove_absolute(_state_path)
			if rm_err != OK:
				var cp_err: Error = DirAccess.copy_absolute(tmp_path, _state_path)
				DirAccess.remove_absolute(tmp_path)
				return cp_err == OK
		var rn_err: Error = DirAccess.rename_absolute(tmp_path, _state_path)
		if rn_err != OK:
			if FileAccess.file_exists(backup_path) and not FileAccess.file_exists(_state_path):
				DirAccess.copy_absolute(backup_path, _state_path)
			return false
		return true

	func get_backend_name() -> String:
		return "JSON Atomic"

	func _read_json_file(path: String) -> Dictionary:
		if not FileAccess.file_exists(path):
			return {}
		var file: FileAccess = FileAccess.open(path, FileAccess.READ)
		if file == null:
			return {}
		var raw: String = file.get_as_text()
		file = null
		if raw.strip_edges().is_empty():
			return {}
		var parser: JSON = JSON.new()
		if parser.parse(raw) != OK:
			return {}
		if parser.data is Dictionary:
			return parser.data as Dictionary
		return {}


# Backend SQLite (tu kich hoat khi GDExtension godot-sqlite duoc cai dat)
class SqliteAdapter extends RefCounted:
	var _db: Object = null
	var _db_path: String = "user://blender_mobile.db"
	var _ready: bool = false

	func open() -> bool:
		if not ClassDB.class_exists(&"SQLite"):
			return false
		_db = ClassDB.instantiate(&"SQLite")
		if _db == null:
			return false
		_db.set("path", _db_path)
		var opened: bool = bool(_db.call("open_db"))
		if not opened:
			_db = null
			return false
		_apply_schema()
		_ready = true
		return true

	func load_state() -> Dictionary:
		if not _ready or _db == null:
			return {}
		var out: Dictionary = {
			"settings": {},
			"recent_projects": [],
			"keymap_bindings": [],
		}
		var settings_map: Dictionary = {}
		if bool(_db.call("query", "SELECT setting_key, setting_value, value_type FROM app_settings;")):
			var rows: Variant = _db.get("query_result")
			if rows is Array:
				for row_var: Variant in (rows as Array):
					if row_var is Dictionary:
						var row: Dictionary = row_var as Dictionary
						var k: String = str(row.get("setting_key", ""))
						var v: String = str(row.get("setting_value", ""))
						var t: String = str(row.get("value_type", "string"))
						settings_map[k] = _decode_setting_value(v, t)
		out["settings"] = settings_map

		var recents: Array[Dictionary] = []
		if bool(_db.call("query", "SELECT file_path, title, template_type, thumbnail_path, file_size_bytes, is_pinned, last_opened_at FROM recent_projects ORDER BY last_opened_at DESC LIMIT 50;")):
			var r_rows: Variant = _db.get("query_result")
			if r_rows is Array:
				for row_var: Variant in (r_rows as Array):
					if row_var is Dictionary:
						recents.append((row_var as Dictionary).duplicate(true))
		out["recent_projects"] = recents

		var keymaps: Array[Dictionary] = []
		if bool(_db.call("query", "SELECT preset_name, action_id, context_scope, shortcut_display, description, is_custom FROM keymap_bindings ORDER BY preset_name, context_scope, action_id;")):
			var k_rows: Variant = _db.get("query_result")
			if k_rows is Array:
				for row_var: Variant in (k_rows as Array):
					if row_var is Dictionary:
						keymaps.append((row_var as Dictionary).duplicate(true))
		out["keymap_bindings"] = keymaps
		return out

	func save_state(payload: Dictionary) -> bool:
		if not _ready or _db == null:
			return false
		var now_ts: int = int(Time.get_unix_time_from_system())
		var settings_var: Variant = payload.get("settings", {})
		if settings_var is Dictionary:
			var s_dict: Dictionary = settings_var as Dictionary
			for raw_k: Variant in s_dict.keys():
				var k: String = str(raw_k)
				var raw_v: Variant = s_dict[raw_k]
				var encoded_type: String = _detect_value_type(raw_v)
				var encoded_val: String = str(raw_v)
				_db.call(
					"query_with_bindings",
					"INSERT INTO app_settings (setting_key, setting_value, value_type, updated_at) VALUES (?, ?, ?, ?) ON CONFLICT(setting_key) DO UPDATE SET setting_value=excluded.setting_value, value_type=excluded.value_type, updated_at=excluded.updated_at;",
					[k, encoded_val, encoded_type, now_ts]
				)
		var recents_var: Variant = payload.get("recent_projects", [])
		if recents_var is Array:
			for entry_var: Variant in (recents_var as Array):
				if entry_var is Dictionary:
					var e: Dictionary = entry_var as Dictionary
					_db.call(
						"query_with_bindings",
						"INSERT INTO recent_projects (file_path, title, template_type, thumbnail_path, file_size_bytes, is_pinned, last_opened_at) VALUES (?, ?, ?, ?, ?, ?, ?) ON CONFLICT(file_path) DO UPDATE SET title=excluded.title, template_type=excluded.template_type, thumbnail_path=excluded.thumbnail_path, file_size_bytes=excluded.file_size_bytes, is_pinned=excluded.is_pinned, last_opened_at=excluded.last_opened_at;",
						[
							str(e.get("file_path", "")),
							str(e.get("title", "Untitled")),
							str(e.get("template_type", "General")),
							str(e.get("thumbnail_path", "")),
							int(e.get("file_size_bytes", 0)),
							int(e.get("is_pinned", 0)),
							int(e.get("last_opened_at", now_ts)),
						]
					)
		var kmaps_var: Variant = payload.get("keymap_bindings", [])
		if kmaps_var is Array:
			for entry_var: Variant in (kmaps_var as Array):
				if entry_var is Dictionary:
					var kmap: Dictionary = entry_var as Dictionary
					_db.call(
						"query_with_bindings",
						"INSERT INTO keymap_bindings (preset_name, action_id, context_scope, shortcut_display, description, is_custom, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?) ON CONFLICT(preset_name, action_id, context_scope) DO UPDATE SET shortcut_display=excluded.shortcut_display, description=excluded.description, is_custom=excluded.is_custom, updated_at=excluded.updated_at;",
						[
							str(kmap.get("preset_name", "Blender")),
							str(kmap.get("action_id", "")),
							str(kmap.get("context_scope", "Global")),
							str(kmap.get("shortcut_display", "")),
							str(kmap.get("description", "")),
							int(kmap.get("is_custom", 0)),
							now_ts,
						]
					)
		return true

	func get_backend_name() -> String:
		return "SQLite"

	func close() -> void:
		if _db != null and _ready:
			_db.call("close_db")
		_db = null
		_ready = false

	func _apply_schema() -> void:
		if not FileAccess.file_exists(SCHEMA_PATH):
			return
		var file: FileAccess = FileAccess.open(SCHEMA_PATH, FileAccess.READ)
		if file == null:
			return
		var sql_text: String = file.get_as_text()
		file = null
		var statements: PackedStringArray = sql_text.split(";")
		for stmt: String in statements:
			var trimmed: String = stmt.strip_edges()
			if not trimmed.is_empty():
				_db.call("query", trimmed + ";")

	func _detect_value_type(val: Variant) -> String:
		if val is bool:
			return "bool"
		if val is int:
			return "int"
		if val is float:
			return "float"
		return "string"

	func _decode_setting_value(raw: String, val_type: String) -> Variant:
		match val_type:
			"bool":
				return raw.to_lower() == "true" or raw == "1"
			"int":
				return int(raw)
			"float":
				return float(raw)
			_:
				return raw


var _active_mode: int = BACKEND_CONFIG
var _json_adapter: JsonAtomicAdapter = JsonAtomicAdapter.new()
var _sqlite_adapter: SqliteAdapter = SqliteAdapter.new()

var _settings_cache: Dictionary = {}
var _recent_projects: Array[Dictionary] = []
var _keymap_bindings: Array[Dictionary] = []
var _loaded: bool = false


func _ready() -> void:
	_init_backend(_active_mode)
	load_all()
	if not EventBus.settings_changed.is_connected(_on_settings_changed):
		EventBus.settings_changed.connect(_on_settings_changed)


func _exit_tree() -> void:
	if EventBus.settings_changed.is_connected(_on_settings_changed):
		EventBus.settings_changed.disconnect(_on_settings_changed)
	_sqlite_adapter.close()


func _on_settings_changed(_changed_keys: Array[String]) -> void:
	if not _loaded:
		return
	_settings_cache = StateStore.export_settings_dict()
	save_all()


func _init_backend(mode: int) -> void:
	if mode == BackendMode.SQLITE and _sqlite_adapter.open():
		_active_mode = BackendMode.SQLITE
	else:
		_json_adapter.open()
		_active_mode = BackendMode.JSON_ATOMIC


func switch_backend(mode: int) -> void:
	if mode == _active_mode:
		return
	_init_backend(mode)
	save_all()


func get_active_backend_name() -> String:
	if _active_mode == BackendMode.SQLITE:
		return _sqlite_adapter.get_backend_name()
	return _json_adapter.get_backend_name()


func load_all() -> void:
	var raw_state: Dictionary = {}
	if _active_mode == BackendMode.SQLITE:
		raw_state = _sqlite_adapter.load_state()
	else:
		raw_state = _json_adapter.load_state()

	_settings_cache = StateStore.get_default_settings()
	var loaded_settings: Variant = raw_state.get("settings", {})
	if loaded_settings is Dictionary:
		var s_dict: Dictionary = loaded_settings as Dictionary
		for raw_k: Variant in s_dict.keys():
			_settings_cache[str(raw_k)] = s_dict[raw_k]

	_recent_projects = []
	var loaded_recents: Variant = raw_state.get("recent_projects", [])
	if loaded_recents is Array:
		for entry_var: Variant in (loaded_recents as Array):
			if entry_var is Dictionary:
				_recent_projects.append((entry_var as Dictionary).duplicate(true))
	_sort_recent_projects()

	_keymap_bindings = []
	var loaded_kmaps: Variant = raw_state.get("keymap_bindings", [])
	if loaded_kmaps is Array:
		for entry_var: Variant in (loaded_kmaps as Array):
			if entry_var is Dictionary:
				_keymap_bindings.append((entry_var as Dictionary).duplicate(true))
	if _keymap_bindings.is_empty():
		_keymap_bindings = _build_default_keymaps()

	_loaded = true
	StateStore.apply_settings_dict(_settings_cache, true)


func save_all() -> bool:
	var payload: Dictionary = {
		"schema_version": 1,
		"settings": _settings_cache.duplicate(true),
		"recent_projects": _recent_projects.duplicate(true),
		"keymap_bindings": _keymap_bindings.duplicate(true),
	}
	if _active_mode == BackendMode.SQLITE:
		return _sqlite_adapter.save_state(payload)
	return _json_adapter.save_state(payload)


func load_settings() -> Dictionary:
	return _settings_cache.duplicate(true)


func save_settings(settings_dict: Dictionary) -> bool:
	_settings_cache = settings_dict.duplicate(true)
	return save_all()


func record_recent_project(
	file_path: String,
	title: String,
	template_type: String = "General",
	file_size_bytes: int = 0
) -> bool:
	if file_path.is_empty():
		return false
	var now_ts: int = int(Time.get_unix_time_from_system())
	var found: bool = false
	for item: Dictionary in _recent_projects:
		if str(item.get("file_path", "")) == file_path:
			item["title"] = title
			item["template_type"] = template_type
			item["file_size_bytes"] = file_size_bytes
			item["last_opened_at"] = now_ts
			found = true
			break
	if not found:
		_recent_projects.append({
			"file_path": file_path,
			"title": title,
			"template_type": template_type,
			"thumbnail_path": "",
			"file_size_bytes": file_size_bytes,
			"is_pinned": 0,
			"last_opened_at": now_ts,
		})
	_sort_recent_projects()
	if _recent_projects.size() > 30:
		_recent_projects.resize(30)
	return save_all()


func get_recent_projects(limit: int = 20) -> Array[Dictionary]:
	_sort_recent_projects()
	var out: Array[Dictionary] = []
	var max_items: int = mini(limit, _recent_projects.size())
	for i: int in range(max_items):
		out.append(_recent_projects[i].duplicate(true))
	return out


func remove_recent_project(file_path: String) -> bool:
	var idx: int = -1
	for i: int in range(_recent_projects.size()):
		if str(_recent_projects[i].get("file_path", "")) == file_path:
			idx = i
			break
	if idx == -1:
		return false
	_recent_projects.remove_at(idx)
	return save_all()


func get_keymap_bindings(preset_name: String, search_query: String = "") -> Array[Dictionary]:
	var q: String = search_query.strip_edges().to_lower()
	var out: Array[Dictionary] = []
	for item: Dictionary in _keymap_bindings:
		if str(item.get("preset_name", "")) != preset_name:
			continue
		if not q.is_empty():
			var hay: String = (
				str(item.get("action_id", "")) + " " +
				str(item.get("context_scope", "")) + " " +
				str(item.get("shortcut_display", "")) + " " +
				str(item.get("description", ""))
			).to_lower()
			if not hay.contains(q):
				continue
		out.append(item.duplicate(true))
	return out


func set_keymap_binding(
	preset_name: String,
	action_id: String,
	context_scope: String,
	shortcut_display: String
) -> bool:
	for item: Dictionary in _keymap_bindings:
		if (
			str(item.get("preset_name", "")) == preset_name and
			str(item.get("action_id", "")) == action_id and
			str(item.get("context_scope", "")) == context_scope
		):
			item["shortcut_display"] = shortcut_display
			item["is_custom"] = 1
			return save_all()
	_keymap_bindings.append({
		"preset_name": preset_name,
		"action_id": action_id,
		"context_scope": context_scope,
		"shortcut_display": shortcut_display,
		"description": "",
		"is_custom": 1,
	})
	return save_all()


func reset_keymap_preset(preset_name: String) -> bool:
	for i: int in range(_keymap_bindings.size() - 1, -1, -1):
		if str(_keymap_bindings[i].get("preset_name", "")) == preset_name:
			_keymap_bindings.remove_at(i)
	var defaults: Array[Dictionary] = _build_default_keymaps()
	for entry: Dictionary in defaults:
		if str(entry.get("preset_name", "")) == preset_name:
			_keymap_bindings.append(entry)
	return save_all()


func save_recovery_snapshot(doc: SceneDocument) -> bool:
	if doc == null:
		return false
	var tmp_path: String = RECOVERY_PATH + ".tmp"
	var payload: Dictionary = {
		"saved_at": int(Time.get_unix_time_from_system()),
		"document": doc.to_dict(),
	}
	var file: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
	if file == null:
		return false
	file.store_string(JSON.stringify(payload, "\t"))
	file.flush()
	file = null
	if FileAccess.file_exists(RECOVERY_PATH):
		DirAccess.remove_absolute(RECOVERY_PATH)
	return DirAccess.rename_absolute(tmp_path, RECOVERY_PATH) == OK


func has_recovery_snapshot() -> bool:
	return FileAccess.file_exists(RECOVERY_PATH)


func load_recovery_snapshot() -> Dictionary:
	if not FileAccess.file_exists(RECOVERY_PATH):
		return { "ok": false, "error": "No recovery snapshot found.", "document": null }
	var file: FileAccess = FileAccess.open(RECOVERY_PATH, FileAccess.READ)
	if file == null:
		return { "ok": false, "error": "Cannot open recovery file.", "document": null }
	var raw: String = file.get_as_text()
	file = null
	var parser: JSON = JSON.new()
	if parser.parse(raw) != OK or not (parser.data is Dictionary):
		return { "ok": false, "error": "Corrupted recovery snapshot.", "document": null }
	var root_dict: Dictionary = parser.data as Dictionary
	var doc_var: Variant = root_dict.get("document", {})
	if not (doc_var is Dictionary):
		return { "ok": false, "error": "Missing document payload in recovery snapshot.", "document": null }
	var doc: SceneDocument = SceneDocument.from_dict(doc_var as Dictionary)
	doc.dirty = true
	return {
		"ok": true,
		"error": "",
		"saved_at": int(root_dict.get("saved_at", 0)),
		"document": doc,
	}


func _sort_recent_projects() -> void:
	_recent_projects.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		var pin_a: int = int(a.get("is_pinned", 0))
		var pin_b: int = int(b.get("is_pinned", 0))
		if pin_a != pin_b:
			return pin_a > pin_b
		return int(a.get("last_opened_at", 0)) > int(b.get("last_opened_at", 0))
	)


func _build_default_keymaps() -> Array[Dictionary]:
	return [
		{ "preset_name": "Blender", "action_id": "view.orbit", "context_scope": "3D Viewport", "shortcut_display": "MMB Drag", "description": "Orbit camera", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "view.pan", "context_scope": "3D Viewport", "shortcut_display": "Shift + MMB Drag", "description": "Pan camera", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "view.zoom", "context_scope": "3D Viewport", "shortcut_display": "Mouse Wheel", "description": "Zoom camera", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "view.frame_selected", "context_scope": "3D Viewport", "shortcut_display": "Numpad .", "description": "Frame selected object", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "transform.move", "context_scope": "Object Mode", "shortcut_display": "G", "description": "Move selection", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "transform.rotate", "context_scope": "Object Mode", "shortcut_display": "R", "description": "Rotate selection", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "transform.scale", "context_scope": "Object Mode", "shortcut_display": "S", "description": "Scale selection", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "object.add_menu", "context_scope": "3D Viewport", "shortcut_display": "Shift + A", "description": "Add primitive menu", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "object.duplicate", "context_scope": "Object Mode", "shortcut_display": "Shift + D", "description": "Duplicate selection", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "object.delete", "context_scope": "Object Mode", "shortcut_display": "X", "description": "Delete selection", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "edit.undo", "context_scope": "Global", "shortcut_display": "Ctrl + Z", "description": "Undo", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "edit.redo", "context_scope": "Global", "shortcut_display": "Ctrl + Shift + Z", "description": "Redo", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "edit.adjust_last_op", "context_scope": "3D Viewport", "shortcut_display": "F9", "description": "Adjust last operation", "is_custom": 0 },
		{ "preset_name": "Blender", "action_id": "timeline.play_toggle", "context_scope": "Timeline", "shortcut_display": "Space", "description": "Play / Pause", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "view.orbit", "context_scope": "3D Viewport", "shortcut_display": "Alt + LMB Drag", "description": "Orbit camera", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "view.pan", "context_scope": "3D Viewport", "shortcut_display": "Alt + MMB Drag", "description": "Pan camera", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "view.zoom", "context_scope": "3D Viewport", "shortcut_display": "Alt + RMB Drag", "description": "Zoom camera", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "transform.move", "context_scope": "Object Mode", "shortcut_display": "W", "description": "Move tool", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "transform.rotate", "context_scope": "Object Mode", "shortcut_display": "E", "description": "Rotate tool", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "transform.scale", "context_scope": "Object Mode", "shortcut_display": "R", "description": "Scale tool", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "view.frame_selected", "context_scope": "3D Viewport", "shortcut_display": "F", "description": "Frame selected", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "edit.undo", "context_scope": "Global", "shortcut_display": "Ctrl + Z", "description": "Undo", "is_custom": 0 },
		{ "preset_name": "Industry", "action_id": "edit.redo", "context_scope": "Global", "shortcut_display": "Ctrl + Y", "description": "Redo", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "view.orbit", "context_scope": "3D Viewport", "shortcut_display": "1-Finger Drag", "description": "Orbit camera", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "view.pan", "context_scope": "3D Viewport", "shortcut_display": "2-Finger Drag", "description": "Pan camera", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "view.zoom", "context_scope": "3D Viewport", "shortcut_display": "2-Finger Pinch", "description": "Pinch zoom", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "select.pick", "context_scope": "3D Viewport", "shortcut_display": "Tap", "description": "Select object", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "menu.context", "context_scope": "3D Viewport", "shortcut_display": "Long Press", "description": "Context menu", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "transform.gizmo_drag", "context_scope": "Object Mode", "shortcut_display": "Drag Handle", "description": "Transform with gizmo", "is_custom": 0 },
		{ "preset_name": "MobileTouch", "action_id": "edit.undo", "context_scope": "Global", "shortcut_display": "Edit -> Undo", "description": "Undo last action", "is_custom": 0 },
	]
```

---

### 8/8. `res://src/core/theme_builder.gd`
```gdscript
class_name ThemeBuilder
extends RefCounted

# Tao Theme dong bo tu res://data/tokens/design_tokens.json cho Blender Dark / Light / High Contrast.

const TOKENS_PATH: String = "res://data/tokens/design_tokens.json"

static var _cached_tokens: Dictionary = {}


static func get_tokens() -> Dictionary:
	if not _cached_tokens.is_empty():
		return _cached_tokens
	var loaded: Dictionary = _load_tokens_from_json()
	if not loaded.is_empty():
		_cached_tokens = loaded
	else:
		_cached_tokens = _get_fallback_tokens()
	return _cached_tokens


static func clear_cache() -> void:
	_cached_tokens = {}


static func get_palette(preset_id: int = 0, accent_override: Color = Color(0.0, 0.0, 0.0, 0.0)) -> Dictionary:
	var tokens: Dictionary = get_tokens()
	var palettes: Dictionary = _as_dict(tokens.get("palettes", {}))
	var key: String = "blender_dark"
	if preset_id == 1:
		key = "blender_light"
	elif preset_id == 2:
		key = "high_contrast"
	var raw_palette: Dictionary = _as_dict(palettes.get(key, {}))
	if raw_palette.is_empty():
		raw_palette = _as_dict(_get_fallback_tokens()["palettes"]["blender_dark"])

	var out: Dictionary = {}
	for k: Variant in raw_palette.keys():
		var name_str: String = str(k)
		out[name_str] = SceneDocument.variant_to_color(raw_palette[k], Color.MAGENTA)

	if accent_override.a > 0.01:
		out["accent"] = accent_override
		out["accent_hover"] = accent_override.lightened(0.14)
		out["accent_pressed"] = accent_override.darkened(0.16)
	return out


static func get_metric_int(key: String, fallback: int) -> int:
	var metrics: Dictionary = _as_dict(get_tokens().get("metrics", {}))
	return int(metrics.get(key, fallback))


static func get_semantic_color(key: String, fallback: Color = Color.WHITE) -> Color:
	var sem: Dictionary = _as_dict(get_tokens().get("semantic", {}))
	return SceneDocument.variant_to_color(sem.get(key, fallback), fallback)


static func build_theme(preset_id: int = 0, accent_override: Color = Color(0.0, 0.0, 0.0, 0.0)) -> Theme:
	var tokens: Dictionary = get_tokens()
	var metrics: Dictionary = _as_dict(tokens.get("metrics", {}))
	var font_sizes: Dictionary = _as_dict(tokens.get("font_sizes", {}))
	var pal: Dictionary = get_palette(preset_id, accent_override)

	var radius_sm: int = int(metrics.get("corner_radius_sm", 4))
	var radius_md: int = int(metrics.get("corner_radius_md", 6))
	var radius_lg: int = int(metrics.get("corner_radius_lg", 8))
	var border_w: int = int(metrics.get("border_width_px", 1))
	var scrollbar_px: int = int(metrics.get("scrollbar_size_dp", 8))
	var split_sep: int = int(metrics.get("split_separation_dp", 6))
	var body_font: int = int(font_sizes.get("body", 13))
	var small_font: int = int(font_sizes.get("small", 12))

	var theme: Theme = Theme.new()
	theme.default_font_size = body_font

	# Co ban: Label
	theme.set_color("font_color", "Label", pal["text_primary"])
	theme.set_color("font_shadow_color", "Label", Color(0.0, 0.0, 0.0, 0.0))
	theme.set_font_size("font_size", "Label", body_font)

	# Panel & PanelContainer
	var panel_sb: StyleBoxFlat = _make_box(pal["bg_panel"], pal["border"], border_w, 0, 0.0, 0.0, 0.0, 0.0)
	theme.set_stylebox("panel", "Panel", panel_sb)
	theme.set_stylebox("panel", "PanelContainer", panel_sb)

	# Variations dung chung cho TopBar / Header / Card
	var header_margin: Dictionary = _as_dict(metrics.get("header_content_margin", {}))
	var header_sb: StyleBoxFlat = _make_box(
		pal["bg_panel"],
		pal["border"],
		0,
		0,
		float(header_margin.get("left", 4)),
		float(header_margin.get("top", 2)),
		float(header_margin.get("right", 4)),
		float(header_margin.get("bottom", 2))
	)
	header_sb.border_width_bottom = border_w
	theme.set_type_variation("HeaderPanel", "PanelContainer")
	theme.set_stylebox("panel", "HeaderPanel", header_sb)

	var dark_bar_sb: StyleBoxFlat = _make_box(pal["bg_dark_bar"], pal["border"], 0, 0, 4.0, 2.0, 4.0, 2.0)
	dark_bar_sb.border_width_bottom = border_w
	theme.set_type_variation("DarkBarPanel", "PanelContainer")
	theme.set_stylebox("panel", "DarkBarPanel", dark_bar_sb)

	var card_pad: Dictionary = _as_dict(metrics.get("card_padding", {}))
	var card_sb: StyleBoxFlat = _make_box(
		pal["bg_card"],
		pal["border"],
		border_w,
		radius_md,
		float(card_pad.get("left", 10)),
		float(card_pad.get("top", 8)),
		float(card_pad.get("right", 10)),
		float(card_pad.get("bottom", 8))
	)
	theme.set_type_variation("CardPanel", "PanelContainer")
	theme.set_stylebox("panel", "CardPanel", card_sb)

	# Button / MenuButton / OptionButton
	var btn_pad: Dictionary = _as_dict(metrics.get("button_padding", {}))
	var pad_l: float = float(btn_pad.get("left", 8))
	var pad_t: float = float(btn_pad.get("top", 4))
	var pad_r: float = float(btn_pad.get("right", 8))
	var pad_b: float = float(btn_pad.get("bottom", 4))

	var btn_normal: StyleBoxFlat = _make_box(pal["bg_card"], pal["border"], border_w, radius_sm, pad_l, pad_t, pad_r, pad_b)
	var btn_hover: StyleBoxFlat = _make_box(pal["bg_hover"], pal["border_strong"], border_w, radius_sm, pad_l, pad_t, pad_r, pad_b)
	var btn_pressed: StyleBoxFlat = _make_box(pal["accent"], pal["accent_hover"], border_w, radius_sm, pad_l, pad_t, pad_r, pad_b)
	var btn_disabled: StyleBoxFlat = _make_box(pal["bg_disabled"], pal["border"], border_w, radius_sm, pad_l, pad_t, pad_r, pad_b)
	var btn_focus: StyleBoxFlat = _make_box(Color(0.0, 0.0, 0.0, 0.0), pal["accent"], border_w, radius_sm, pad_l, pad_t, pad_r, pad_b)

	for btn_type: String in ["Button", "MenuButton", "OptionButton"]:
		theme.set_stylebox("normal", btn_type, btn_normal)
		theme.set_stylebox("hover", btn_type, btn_hover)
		theme.set_stylebox("pressed", btn_type, btn_pressed)
		theme.set_stylebox("disabled", btn_type, btn_disabled)
		theme.set_stylebox("focus", btn_type, btn_focus)
		theme.set_color("font_color", btn_type, pal["text_primary"])
		theme.set_color("font_hover_color", btn_type, pal["text_primary"])
		theme.set_color("font_pressed_color", btn_type, Color.WHITE)
		theme.set_color("font_disabled_color", btn_type, pal["text_disabled"])
		theme.set_color("icon_normal_color", btn_type, pal["text_primary"])
		theme.set_color("icon_hover_color", btn_type, Color.WHITE)
		theme.set_color("icon_pressed_color", btn_type, Color.WHITE)
		theme.set_color("icon_disabled_color", btn_type, pal["text_disabled"])
		theme.set_constant("h_separation", btn_type, 6)
		theme.set_font_size("font_size", btn_type, body_font)

	# Nut phang cho Header / TopBar
	var flat_normal: StyleBoxFlat = _make_box(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 6.0, 2.0, 6.0, 2.0)
	var flat_hover: StyleBoxFlat = _make_box(pal["bg_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 6.0, 2.0, 6.0, 2.0)
	theme.set_type_variation("FlatHeaderButton", "Button")
	theme.set_stylebox("normal", "FlatHeaderButton", flat_normal)
	theme.set_stylebox("hover", "FlatHeaderButton", flat_hover)
	theme.set_stylebox("pressed", "FlatHeaderButton", btn_pressed)
	theme.set_stylebox("focus", "FlatHeaderButton", btn_focus)

	# CheckBox
	theme.set_stylebox("normal", "CheckBox", flat_normal)
	theme.set_stylebox("hover", "CheckBox", flat_hover)
	theme.set_stylebox("pressed", "CheckBox", flat_normal)
	theme.set_stylebox("hover_pressed", "CheckBox", flat_hover)
	theme.set_stylebox("focus", "CheckBox", btn_focus)
	theme.set_color("font_color", "CheckBox", pal["text_primary"])
	theme.set_color("font_hover_color", "CheckBox", pal["text_primary"])
	theme.set_color("font_pressed_color", "CheckBox", pal["text_primary"])
	theme.set_constant("h_separation", "CheckBox", 8)

	# LineEdit & SpinBox
	var input_normal: StyleBoxFlat = _make_box(pal["bg_input"], pal["border"], border_w, radius_sm, 8.0, 4.0, 8.0, 4.0)
	var input_focus: StyleBoxFlat = _make_box(pal["bg_input"], pal["accent"], border_w, radius_sm, 8.0, 4.0, 8.0, 4.0)
	var input_read_only: StyleBoxFlat = _make_box(pal["bg_disabled"], pal["border"], border_w, radius_sm, 8.0, 4.0, 8.0, 4.0)
	theme.set_stylebox("normal", "LineEdit", input_normal)
	theme.set_stylebox("focus", "LineEdit", input_focus)
	theme.set_stylebox("read_only", "LineEdit", input_read_only)
	theme.set_color("font_color", "LineEdit", pal["text_primary"])
	theme.set_color("font_placeholder_color", "LineEdit", pal["text_disabled"])
	theme.set_color("caret_color", "LineEdit", pal["accent"])
	theme.set_color("selection_color", "LineEdit", Color(pal["accent"].r, pal["accent"].g, pal["accent"].b, 0.45))

	# PopupMenu
	var popup_sb: StyleBoxFlat = _make_box(pal["bg_dark_bar"], pal["border_strong"], border_w, radius_md, 4.0, 4.0, 4.0, 4.0)
	popup_sb.shadow_color = pal["shadow"]
	popup_sb.shadow_size = 8
	var popup_hover: StyleBoxFlat = _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 6.0, 4.0, 6.0, 4.0)
	theme.set_stylebox("panel", "PopupMenu", popup_sb)
	theme.set_stylebox("hover", "PopupMenu", popup_hover)
	theme.set_color("font_color", "PopupMenu", pal["text_primary"])
	theme.set_color("font_hover_color", "PopupMenu", Color.WHITE)
	theme.set_color("font_disabled_color", "PopupMenu", pal["text_disabled"])
	theme.set_color("font_separator_color", "PopupMenu", pal["text_secondary"])
	theme.set_constant("v_separation", "PopupMenu", 10)
	theme.set_constant("item_start_padding", "PopupMenu", 8)
	theme.set_constant("item_end_padding", "PopupMenu", 8)
	theme.set_font_size("font_size", "PopupMenu", body_font)

	# TabContainer & TabBar
	var tab_panel: StyleBoxFlat = _make_box(pal["bg_panel"], pal["border"], border_w, 0, 6.0, 6.0, 6.0, 6.0)
	var tab_bar_bg: StyleBoxFlat = _make_box(pal["bg_dark_bar"], pal["border"], 0, 0, 0.0, 0.0, 0.0, 0.0)
	var tab_sel: StyleBoxFlat = _make_box(pal["bg_panel"], pal["accent"], 0, radius_sm, 10.0, 6.0, 10.0, 6.0)
	tab_sel.border_width_top = 2
	var tab_unsel: StyleBoxFlat = _make_box(pal["bg_dark_bar"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 10.0, 6.0, 10.0, 6.0)
	var tab_hov: StyleBoxFlat = _make_box(pal["bg_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 10.0, 6.0, 10.0, 6.0)
	for tab_type: String in ["TabContainer", "TabBar"]:
		theme.set_stylebox("panel", tab_type, tab_panel)
		theme.set_stylebox("tabbar_background", tab_type, tab_bar_bg)
		theme.set_stylebox("tab_selected", tab_type, tab_sel)
		theme.set_stylebox("tab_unselected", tab_type, tab_unsel)
		theme.set_stylebox("tab_hovered", tab_type, tab_hov)
		theme.set_color("font_selected_color", tab_type, pal["text_primary"])
		theme.set_color("font_unselected_color", tab_type, pal["text_secondary"])
		theme.set_color("font_hovered_color", tab_type, pal["text_primary"])

	# Tree & ItemList
	var list_panel: StyleBoxFlat = _make_box(pal["bg_input"], pal["border"], border_w, radius_sm, 4.0, 4.0, 4.0, 4.0)
	var item_sel: StyleBoxFlat = _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 4.0, 3.0, 4.0, 3.0)
	var item_hov: StyleBoxFlat = _make_box(pal["bg_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 4.0, 3.0, 4.0, 3.0)
	theme.set_stylebox("panel", "Tree", list_panel)
	theme.set_stylebox("selected", "Tree", item_sel)
	theme.set_stylebox("selected_focus", "Tree", item_sel)
	theme.set_color("font_color", "Tree", pal["text_primary"])
	theme.set_color("font_selected_color", "Tree", Color.WHITE)
	theme.set_constant("v_separation", "Tree", 8)
	theme.set_constant("item_margin", "Tree", 16)

	theme.set_stylebox("panel", "ItemList", list_panel)
	theme.set_stylebox("selected", "ItemList", item_sel)
	theme.set_stylebox("selected_focus", "ItemList", item_sel)
	theme.set_stylebox("hovered", "ItemList", item_hov)
	theme.set_color("font_color", "ItemList", pal["text_primary"])
	theme.set_color("font_selected_color", "ItemList", Color.WHITE)
	theme.set_constant("v_separation", "ItemList", 8)

	# HSlider & VSlider
	var slider_track_h: StyleBoxFlat = _make_box(pal["bg_input"], pal["border"], border_w, radius_sm, 0.0, 4.0, 0.0, 4.0)
	var slider_fill_h: StyleBoxFlat = _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, 4.0, 0.0, 4.0)
	var slider_fill_hi_h: StyleBoxFlat = _make_box(pal["accent_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, 4.0, 0.0, 4.0)
	theme.set_stylebox("slider", "HSlider", slider_track_h)
	theme.set_stylebox("grabber_area", "HSlider", slider_fill_h)
	theme.set_stylebox("grabber_area_highlight", "HSlider", slider_fill_hi_h)

	var slider_track_v: StyleBoxFlat = _make_box(pal["bg_input"], pal["border"], border_w, radius_sm, 4.0, 0.0, 4.0, 0.0)
	var slider_fill_v: StyleBoxFlat = _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 4.0, 0.0, 4.0, 0.0)
	var slider_fill_hi_v: StyleBoxFlat = _make_box(pal["accent_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 4.0, 0.0, 4.0, 0.0)
	theme.set_stylebox("slider", "VSlider", slider_track_v)
	theme.set_stylebox("grabber_area", "VSlider", slider_fill_v)
	theme.set_stylebox("grabber_area_highlight", "VSlider", slider_fill_hi_v)

	# ScrollBar 8dp touch-friendly
	var half_scroll: float = float(scrollbar_px) / 2.0
	var v_scroll_track: StyleBoxFlat = _make_box(pal["scrollbar_track"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, half_scroll, 0.0, half_scroll, 0.0)
	var v_scroll_grab: StyleBoxFlat = _make_box(pal["scrollbar_grabber"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, half_scroll, 0.0, half_scroll, 0.0)
	var v_scroll_hov: StyleBoxFlat = _make_box(pal["scrollbar_grabber_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, half_scroll, 0.0, half_scroll, 0.0)
	theme.set_stylebox("scroll", "VScrollBar", v_scroll_track)
	theme.set_stylebox("scroll_focus", "VScrollBar", v_scroll_track)
	theme.set_stylebox("grabber", "VScrollBar", v_scroll_grab)
	theme.set_stylebox("grabber_highlight", "VScrollBar", v_scroll_hov)
	theme.set_stylebox("grabber_pressed", "VScrollBar", _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, half_scroll, 0.0, half_scroll, 0.0))

	var h_scroll_track: StyleBoxFlat = _make_box(pal["scrollbar_track"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, half_scroll, 0.0, half_scroll)
	var h_scroll_grab: StyleBoxFlat = _make_box(pal["scrollbar_grabber"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, half_scroll, 0.0, half_scroll)
	var h_scroll_hov: StyleBoxFlat = _make_box(pal["scrollbar_grabber_hover"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, half_scroll, 0.0, half_scroll)
	theme.set_stylebox("scroll", "HScrollBar", h_scroll_track)
	theme.set_stylebox("scroll_focus", "HScrollBar", h_scroll_track)
	theme.set_stylebox("grabber", "HScrollBar", h_scroll_grab)
	theme.set_stylebox("grabber_highlight", "HScrollBar", h_scroll_hov)
	theme.set_stylebox("grabber_pressed", "HScrollBar", _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, half_scroll, 0.0, half_scroll))

	# Separator & SplitContainer
	var sep_sb: StyleBoxLine = StyleBoxLine.new()
	sep_sb.color = pal["border"]
	sep_sb.thickness = 1
	theme.set_stylebox("separator", "HSeparator", sep_sb)
	var vsep_sb: StyleBoxLine = StyleBoxLine.new()
	vsep_sb.color = pal["border"]
	vsep_sb.thickness = 1
	vsep_sb.vertical = true
	theme.set_stylebox("separator", "VSeparator", vsep_sb)

	var split_bg: StyleBoxFlat = _make_box(pal["bg_dark_bar"], Color(0.0, 0.0, 0.0, 0.0), 0, 0, 0.0, 0.0, 0.0, 0.0)
	theme.set_stylebox("split_bar_background", "HSplitContainer", split_bg)
	theme.set_stylebox("split_bar_background", "VSplitContainer", split_bg)
	theme.set_constant("separation", "HSplitContainer", split_sep)
	theme.set_constant("separation", "VSplitContainer", split_sep)
	theme.set_constant("autohide", "HSplitContainer", 0)
	theme.set_constant("autohide", "VSplitContainer", 0)

	# ProgressBar
	var prog_bg: StyleBoxFlat = _make_box(pal["bg_input"], pal["border"], border_w, radius_sm, 2.0, 2.0, 2.0, 2.0)
	var prog_fill: StyleBoxFlat = _make_box(pal["accent"], Color(0.0, 0.0, 0.0, 0.0), 0, radius_sm, 0.0, 0.0, 0.0, 0.0)
	theme.set_stylebox("background", "ProgressBar", prog_bg)
	theme.set_stylebox("fill", "ProgressBar", prog_fill)
	theme.set_color("font_color", "ProgressBar", pal["text_primary"])
	theme.set_font_size("font_size", "ProgressBar", small_font)

	# Tooltip
	var tip_sb: StyleBoxFlat = _make_box(pal["bg_dark_bar"], pal["border_strong"], border_w, radius_lg, 10.0, 8.0, 10.0, 8.0)
	tip_sb.shadow_color = pal["shadow"]
	tip_sb.shadow_size = 6
	theme.set_stylebox("panel", "TooltipPanel", tip_sb)
	theme.set_color("font_color", "TooltipLabel", pal["text_primary"])
	theme.set_font_size("font_size", "TooltipLabel", small_font)

	return theme


static func _make_box(
	bg: Color,
	border: Color,
	border_width: int,
	radius: int,
	margin_l: float,
	margin_t: float,
	margin_r: float,
	margin_b: float
) -> StyleBoxFlat:
	var sb: StyleBoxFlat = StyleBoxFlat.new()
	sb.bg_color = bg
	sb.border_color = border
	sb.border_width_left = border_width
	sb.border_width_top = border_width
	sb.border_width_right = border_width
	sb.border_width_bottom = border_width
	sb.corner_radius_top_left = radius
	sb.corner_radius_top_right = radius
	sb.corner_radius_bottom_right = radius
	sb.corner_radius_bottom_left = radius
	sb.content_margin_left = margin_l
	sb.content_margin_top = margin_t
	sb.content_margin_right = margin_r
	sb.content_margin_bottom = margin_b
	return sb


static func _as_dict(raw: Variant) -> Dictionary:
	if raw is Dictionary:
		return raw as Dictionary
	return {}


static func _load_tokens_from_json() -> Dictionary:
	# Uu tien ResourceLoader de tuong thich ban export Android APK
	if ResourceLoader.exists(TOKENS_PATH):
		var res: Resource = ResourceLoader.load(TOKENS_PATH)
		if res is JSON:
			var parsed_res: Variant = (res as JSON).data
			if parsed_res is Dictionary:
				return parsed_res as Dictionary
	if FileAccess.file_exists(TOKENS_PATH):
		var file: FileAccess = FileAccess.open(TOKENS_PATH, FileAccess.READ)
		if file != null:
			var text: String = file.get_as_text()
			file = null
			var parser: JSON = JSON.new()
			if parser.parse(text) == OK and parser.data is Dictionary:
				return parser.data as Dictionary
	return {}


static func _get_fallback_tokens() -> Dictionary:
	return {
		"metrics": {
			"touch_target_min_dp": 44,
			"header_height_dp": 48,
			"header_content_margin": { "left": 4, "top": 2, "right": 4, "bottom": 2 },
			"card_padding": { "left": 10, "top": 8, "right": 10, "bottom": 8 },
			"button_padding": { "left": 8, "top": 4, "right": 8, "bottom": 4 },
			"scrollbar_size_dp": 8,
			"scroll_deadzone_px": 8,
			"split_separation_dp": 6,
			"corner_radius_sm": 4,
			"corner_radius_md": 6,
			"corner_radius_lg": 8,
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

---

### Tự kiểm toán chéo Lô 1
- **Static typing 100% Godot 4.8:** Đã kiểm tra không có biến untyped, không dùng `:=` trên `Variant` (`JSON.parse`, `Dictionary.get`), không có chia nguyên vô ý (`float(scrollbar_px) / 2.0`).
- **Tránh lỗi xung đột Autoload Godot 4:** 4 script Autoload (`event_bus.gd`, `state_store.gd`, `command_bus.gd`, `persistence_service.gd`) không khai báo `class_name` trùng singleton.
- **Không kế thừa inner class cùng script:** `JsonAtomicAdapter` và `SqliteAdapter` đều `extends RefCounted` trực tiếp; 3 record trong `SceneDocument` đều `extends RefCounted` trực tiếp.
- **Atomic write & recovery:** Cả `SceneDocument.save_to_file()` và `JsonAtomicAdapter.save_state()` đều ghi `.tmp` → `flush()` → đóng file → ghi đè an toàn kèm `.bak` fallback cho Windows/Android.
- **Không vi phạm rule cấm:** Zero `"""..."""`, zero `OS.alert()`, zero emoji.
- **Lưu ý Export Android:** `ThemeBuilder` ưu tiên `ResourceLoader.load()` cho `design_tokens.json` (và có fallback nội bộ); khi xuất APK cần thêm `*.json, *.sql` vào `include_filter` của export preset.

---

### Cần bạn cung cấp để tiến hành Lô 2 (Services + Commands + Viewport 3D Core)
Hãy gửi tiếp phần còn lại của `project_bundle.txt` bắt đầu từ `res://scenes/ui/properties.tscn` (gồm 9 scene: phần cuối `properties.tscn`, `status_bar.tscn`, `timeline.tscn`, `top_bar.tscn`, `viewport.tscn`, `viewport_header.tscn`, `toolbar.tscn`, `sidebar.tscn`, `adjust_last_operation.tscn`), và xác nhận nhanh:
1. Bạn muốn **giữ `gl_compatibility`** (như `project.godot` hiện tại) hay chuyển sang **`mobile`** (như `Godot4.8.md`)?
2. Có giữ nguyên cấu trúc thực tế của `tooltip.tscn` (`Margin/Content/{Title, Description, Divider, Shortcut}`) khi bind ở Lô 3 không?
