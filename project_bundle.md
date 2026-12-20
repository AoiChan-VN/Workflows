# Godot Project Bundle: AOI-Studio

- **Generated:** 2026-12-20 15:24:26
- **Engine:** Godot 4.8-stable (official)
- **Files bundled:** 18 (122.6 KB, 4224 lines)
- **Files filtered out:** 2

## Included Files (Priority Order)
```text
res://project.godot  (1.1 KB, 47 lines)
res://data/schemas/database.sql  (5.0 KB, 100 lines)
res://data/tokens/design_tokens.json  (2.8 KB, 125 lines)
res://scenes/blender_ui.tscn  (3.1 KB, 103 lines)
res://scenes/ui/modals/context_menu.tscn  (1.0 KB, 43 lines)
res://scenes/ui/modals/preferences.tscn  (19.6 KB, 663 lines)
res://scenes/ui/modals/splash_screen.tscn  (4.2 KB, 143 lines)
res://scenes/ui/modals/tooltip.tscn  (1.3 KB, 44 lines)
res://scenes/ui/outliner.tscn  (3.0 KB, 106 lines)
res://scenes/ui/properties.tscn  (33.8 KB, 1128 lines)
res://scenes/ui/status_bar.tscn  (1.2 KB, 51 lines)
res://scenes/ui/timeline.tscn  (4.3 KB, 147 lines)
res://scenes/ui/top_bar.tscn  (7.4 KB, 266 lines)
res://scenes/ui/viewport/adjust_last_operation.tscn  (3.3 KB, 139 lines)
res://scenes/ui/viewport/sidebar.tscn  (9.8 KB, 377 lines)
res://scenes/ui/viewport/toolbar.tscn  (3.1 KB, 113 lines)
res://scenes/ui/viewport/viewport.tscn  (8.0 KB, 247 lines)
res://scenes/ui/viewport/viewport_header.tscn  (10.5 KB, 382 lines)
```

## Filtered Out Summary
`.import`: 1, `.svg`: 1

---

## res://project.godot
<!-- 1.1 KB | 47 lines -->
```ini
; Engine configuration file.
; It's best edited using the editor UI and not directly,
; since the parameters that go here are not all obvious.
;
; Format:
;   [section] ; section goes between []
;   param=value ; assign values to parameters

config_version=5

[application]

config/name="AOI-Studio"
config/description="Ứng dụng chỉnh sửa mô hình 3D."
config/version="1.0.0"
run/main_scene="res://scenes/blender_ui.tscn"
config/features=PackedStringArray("4.8", "GL Compatibility")
config/icon="res://icon.svg"

[display]

window/size/viewport_width=1920
window/size/viewport_height=1080
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=4

[gui]

timers/tooltip_delay_sec=0.35

[input_devices]

pointing/android/enable_long_press_as_right_click=true
joypads/ignore_joypad_on_unfocused_application=true

[physics]

3d/physics_engine="Jolt Physics"

[rendering]

rendering_device/driver.windows="d3d12"
renderer/rendering_method="gl_compatibility"
renderer/rendering_method.mobile="gl_compatibility"
lights_and_shadows/multi_bounce_occlusion/enabled=true

```


## res://data/schemas/database.sql
<!-- 5.0 KB | 100 lines -->
```sql
-- Schema SQLite AOIStudio 3D Mobile (v1.0.0)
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


## res://data/tokens/design_tokens.json
<!-- 2.8 KB | 125 lines -->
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


## res://scenes/blender_ui.tscn
<!-- 3.1 KB | 103 lines -->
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


## res://scenes/ui/modals/context_menu.tscn
<!-- 1.0 KB | 43 lines -->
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


## res://scenes/ui/modals/preferences.tscn
<!-- 19.6 KB | 663 lines -->
```ini
[gd_scene format=3]

[sub_resource type="ButtonGroup" id="ButtonGroup_categories"]

[node name="Preferences" type="Control"]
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
color = Color(0, 0, 0, 0.55)

[node name="Center" type="CenterContainer" parent="."]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Dialog" type="PanelContainer" parent="Center"]
custom_minimum_size = Vector2(760, 500)
layout_mode = 2

[node name="Body" type="VBoxContainer" parent="Center/Dialog"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Bar" type="HBoxContainer" parent="Center/Dialog/Body"]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Title" type="Label" parent="Center/Dialog/Body/Bar"]
layout_mode = 2
size_flags_horizontal = 3
text = "Preferences"
vertical_alignment = 1

[node name="Save" type="Button" parent="Center/Dialog/Body/Bar"]
custom_minimum_size = Vector2(88, 44)
layout_mode = 2
tooltip_text = "Lưu cấu hình hiện tại vào SQLite."
focus_mode = 0
text = "Save"

[node name="Close" type="Button" parent="Center/Dialog/Body/Bar"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Đóng cửa sổ Preferences."
focus_mode = 0
text = "X"

[node name="Split" type="HSplitContainer" parent="Center/Dialog/Body"]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

[node name="Categories" type="VBoxContainer" parent="Center/Dialog/Body/Split"]
custom_minimum_size = Vector2(160, 0)
layout_mode = 2
theme_override_constants/separation = 2

[node name="Interface" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_pressed = true
button_group = SubResource("ButtonGroup_categories")
text = "Interface"
alignment = 0

[node name="Themes" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "Themes"
alignment = 0

[node name="Viewport" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "Viewport"
alignment = 0

[node name="Input" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "Input"
alignment = 0

[node name="Navigation" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "Navigation"
alignment = 0

[node name="Keymap" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "Keymap"
alignment = 0

[node name="System" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "System"
alignment = 0

[node name="SaveLoad" type="Button" parent="Center/Dialog/Body/Split/Categories"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_categories")
text = "Save & Load"
alignment = 0

[node name="Pages" type="TabContainer" parent="Center/Dialog/Body/Split"]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
current_tab = 0
tabs_visible = false

[node name="Interface" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 0

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/Interface"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/Interface/Content"]
layout_mode = 2
text = "Interface"

[node name="Scale" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Interface/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Interface/Content/Scale"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Resolution Scale"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/Interface/Content/Scale"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 0.75
max_value = 2.0
step = 0.05
value = 1.0

[node name="Language" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Interface/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Interface/Content/Language"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Language"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Center/Dialog/Body/Split/Pages/Interface/Content/Language"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 2
popup/item_0/text = "English"
popup/item_0/id = 0
popup/item_1/text = "Tiếng Việt"
popup/item_1/id = 1

[node name="Tooltips" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Interface/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Show Tooltips"

[node name="SafeArea" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Interface/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Respect Mobile Safe Area"

[node name="Themes" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 1

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/Themes"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/Themes/Content"]
layout_mode = 2
text = "Themes"

[node name="Preset" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Themes/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Themes/Content/Preset"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Preset"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Center/Dialog/Body/Split/Pages/Themes/Content/Preset"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "Blender Dark"
popup/item_0/id = 0
popup/item_1/text = "Blender Light"
popup/item_1/id = 1
popup/item_2/text = "High Contrast"
popup/item_2/id = 2

[node name="Accent" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Themes/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Themes/Content/Accent"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Accent Color"
vertical_alignment = 1

[node name="Picker" type="ColorPickerButton" parent="Center/Dialog/Body/Split/Pages/Themes/Content/Accent"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
color = Color(0.278431, 0.447059, 0.701961, 1)
edit_alpha = false

[node name="Viewport" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 2

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/Viewport"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/Viewport/Content"]
layout_mode = 2
text = "Viewport"

[node name="AntiAliasing" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Viewport/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Viewport/Content/AntiAliasing"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Anti-Aliasing"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Center/Dialog/Body/Split/Pages/Viewport/Content/AntiAliasing"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 1
item_count = 3
popup/item_0/text = "Disabled"
popup/item_0/id = 0
popup/item_1/text = "2x MSAA"
popup/item_1/id = 1
popup/item_2/text = "4x MSAA"
popup/item_2/id = 2

[node name="ShowGrid" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Viewport/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Show Floor Grid"

[node name="ShowAxes" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Viewport/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Show World Axes"

[node name="Input" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 3

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/Input"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/Input/Content"]
layout_mode = 2
text = "Input"

[node name="EmulateMouse" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Input/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Emulate 3-Button Mouse"

[node name="DragThreshold" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Input/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Input/Content/DragThreshold"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Drag Threshold"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/Input/Content/DragThreshold"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 4.0
max_value = 32.0
value = 8.0
rounded = true
suffix = " px"

[node name="DoubleTapMs" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Input/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Input/Content/DoubleTapMs"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Double Tap"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/Input/Content/DoubleTapMs"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 150.0
max_value = 600.0
step = 10.0
value = 300.0
rounded = true
suffix = " ms"

[node name="Navigation" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 4

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/Navigation"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/Navigation/Content"]
layout_mode = 2
text = "Navigation"

[node name="OrbitMethod" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Navigation/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Navigation/Content/OrbitMethod"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Orbit Method"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Center/Dialog/Body/Split/Pages/Navigation/Content/OrbitMethod"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 2
popup/item_0/text = "Turntable"
popup/item_0/id = 0
popup/item_1/text = "Trackball"
popup/item_1/id = 1

[node name="OrbitSensitivity" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Navigation/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Navigation/Content/OrbitSensitivity"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Sensitivity"
vertical_alignment = 1

[node name="Value" type="HSlider" parent="Center/Dialog/Body/Split/Pages/Navigation/Content/OrbitSensitivity"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 0.1
max_value = 3.0
step = 0.05
value = 1.0

[node name="ZoomToCursor" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Navigation/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Zoom to Pointer Position"

[node name="InvertZoom" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/Navigation/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Invert Pinch / Zoom Direction"

[node name="Keymap" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 5

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/Keymap"]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/Keymap/Content"]
layout_mode = 2
text = "Keymap"

[node name="Preset" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/Keymap/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/Keymap/Content/Preset"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Preset"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Center/Dialog/Body/Split/Pages/Keymap/Content/Preset"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "Blender"
popup/item_0/id = 0
popup/item_1/text = "Industry"
popup/item_1/id = 1
popup/item_2/text = "MobileTouch"
popup/item_2/id = 2

[node name="Search" type="LineEdit" parent="Center/Dialog/Body/Split/Pages/Keymap/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
placeholder_text = "Search action or shortcut..."
clear_button_enabled = true

[node name="Bindings" type="Tree" parent="Center/Dialog/Body/Split/Pages/Keymap/Content"]
custom_minimum_size = Vector2(0, 220)
layout_mode = 2
size_flags_vertical = 3
columns = 3
hide_root = true
select_mode = 1

[node name="System" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 6

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/System"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/System/Content"]
layout_mode = 2
text = "System"

[node name="UndoSteps" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/System/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/System/Content/UndoSteps"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Undo Steps"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/System/Content/UndoSteps"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 16.0
max_value = 256.0
value = 64.0
rounded = true

[node name="MemoryLimit" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/System/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/System/Content/MemoryLimit"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Memory Limit"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/System/Content/MemoryLimit"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 256.0
max_value = 8192.0
step = 128.0
value = 1024.0
rounded = true
suffix = " MB"

[node name="FrameCap" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/System/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/System/Content/FrameCap"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Target FPS"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Center/Dialog/Body/Split/Pages/System/Content/FrameCap"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 1
item_count = 3
popup/item_0/text = "30 FPS"
popup/item_0/id = 0
popup/item_1/text = "60 FPS"
popup/item_1/id = 1
popup/item_2/text = "Unlimited"
popup/item_2/id = 2

[node name="SaveLoad" type="ScrollContainer" parent="Center/Dialog/Body/Split/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 7

[node name="Content" type="VBoxContainer" parent="Center/Dialog/Body/Split/Pages/SaveLoad"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content"]
layout_mode = 2
text = "Save & Load"

[node name="AutoSave" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Auto Save"

[node name="Interval" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content/Interval"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Timer"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content/Interval"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 1.0
max_value = 30.0
value = 2.0
rounded = true
suffix = " min"

[node name="BackupCount" type="HBoxContainer" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content/BackupCount"]
custom_minimum_size = Vector2(140, 0)
layout_mode = 2
text = "Save Versions"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content/BackupCount"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
max_value = 10.0
value = 2.0
rounded = true

[node name="LoadUI" type="CheckBox" parent="Center/Dialog/Body/Split/Pages/SaveLoad/Content"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Load UI Layout with Project"
```


## res://scenes/ui/modals/splash_screen.tscn
<!-- 4.2 KB | 143 lines -->
```ini
[gd_scene format=3 uid="uid://c7h12xlvtalgr"]

[node name="SplashScreen" type="Control" unique_id=1881280015]
layout_mode = 3
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Backdrop" type="ColorRect" parent="." unique_id=57810474]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
color = Color(0, 0, 0, 0.65)

[node name="Center" type="CenterContainer" parent="." unique_id=310949808]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Card" type="PanelContainer" parent="Center" unique_id=596406231]
custom_minimum_size = Vector2(500, 432)
layout_mode = 2

[node name="Body" type="VBoxContainer" parent="Center/Card" unique_id=1677197942]
layout_mode = 2
theme_override_constants/separation = 12

[node name="Banner" type="PanelContainer" parent="Center/Card/Body" unique_id=539705930]
custom_minimum_size = Vector2(0, 140)
layout_mode = 2

[node name="Info" type="VBoxContainer" parent="Center/Card/Body/Banner" unique_id=909170050]
layout_mode = 2
alignment = 1

[node name="Title" type="Label" parent="Center/Card/Body/Banner/Info" unique_id=1931261613]
layout_mode = 2
text = "Blender 3D Mobile"
horizontal_alignment = 1

[node name="Version" type="Label" parent="Center/Card/Body/Banner/Info" unique_id=196105594]
layout_mode = 2
text = "v0.1.0 — AOIVerse"
horizontal_alignment = 1

[node name="Columns" type="HBoxContainer" parent="Center/Card/Body" unique_id=1319389873]
layout_mode = 2
size_flags_vertical = 3
theme_override_constants/separation = 16

[node name="NewFile" type="VBoxContainer" parent="Center/Card/Body/Columns" unique_id=1534304036]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Center/Card/Body/Columns/NewFile" unique_id=633082583]
layout_mode = 2
text = "New File"

[node name="General" type="Button" parent="Center/Card/Body/Columns/NewFile" unique_id=1997931549]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "General"
alignment = 0

[node name="Sculpting" type="Button" parent="Center/Card/Body/Columns/NewFile" unique_id=1718676196]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Sculpting"
alignment = 0

[node name="TwoDAnimation" type="Button" parent="Center/Card/Body/Columns/NewFile" unique_id=1288294084]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "2D Animation"
alignment = 0

[node name="VFX" type="Button" parent="Center/Card/Body/Columns/NewFile" unique_id=1429180325]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "VFX"
alignment = 0

[node name="Recent" type="VBoxContainer" parent="Center/Card/Body/Columns" unique_id=248643594]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Center/Card/Body/Columns/Recent" unique_id=1461324391]
layout_mode = 2
text = "Recent Files"

[node name="List" type="ItemList" parent="Center/Card/Body/Columns/Recent" unique_id=961381634]
custom_minimum_size = Vector2(0, 120)
layout_mode = 2
size_flags_vertical = 3

[node name="Open" type="Button" parent="Center/Card/Body/Columns/Recent" unique_id=976862074]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Open..."

[node name="Recover" type="Button" parent="Center/Card/Body/Columns/Recent" unique_id=1956642554]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Recover Last Session"

[node name="Footer" type="HBoxContainer" parent="Center/Card/Body" unique_id=563443994]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Website" type="Button" parent="Center/Card/Body/Footer" unique_id=1282370022]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
text = "Documentation"
flat = true

[node name="ReleaseNotes" type="Button" parent="Center/Card/Body/Footer" unique_id=772826027]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
text = "Release Notes"
flat = true

```


## res://scenes/ui/modals/tooltip.tscn
<!-- 1.3 KB | 44 lines -->
```ini
[gd_scene format=3 uid="uid://dt78w8jx1t3q0"]

[node name="Tooltip" type="PanelContainer" unique_id=2064192631]
custom_minimum_size = Vector2(240, 0)
offset_right = 240.0
offset_bottom = 96.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Margin" type="MarginContainer" parent="." unique_id=1778220258]
layout_mode = 2
mouse_filter = 2
theme_override_constants/margin_left = 10
theme_override_constants/margin_top = 8
theme_override_constants/margin_right = 10
theme_override_constants/margin_bottom = 8

[node name="Content" type="VBoxContainer" parent="Margin" unique_id=106638105]
layout_mode = 2
mouse_filter = 2
theme_override_constants/separation = 4

[node name="Title" type="Label" parent="Margin/Content" unique_id=2018968784]
layout_mode = 2
text = "Move"
vertical_alignment = 1

[node name="Description" type="Label" parent="Margin/Content" unique_id=1558322913]
custom_minimum_size = Vector2(220, 0)
layout_mode = 2
text = "Di chuyển đối tượng hoặc đỉnh đang chọn theo trục tọa độ."
vertical_alignment = 1
autowrap_mode = 3

[node name="Divider" type="HSeparator" parent="Margin/Content" unique_id=924541201]
layout_mode = 2
mouse_filter = 2

[node name="Shortcut" type="Label" parent="Margin/Content" unique_id=1063225881]
layout_mode = 2
text = "Phím tắt: G  |  Chạm: Kéo mũi tên Gizmo"
vertical_alignment = 1

```


## res://scenes/ui/outliner.tscn
<!-- 3.0 KB | 106 lines -->
```ini
[gd_scene format=3 uid="uid://d4bllx51gfvob"]

[node name="Outliner" type="VBoxContainer" unique_id=310298874]
custom_minimum_size = Vector2(0, 160)
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 0

[node name="Header" type="PanelContainer" parent="." unique_id=1913940707]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2

[node name="Scroll" type="ScrollContainer" parent="Header" unique_id=870282291]
layout_mode = 2
vertical_scroll_mode = 0
scroll_deadzone = 8

[node name="Items" type="HBoxContainer" parent="Header/Scroll" unique_id=1468565946]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 4

[node name="EditorType" type="OptionButton" parent="Header/Scroll/Items" unique_id=2078380438]
custom_minimum_size = Vector2(112, 44)
layout_mode = 2
tooltip_text = "Chuyển loại trình soạn thảo."
focus_mode = 0
selected = 2
item_count = 4
popup/item_0/text = "3D Viewport"
popup/item_0/id = 0
popup/item_1/text = "Timeline"
popup/item_1/id = 1
popup/item_2/text = "Outliner"
popup/item_2/id = 2
popup/item_3/text = "Properties"
popup/item_3/id = 3

[node name="DisplayMode" type="OptionButton" parent="Header/Scroll/Items" unique_id=950865667]
custom_minimum_size = Vector2(116, 44)
layout_mode = 2
tooltip_text = "Chế độ hiển thị cây dữ liệu Scene."
focus_mode = 0
selected = 0
item_count = 4
popup/item_0/text = "View Layer"
popup/item_0/id = 0
popup/item_1/text = "Scenes"
popup/item_1/id = 1
popup/item_2/text = "Data API"
popup/item_2/id = 2
popup/item_3/text = "Orphan Data"
popup/item_3/id = 3

[node name="Search" type="LineEdit" parent="Header/Scroll/Items" unique_id=1325751916]
custom_minimum_size = Vector2(120, 44)
layout_mode = 2
size_flags_horizontal = 3
placeholder_text = "Search..."
clear_button_enabled = true

[node name="Filter" type="MenuButton" parent="Header/Scroll/Items" unique_id=709334823]
custom_minimum_size = Vector2(52, 44)
layout_mode = 2
tooltip_text = "Bộ lọc cột hạn chế (Restriction Toggles)."
focus_mode = 0
text = "Fltr"
flat = false
item_count = 4
popup/item_0/text = "Selectable"
popup/item_0/checkable = 1
popup/item_0/id = 0
popup/item_1/text = "Hide in Viewport"
popup/item_1/checkable = 1
popup/item_1/checked = true
popup/item_1/id = 1
popup/item_2/text = "Disable in Viewport"
popup/item_2/checkable = 1
popup/item_2/id = 2
popup/item_3/text = "Disable in Renders"
popup/item_3/checkable = 1
popup/item_3/checked = true
popup/item_3/id = 3

[node name="NewCollection" type="Button" parent="Header/Scroll/Items" unique_id=1438795961]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tạo Collection mới."
focus_mode = 0
text = "+C"

[node name="Objects" type="Tree" parent="." unique_id=1696890664]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
columns = 3
allow_rmb_select = true
hide_root = true
select_mode = 2

```


## res://scenes/ui/properties.tscn
<!-- 33.8 KB | 1128 lines -->
```ini
[gd_scene format=3 uid="uid://deo5g7v1wvnh5"]

[sub_resource type="ButtonGroup" id="ButtonGroup_tabs"]

[node name="Properties" type="VBoxContainer" unique_id=616088556]
custom_minimum_size = Vector2(0, 200)
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 0

[node name="Header" type="PanelContainer" parent="." unique_id=278083578]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2

[node name="Scroll" type="ScrollContainer" parent="Header" unique_id=389026025]
layout_mode = 2
vertical_scroll_mode = 0
scroll_deadzone = 8

[node name="Items" type="HBoxContainer" parent="Header/Scroll" unique_id=407934360]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 4

[node name="EditorType" type="OptionButton" parent="Header/Scroll/Items" unique_id=1901222368]
custom_minimum_size = Vector2(116, 44)
layout_mode = 2
tooltip_text = "Chuyển loại trình soạn thảo."
focus_mode = 0
selected = 3
item_count = 4
popup/item_0/text = "3D Viewport"
popup/item_0/id = 0
popup/item_1/text = "Timeline"
popup/item_1/id = 1
popup/item_2/text = "Outliner"
popup/item_2/id = 2
popup/item_3/text = "Properties"
popup/item_3/id = 3

[node name="Search" type="LineEdit" parent="Header/Scroll/Items" unique_id=1929678081]
custom_minimum_size = Vector2(100, 44)
layout_mode = 2
size_flags_horizontal = 3
placeholder_text = "Filter..."
clear_button_enabled = true

[node name="Pin" type="Button" parent="Header/Scroll/Items" unique_id=194663677]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Ghim đối tượng hiện tại."
focus_mode = 0
toggle_mode = true
text = "Pin"

[node name="Body" type="HBoxContainer" parent="." unique_id=145334217]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 4

[node name="Rail" type="ScrollContainer" parent="Body" unique_id=155382532]
custom_minimum_size = Vector2(52, 0)
layout_mode = 2
horizontal_scroll_mode = 0

[node name="Tabs" type="VBoxContainer" parent="Body/Rail" unique_id=2013959804]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Tool" type="Button" parent="Body/Rail/Tabs" unique_id=1916418570]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Active Tool and Workspace settings"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Tool"

[node name="Render" type="Button" parent="Body/Rail/Tabs" unique_id=1759691117]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Render Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Rnd"

[node name="Output" type="Button" parent="Body/Rail/Tabs" unique_id=1986910020]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Output Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Out"

[node name="ViewLayer" type="Button" parent="Body/Rail/Tabs" unique_id=1310601851]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "View Layer Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "VLy"

[node name="Scene" type="Button" parent="Body/Rail/Tabs" unique_id=1765706434]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Scene Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Scn"

[node name="World" type="Button" parent="Body/Rail/Tabs" unique_id=405073829]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "World Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Wld"

[node name="Collection" type="Button" parent="Body/Rail/Tabs" unique_id=1848766369]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Collection Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Col"

[node name="Object" type="Button" parent="Body/Rail/Tabs" unique_id=1858969758]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Object Properties"
focus_mode = 0
toggle_mode = true
button_pressed = true
button_group = SubResource("ButtonGroup_tabs")
text = "Obj"

[node name="Modifiers" type="Button" parent="Body/Rail/Tabs" unique_id=1439659972]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Modifier Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Mod"

[node name="Particles" type="Button" parent="Body/Rail/Tabs" unique_id=427698031]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Particle Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Prt"

[node name="Physics" type="Button" parent="Body/Rail/Tabs" unique_id=79606804]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Physics Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Phy"

[node name="Constraints" type="Button" parent="Body/Rail/Tabs" unique_id=1478424613]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Object Constraint Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Cns"

[node name="Data" type="Button" parent="Body/Rail/Tabs" unique_id=580149711]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Object Data Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Dat"

[node name="Material" type="Button" parent="Body/Rail/Tabs" unique_id=2021738314]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Material Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Mat"

[node name="Texture" type="Button" parent="Body/Rail/Tabs" unique_id=1622964579]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Texture Properties"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tabs")
text = "Tex"

[node name="Pages" type="TabContainer" parent="Body" unique_id=1702516619]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
current_tab = 7
tabs_visible = false

[node name="Tool" type="ScrollContainer" parent="Body/Pages" unique_id=1767588301]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 0

[node name="Content" type="VBoxContainer" parent="Body/Pages/Tool" unique_id=904253640]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Tool/Content" unique_id=1677687543]
layout_mode = 2
text = "Active Tool"

[node name="Drag" type="HBoxContainer" parent="Body/Pages/Tool/Content" unique_id=465960800]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Tool/Content/Drag" unique_id=56485126]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Drag"
vertical_alignment = 1

[node name="Mode" type="OptionButton" parent="Body/Pages/Tool/Content/Drag" unique_id=1653759691]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "Tweak"
popup/item_0/id = 0
popup/item_1/text = "Select Box"
popup/item_1/id = 1
popup/item_2/text = "Active Tool"
popup/item_2/id = 2

[node name="Render" type="ScrollContainer" parent="Body/Pages" unique_id=216710953]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 1

[node name="Content" type="VBoxContainer" parent="Body/Pages/Render" unique_id=850517758]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Render/Content" unique_id=2104590591]
layout_mode = 2
text = "Render"

[node name="Engine" type="HBoxContainer" parent="Body/Pages/Render/Content" unique_id=1382758626]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Render/Content/Engine" unique_id=1850211837]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Engine"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Body/Pages/Render/Content/Engine" unique_id=1457865090]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "EEVEE"
popup/item_0/id = 0
popup/item_1/text = "Cycles"
popup/item_1/id = 1
popup/item_2/text = "Workbench"
popup/item_2/id = 2

[node name="Sampling" type="VBoxContainer" parent="Body/Pages/Render/Content" unique_id=260247978]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Samples" type="HBoxContainer" parent="Body/Pages/Render/Content/Sampling" unique_id=22795223]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Render/Content/Sampling/Samples" unique_id=2118011653]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Samples"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Body/Pages/Render/Content/Sampling/Samples" unique_id=1396551746]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 1.0
max_value = 4096.0
value = 64.0
rounded = true

[node name="Denoiser" type="HBoxContainer" parent="Body/Pages/Render/Content/Sampling" unique_id=1736914610]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Render/Content/Sampling/Denoiser" unique_id=1476879383]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Denoiser"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Body/Pages/Render/Content/Sampling/Denoiser" unique_id=1540617844]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 2
item_count = 3
popup/item_0/text = "None"
popup/item_0/id = 0
popup/item_1/text = "OpenImageDenoise"
popup/item_1/id = 1
popup/item_2/text = "Fast Mobile"
popup/item_2/id = 2

[node name="Output" type="ScrollContainer" parent="Body/Pages" unique_id=124744350]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 2

[node name="Content" type="VBoxContainer" parent="Body/Pages/Output" unique_id=138855818]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Output/Content" unique_id=561470720]
layout_mode = 2
text = "Output"

[node name="Format" type="VBoxContainer" parent="Body/Pages/Output/Content" unique_id=596447407]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Resolution" type="VBoxContainer" parent="Body/Pages/Output/Content/Format" unique_id=1397673648]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Output/Content/Format/Resolution" unique_id=167906942]
layout_mode = 2
text = "Resolution"

[node name="X" type="SpinBox" parent="Body/Pages/Output/Content/Format/Resolution" unique_id=794723451]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = 64.0
max_value = 8192.0
value = 1920.0
rounded = true
prefix = "X"
suffix = " px"

[node name="Y" type="SpinBox" parent="Body/Pages/Output/Content/Format/Resolution" unique_id=1900453792]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = 64.0
max_value = 8192.0
value = 1080.0
rounded = true
prefix = "Y"
suffix = " px"

[node name="Scale" type="SpinBox" parent="Body/Pages/Output/Content/Format/Resolution" unique_id=1690352297]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = 10.0
max_value = 200.0
value = 100.0
rounded = true
prefix = "%"

[node name="FileType" type="HBoxContainer" parent="Body/Pages/Output/Content/Format" unique_id=79432848]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Output/Content/Format/FileType" unique_id=1490957362]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Format"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Body/Pages/Output/Content/Format/FileType" unique_id=628594414]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 4
popup/item_0/text = "PNG"
popup/item_0/id = 0
popup/item_1/text = "JPEG"
popup/item_1/id = 1
popup/item_2/text = "WebP"
popup/item_2/id = 2
popup/item_3/text = "OpenEXR"
popup/item_3/id = 3

[node name="ViewLayer" type="ScrollContainer" parent="Body/Pages" unique_id=615865048]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 3

[node name="Content" type="VBoxContainer" parent="Body/Pages/ViewLayer" unique_id=1322849569]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/ViewLayer/Content" unique_id=1620248808]
layout_mode = 2
text = "View Layer"

[node name="Passes" type="VBoxContainer" parent="Body/Pages/ViewLayer/Content" unique_id=355289725]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/ViewLayer/Content/Passes" unique_id=1951034327]
layout_mode = 2
text = "Passes"

[node name="Combined" type="CheckBox" parent="Body/Pages/ViewLayer/Content/Passes" unique_id=1387525920]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Combined"

[node name="Depth" type="CheckBox" parent="Body/Pages/ViewLayer/Content/Passes" unique_id=1771463044]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Z (Depth)"

[node name="Normal" type="CheckBox" parent="Body/Pages/ViewLayer/Content/Passes" unique_id=1824181645]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Normal"

[node name="Mist" type="CheckBox" parent="Body/Pages/ViewLayer/Content/Passes" unique_id=443462156]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Mist"

[node name="Scene" type="ScrollContainer" parent="Body/Pages" unique_id=200739199]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 4

[node name="Content" type="VBoxContainer" parent="Body/Pages/Scene" unique_id=169271365]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Scene/Content" unique_id=827022379]
layout_mode = 2
text = "Scene"

[node name="Units" type="VBoxContainer" parent="Body/Pages/Scene/Content" unique_id=1104280045]
layout_mode = 2
theme_override_constants/separation = 6

[node name="System" type="HBoxContainer" parent="Body/Pages/Scene/Content/Units" unique_id=1971908727]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Scene/Content/Units/System" unique_id=1223794402]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Units"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Body/Pages/Scene/Content/Units/System" unique_id=346456471]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "Metric"
popup/item_0/id = 0
popup/item_1/text = "Imperial"
popup/item_1/id = 1
popup/item_2/text = "None"
popup/item_2/id = 2

[node name="Scale" type="HBoxContainer" parent="Body/Pages/Scene/Content/Units" unique_id=1401779618]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Scene/Content/Units/Scale" unique_id=970483829]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Unit Scale"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Body/Pages/Scene/Content/Units/Scale" unique_id=1043030077]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 0.001
max_value = 1000.0
step = 0.01
value = 1.001

[node name="Gravity" type="VBoxContainer" parent="Body/Pages/Scene/Content" unique_id=1125508069]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Toggle" type="CheckBox" parent="Body/Pages/Scene/Content/Gravity" unique_id=210120594]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Gravity"

[node name="Z" type="SpinBox" parent="Body/Pages/Scene/Content/Gravity" unique_id=1913942755]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -100.0
step = 0.01
value = -9.810000000000002
prefix = "Z"
suffix = " m/s²"

[node name="World" type="ScrollContainer" parent="Body/Pages" unique_id=970487759]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 5

[node name="Content" type="VBoxContainer" parent="Body/Pages/World" unique_id=534324975]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/World/Content" unique_id=1770211441]
layout_mode = 2
text = "World"

[node name="Background" type="VBoxContainer" parent="Body/Pages/World/Content" unique_id=8041029]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Color" type="HBoxContainer" parent="Body/Pages/World/Content/Background" unique_id=1493491932]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/World/Content/Background/Color" unique_id=1983184860]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Color"
vertical_alignment = 1

[node name="Picker" type="ColorPickerButton" parent="Body/Pages/World/Content/Background/Color" unique_id=2139944352]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
color = Color(0.24, 0.24, 0.24, 1)
edit_alpha = false

[node name="Strength" type="HBoxContainer" parent="Body/Pages/World/Content/Background" unique_id=1137273517]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/World/Content/Background/Strength" unique_id=1435483740]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Strength"
vertical_alignment = 1

[node name="Value" type="HSlider" parent="Body/Pages/World/Content/Background/Strength" unique_id=735563517]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
max_value = 5.0
step = 0.05
value = 1.0

[node name="Collection" type="ScrollContainer" parent="Body/Pages" unique_id=1039566747]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 6

[node name="Content" type="VBoxContainer" parent="Body/Pages/Collection" unique_id=1235546825]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Collection/Content" unique_id=1493925338]
layout_mode = 2
text = "Collection"

[node name="Name" type="LineEdit" parent="Body/Pages/Collection/Content" unique_id=1185452351]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
text = "Collection"
placeholder_text = "Collection Name"

[node name="Exclude" type="CheckBox" parent="Body/Pages/Collection/Content" unique_id=834284015]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Exclude from View Layer"

[node name="Holdout" type="CheckBox" parent="Body/Pages/Collection/Content" unique_id=700779876]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Holdout"

[node name="Selectable" type="CheckBox" parent="Body/Pages/Collection/Content" unique_id=940354581]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Selectable"

[node name="Object" type="ScrollContainer" parent="Body/Pages" unique_id=922681560]
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 7

[node name="Content" type="VBoxContainer" parent="Body/Pages/Object" unique_id=337652721]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Object/Content" unique_id=1011192366]
layout_mode = 2
text = "Object"

[node name="Name" type="LineEdit" parent="Body/Pages/Object/Content" unique_id=1523611917]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
text = "Cube"
placeholder_text = "Object Name"

[node name="Transform" type="VBoxContainer" parent="Body/Pages/Object/Content" unique_id=1646216208]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Location" type="VBoxContainer" parent="Body/Pages/Object/Content/Transform" unique_id=185599529]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Object/Content/Transform/Location" unique_id=252459717]
layout_mode = 2
text = "Location"

[node name="X" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Location" unique_id=969661559]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "X"
suffix = " m"

[node name="Y" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Location" unique_id=1234155628]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "Y"
suffix = " m"

[node name="Z" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Location" unique_id=1090277683]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "Z"
suffix = " m"

[node name="Rotation" type="VBoxContainer" parent="Body/Pages/Object/Content/Transform" unique_id=487301133]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Object/Content/Transform/Rotation" unique_id=42787156]
layout_mode = 2
text = "Rotation"

[node name="X" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Rotation" unique_id=2090092468]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -360.0
max_value = 360.0
step = 0.1
allow_greater = true
allow_lesser = true
prefix = "X"
suffix = "°"

[node name="Y" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Rotation" unique_id=262174194]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -360.0
max_value = 360.0
step = 0.1
allow_greater = true
allow_lesser = true
prefix = "Y"
suffix = "°"

[node name="Z" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Rotation" unique_id=2130649018]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -360.0
max_value = 360.0
step = 0.1
allow_greater = true
allow_lesser = true
prefix = "Z"
suffix = "°"

[node name="Scale" type="VBoxContainer" parent="Body/Pages/Object/Content/Transform" unique_id=1830998435]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Object/Content/Transform/Scale" unique_id=494917209]
layout_mode = 2
text = "Scale"

[node name="X" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Scale" unique_id=1951019988]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -1000.0
max_value = 1000.0
step = 0.01
value = 1.0
allow_greater = true
allow_lesser = true
prefix = "X"

[node name="Y" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Scale" unique_id=295260716]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -1000.0
max_value = 1000.0
step = 0.01
value = 1.0
allow_greater = true
allow_lesser = true
prefix = "Y"

[node name="Z" type="SpinBox" parent="Body/Pages/Object/Content/Transform/Scale" unique_id=18035201]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -1000.0
max_value = 1000.0
step = 0.01
value = 1.0
allow_greater = true
allow_lesser = true
prefix = "Z"

[node name="Visibility" type="VBoxContainer" parent="Body/Pages/Object/Content" unique_id=998870934]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Object/Content/Visibility" unique_id=1456801441]
layout_mode = 2
text = "Visibility"

[node name="ShowViewport" type="CheckBox" parent="Body/Pages/Object/Content/Visibility" unique_id=1516790690]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Show in Viewports"

[node name="ShowRender" type="CheckBox" parent="Body/Pages/Object/Content/Visibility" unique_id=144404329]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Show in Renders"

[node name="Modifiers" type="ScrollContainer" parent="Body/Pages" unique_id=1661340199]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 8

[node name="Content" type="VBoxContainer" parent="Body/Pages/Modifiers" unique_id=834226334]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Modifiers/Content" unique_id=136011304]
layout_mode = 2
text = "Modifiers"

[node name="Add" type="MenuButton" parent="Body/Pages/Modifiers/Content" unique_id=1012971961]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Add Modifier"
flat = false
item_count = 5
popup/item_0/text = "Subdivision Surface"
popup/item_0/id = 0
popup/item_1/text = "Mirror"
popup/item_1/id = 1
popup/item_2/text = "Solidify"
popup/item_2/id = 2
popup/item_3/text = "Bevel"
popup/item_3/id = 3
popup/item_4/text = "Array"
popup/item_4/id = 4

[node name="Stack" type="VBoxContainer" parent="Body/Pages/Modifiers/Content" unique_id=1753833986]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Particles" type="ScrollContainer" parent="Body/Pages" unique_id=336803385]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 9

[node name="Content" type="VBoxContainer" parent="Body/Pages/Particles" unique_id=1970626181]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Particles/Content" unique_id=380734573]
layout_mode = 2
text = "Particles"

[node name="Add" type="Button" parent="Body/Pages/Particles/Content" unique_id=1059769906]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Add Slot"

[node name="Stack" type="VBoxContainer" parent="Body/Pages/Particles/Content" unique_id=561085825]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Physics" type="ScrollContainer" parent="Body/Pages" unique_id=2086063950]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 10

[node name="Content" type="VBoxContainer" parent="Body/Pages/Physics" unique_id=427255958]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Physics/Content" unique_id=50305527]
layout_mode = 2
text = "Physics"

[node name="Add" type="MenuButton" parent="Body/Pages/Physics/Content" unique_id=139309013]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Enable Physics"
flat = false
item_count = 4
popup/item_0/text = "Rigid Body"
popup/item_0/id = 0
popup/item_1/text = "Collision"
popup/item_1/id = 1
popup/item_2/text = "Cloth"
popup/item_2/id = 2
popup/item_3/text = "Soft Body"
popup/item_3/id = 3

[node name="Stack" type="VBoxContainer" parent="Body/Pages/Physics/Content" unique_id=812327356]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Constraints" type="ScrollContainer" parent="Body/Pages" unique_id=2139924849]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 11

[node name="Content" type="VBoxContainer" parent="Body/Pages/Constraints" unique_id=1750075406]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Constraints/Content" unique_id=2020877278]
layout_mode = 2
text = "Constraints"

[node name="Add" type="MenuButton" parent="Body/Pages/Constraints/Content" unique_id=818847044]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Add Constraint"
flat = false
item_count = 4
popup/item_0/text = "Copy Location"
popup/item_0/id = 0
popup/item_1/text = "Copy Rotation"
popup/item_1/id = 1
popup/item_2/text = "Track To"
popup/item_2/id = 2
popup/item_3/text = "Limit Distance"
popup/item_3/id = 3

[node name="Stack" type="VBoxContainer" parent="Body/Pages/Constraints/Content" unique_id=1425239623]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Data" type="ScrollContainer" parent="Body/Pages" unique_id=674261506]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 12

[node name="Content" type="VBoxContainer" parent="Body/Pages/Data" unique_id=1285717761]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Data/Content" unique_id=1136443918]
layout_mode = 2
text = "Mesh Data"

[node name="Name" type="LineEdit" parent="Body/Pages/Data/Content" unique_id=461587481]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
text = "Cube"
placeholder_text = "Data Name"

[node name="Normals" type="HBoxContainer" parent="Body/Pages/Data/Content" unique_id=2013466619]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Data/Content/Normals" unique_id=150496110]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Shading"
vertical_alignment = 1

[node name="Mode" type="OptionButton" parent="Body/Pages/Data/Content/Normals" unique_id=1989419181]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 1
item_count = 2
popup/item_0/text = "Smooth"
popup/item_0/id = 0
popup/item_1/text = "Flat"
popup/item_1/id = 1

[node name="AutoSmooth" type="CheckBox" parent="Body/Pages/Data/Content" unique_id=1010767586]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Auto Smooth Normals"

[node name="Material" type="ScrollContainer" parent="Body/Pages" unique_id=18709647]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 13

[node name="Content" type="VBoxContainer" parent="Body/Pages/Material" unique_id=1660249210]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Material/Content" unique_id=784804494]
layout_mode = 2
text = "Material"

[node name="Selector" type="OptionButton" parent="Body/Pages/Material/Content" unique_id=342295151]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
selected = 0
item_count = 1
popup/item_0/text = "Material"
popup/item_0/id = 0

[node name="Surface" type="VBoxContainer" parent="Body/Pages/Material/Content" unique_id=542578749]
layout_mode = 2
theme_override_constants/separation = 6

[node name="BaseColor" type="HBoxContainer" parent="Body/Pages/Material/Content/Surface" unique_id=371058757]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Material/Content/Surface/BaseColor" unique_id=874177782]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Base Color"
vertical_alignment = 1

[node name="Picker" type="ColorPickerButton" parent="Body/Pages/Material/Content/Surface/BaseColor" unique_id=975480217]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
color = Color(0.72, 0.72, 0.72, 1)

[node name="Metallic" type="HBoxContainer" parent="Body/Pages/Material/Content/Surface" unique_id=1846848313]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Material/Content/Surface/Metallic" unique_id=101652389]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Metallic"
vertical_alignment = 1

[node name="Value" type="HSlider" parent="Body/Pages/Material/Content/Surface/Metallic" unique_id=388652999]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
max_value = 1.0
step = 0.01

[node name="Roughness" type="HBoxContainer" parent="Body/Pages/Material/Content/Surface" unique_id=2098426288]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Material/Content/Surface/Roughness" unique_id=1779394439]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Roughness"
vertical_alignment = 1

[node name="Value" type="HSlider" parent="Body/Pages/Material/Content/Surface/Roughness" unique_id=1590575563]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
max_value = 1.0
step = 0.01
value = 0.65

[node name="Texture" type="ScrollContainer" parent="Body/Pages" unique_id=524643229]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 14

[node name="Content" type="VBoxContainer" parent="Body/Pages/Texture" unique_id=1205699283]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Title" type="Label" parent="Body/Pages/Texture/Content" unique_id=525516842]
layout_mode = 2
text = "Texture"

[node name="Type" type="HBoxContainer" parent="Body/Pages/Texture/Content" unique_id=324507240]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Texture/Content/Type" unique_id=316275177]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Type"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Body/Pages/Texture/Content/Type" unique_id=1376884730]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 4
popup/item_0/text = "Image or Movie"
popup/item_0/id = 0
popup/item_1/text = "Noise"
popup/item_1/id = 1
popup/item_2/text = "Voronoi"
popup/item_2/id = 2
popup/item_3/text = "Gradient"
popup/item_3/id = 3

[node name="Open" type="Button" parent="Body/Pages/Texture/Content" unique_id=636392023]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
text = "Open Image..."

```


## res://scenes/ui/status_bar.tscn
<!-- 1.2 KB | 51 lines -->
```ini
[gd_scene format=3]

[node name="StatusBar" type="PanelContainer"]
custom_minimum_size = Vector2(0, 28)
layout_mode = 3
anchors_preset = 12
anchor_top = 1.0
anchor_right = 1.0
anchor_bottom = 1.0
offset_top = -28.0
grow_horizontal = 2
grow_vertical = 0

[node name="Items" type="HBoxContainer" parent="."]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Hints" type="Label" parent="Items"]
custom_minimum_size = Vector2(180, 0)
layout_mode = 2
size_flags_horizontal = 3
text = "Tap: Select | 1F Drag: Orbit | 2F Drag: Pan | Pinch: Zoom"
vertical_alignment = 1
clip_text = true
text_overrun_behavior = 3

[node name="DivA" type="VSeparator" parent="Items"]
layout_mode = 2

[node name="Message" type="Label" parent="Items"]
custom_minimum_size = Vector2(120, 0)
layout_mode = 2
size_flags_horizontal = 3
text = "Ready"
vertical_alignment = 1
clip_text = true
text_overrun_behavior = 3

[node name="Progress" type="ProgressBar" parent="Items"]
visible = false
custom_minimum_size = Vector2(120, 16)
layout_mode = 2
size_flags_vertical = 4

[node name="DivB" type="VSeparator" parent="Items"]
layout_mode = 2

[node name="Stats" type="Label" parent="Items"]
layout_mode = 2
text = "Verts: 8 | Faces: 6 | Tris: 12 | Mem: 0.0 MB"
vertical_alignment = 1
```


## res://scenes/ui/timeline.tscn
<!-- 4.3 KB | 147 lines -->
```ini
[gd_scene format=3 uid="uid://bi2geytnbcwb7"]

[node name="Timeline" type="VBoxContainer" unique_id=105974400]
custom_minimum_size = Vector2(0, 140)
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 0

[node name="Header" type="PanelContainer" parent="." unique_id=404145193]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2

[node name="Scroll" type="ScrollContainer" parent="Header" unique_id=1102139546]
layout_mode = 2
vertical_scroll_mode = 0
scroll_deadzone = 8

[node name="Items" type="HBoxContainer" parent="Header/Scroll" unique_id=2115988224]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 6

[node name="EditorType" type="OptionButton" parent="Header/Scroll/Items" unique_id=1198509264]
custom_minimum_size = Vector2(116, 44)
layout_mode = 2
tooltip_text = "Chuyển loại trình soạn thảo."
focus_mode = 0
selected = 1
item_count = 4
popup/item_0/text = "3D Viewport"
popup/item_0/id = 0
popup/item_1/text = "Timeline"
popup/item_1/id = 1
popup/item_2/text = "Outliner"
popup/item_2/id = 2
popup/item_3/text = "Properties"
popup/item_3/id = 3

[node name="Playback" type="HBoxContainer" parent="Header/Scroll/Items" unique_id=1968779223]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Start" type="Button" parent="Header/Scroll/Items/Playback" unique_id=1560597871]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Về frame đầu tiên. Phím tắt: Shift+Left"
focus_mode = 0
text = "|<"

[node name="PrevKeyframe" type="Button" parent="Header/Scroll/Items/Playback" unique_id=1307543895]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Lùi về keyframe trước. Phím tắt: Down"
focus_mode = 0
text = "<|"

[node name="Play" type="Button" parent="Header/Scroll/Items/Playback" unique_id=1553460731]
custom_minimum_size = Vector2(52, 44)
layout_mode = 2
tooltip_text = "Phát / Tạm dừng hoạt ảnh. Phím tắt: Space"
focus_mode = 0
toggle_mode = true
text = "Play"

[node name="NextKeyframe" type="Button" parent="Header/Scroll/Items/Playback" unique_id=1565134522]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tiến tới keyframe kế tiếp. Phím tắt: Up"
focus_mode = 0
text = "|>"

[node name="End" type="Button" parent="Header/Scroll/Items/Playback" unique_id=2143992543]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tới frame cuối cùng. Phím tắt: Shift+Right"
focus_mode = 0
text = ">|"

[node name="Spacer" type="Control" parent="Header/Scroll/Items" unique_id=1614376299]
layout_mode = 2
size_flags_horizontal = 3
mouse_filter = 2

[node name="CurrentFrame" type="SpinBox" parent="Header/Scroll/Items" unique_id=1189920486]
custom_minimum_size = Vector2(96, 44)
layout_mode = 2
max_value = 100000.0
value = 1.0
rounded = true
prefix = "F"

[node name="StartFrame" type="SpinBox" parent="Header/Scroll/Items" unique_id=167843524]
custom_minimum_size = Vector2(108, 44)
layout_mode = 2
max_value = 100000.0
value = 1.0
rounded = true
prefix = "Start"

[node name="EndFrame" type="SpinBox" parent="Header/Scroll/Items" unique_id=675411841]
custom_minimum_size = Vector2(108, 44)
layout_mode = 2
min_value = 1.0
max_value = 100000.0
value = 250.0
rounded = true
prefix = "End"

[node name="AutoKeying" type="Button" parent="Header/Scroll/Items" unique_id=721728246]
custom_minimum_size = Vector2(52, 44)
layout_mode = 2
tooltip_text = "Tự động chèn keyframe khi biến đổi đối tượng."
focus_mode = 0
toggle_mode = true
text = "Key"

[node name="TrackArea" type="HSplitContainer" parent="." unique_id=852377303]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

[node name="Channels" type="Tree" parent="TrackArea" unique_id=1561750533]
custom_minimum_size = Vector2(160, 0)
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
size_flags_stretch_ratio = 0.25
hide_root = true
select_mode = 1

[node name="View" type="ScrollContainer" parent="TrackArea" unique_id=927559867]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

[node name="Canvas" type="Control" parent="TrackArea/View" unique_id=71994599]
custom_minimum_size = Vector2(1200, 96)
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

```


## res://scenes/ui/top_bar.tscn
<!-- 7.4 KB | 266 lines -->
```ini
[gd_scene format=3 uid="uid://ccdsq7iejt05l"]

[sub_resource type="ButtonGroup" id="ButtonGroup_workspaces"]

[node name="TopBar" type="PanelContainer" unique_id=2007887200]
custom_minimum_size = Vector2(0, 44)
anchors_preset = 10
anchor_right = 1.0
offset_bottom = 44.0
grow_horizontal = 2

[node name="Scroll" type="ScrollContainer" parent="." unique_id=672566204]
layout_mode = 2
vertical_scroll_mode = 0
scroll_deadzone = 8

[node name="Items" type="HBoxContainer" parent="Scroll" unique_id=1500376430]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 6

[node name="Splash" type="Button" parent="Scroll/Items" unique_id=1709896877]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Mở màn hình khởi động (Splash Screen)."
focus_mode = 0
text = "B3D"

[node name="Menu" type="MenuBar" parent="Scroll/Items" unique_id=1269232957]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_vertical = 4
prefer_global_menu = false

[node name="File" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=177929372]
item_count = 9
item_0/text = "New"
item_0/id = 0
item_1/text = "Open..."
item_1/id = 1
item_2/text = "Save"
item_2/id = 2
item_3/text = "Save As..."
item_3/id = 3
item_4/id = 100
item_4/separator = true
item_5/text = "Import"
item_5/id = 4
item_6/text = "Export"
item_6/id = 5
item_7/id = 101
item_7/separator = true
item_8/text = "Quit"
item_8/id = 6

[node name="Edit" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=1072638840]
item_count = 7
item_0/text = "Undo"
item_0/id = 0
item_1/text = "Redo"
item_1/id = 1
item_2/text = "Undo History"
item_2/id = 2
item_3/id = 100
item_3/separator = true
item_4/text = "Adjust Last Operation"
item_4/id = 3
item_5/id = 101
item_5/separator = true
item_6/text = "Preferences..."
item_6/id = 4

[node name="Render" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=984440065]
item_count = 4
item_0/text = "Render Image"
item_0/id = 0
item_1/text = "Render Animation"
item_1/id = 1
item_2/id = 100
item_2/separator = true
item_3/text = "View Render"
item_3/id = 2

[node name="Window" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=491250233]
item_count = 6
item_0/text = "Timeline"
item_0/checkable = 1
item_0/id = 0
item_1/text = "Outliner"
item_1/checkable = 1
item_1/id = 1
item_2/text = "Properties"
item_2/checkable = 1
item_2/id = 2
item_3/text = "Status Bar"
item_3/checkable = 1
item_3/id = 3
item_4/id = 100
item_4/separator = true
item_5/text = "Toggle Fullscreen"
item_5/id = 4

[node name="Help" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=1499127027]
item_count = 2
item_0/text = "Manual"
item_0/id = 0
item_1/text = "About"
item_1/id = 1

[node name="Divider" type="VSeparator" parent="Scroll/Items" unique_id=1239295280]
layout_mode = 2

[node name="Workspaces" type="HBoxContainer" parent="Scroll/Items" unique_id=117117312]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Layout" type="Button" parent="Scroll/Items/Workspaces" unique_id=85710393]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_pressed = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Layout"

[node name="Modeling" type="Button" parent="Scroll/Items/Workspaces" unique_id=627675930]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Modeling"

[node name="Sculpting" type="Button" parent="Scroll/Items/Workspaces" unique_id=330690279]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Sculpting"

[node name="UVEditing" type="Button" parent="Scroll/Items/Workspaces" unique_id=1527092394]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "UV Editing"

[node name="TexturePaint" type="Button" parent="Scroll/Items/Workspaces" unique_id=973661072]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Texture Paint"

[node name="Shading" type="Button" parent="Scroll/Items/Workspaces" unique_id=1890684764]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Shading"

[node name="Animation" type="Button" parent="Scroll/Items/Workspaces" unique_id=1838080028]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Animation"

[node name="Rendering" type="Button" parent="Scroll/Items/Workspaces" unique_id=1537494623]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Rendering"

[node name="Compositing" type="Button" parent="Scroll/Items/Workspaces" unique_id=1421474569]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Compositing"

[node name="Scripting" type="Button" parent="Scroll/Items/Workspaces" unique_id=2107390551]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_workspaces")
text = "Scripting"

[node name="Add" type="Button" parent="Scroll/Items/Workspaces" unique_id=1751113665]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thêm Workspace mới."
focus_mode = 0
text = "+"

[node name="Spacer" type="Control" parent="Scroll/Items" unique_id=1620131569]
layout_mode = 2
size_flags_horizontal = 3
mouse_filter = 2

[node name="Scene" type="HBoxContainer" parent="Scroll/Items" unique_id=1437915692]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Selector" type="OptionButton" parent="Scroll/Items/Scene" unique_id=1382950335]
custom_minimum_size = Vector2(96, 44)
layout_mode = 2
tooltip_text = "Chọn Scene đang hoạt động."
focus_mode = 0
selected = 0
item_count = 1
popup/item_0/text = "Scene"
popup/item_0/id = 0

[node name="Create" type="Button" parent="Scroll/Items/Scene" unique_id=1716647674]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tạo Scene mới."
focus_mode = 0
text = "+"

[node name="Delete" type="Button" parent="Scroll/Items/Scene" unique_id=1554790829]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Xóa Scene hiện tại."
focus_mode = 0
text = "X"

[node name="ViewLayer" type="HBoxContainer" parent="Scroll/Items" unique_id=439383364]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Selector" type="OptionButton" parent="Scroll/Items/ViewLayer" unique_id=1478658170]
custom_minimum_size = Vector2(108, 44)
layout_mode = 2
tooltip_text = "Chọn View Layer."
focus_mode = 0
selected = 0
item_count = 1
popup/item_0/text = "ViewLayer"
popup/item_0/id = 0

[node name="Create" type="Button" parent="Scroll/Items/ViewLayer" unique_id=1840187272]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tạo View Layer mới."
focus_mode = 0
text = "+"

[node name="Settings" type="Button" parent="Scroll/Items" unique_id=1030694650]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Mở tùy chỉnh hệ thống (Preferences)."
focus_mode = 0
text = "Set"

```


## res://scenes/ui/viewport/adjust_last_operation.tscn
<!-- 3.3 KB | 139 lines -->
```ini
[gd_scene format=3]

[node name="AdjustLastOperation" type="PanelContainer"]
custom_minimum_size = Vector2(260, 0)
layout_mode = 3
anchors_preset = 2
anchor_top = 1.0
anchor_bottom = 1.0
offset_left = 72.0
offset_top = -388.0
offset_right = 332.0
offset_bottom = -8.0
grow_vertical = 0

[node name="Body" type="VBoxContainer" parent="."]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Bar" type="HBoxContainer" parent="Body"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Collapse" type="Button" parent="Body/Bar"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thu gọn/mở rộng bảng thông số lệnh (F9)."
focus_mode = 0
toggle_mode = true
text = "v"

[node name="Title" type="Label" parent="Body/Bar"]
layout_mode = 2
size_flags_horizontal = 3
text = "Add Cube"
vertical_alignment = 1

[node name="Close" type="Button" parent="Body/Bar"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Đóng bảng Adjust Last Operation."
focus_mode = 0
text = "X"

[node name="Params" type="VBoxContainer" parent="Body"]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Size" type="HBoxContainer" parent="Body/Params"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Params/Size"]
custom_minimum_size = Vector2(72, 0)
layout_mode = 2
text = "Size"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Body/Params/Size"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 0.01
max_value = 1000.0
step = 0.1
value = 2.0
allow_greater = true
suffix = " m"

[node name="Align" type="HBoxContainer" parent="Body/Params"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Params/Align"]
custom_minimum_size = Vector2(72, 0)
layout_mode = 2
text = "Align"
vertical_alignment = 1

[node name="Selector" type="OptionButton" parent="Body/Params/Align"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "World"
popup/item_0/id = 0
popup/item_1/text = "View"
popup/item_1/id = 1
popup/item_2/text = "3D Cursor"
popup/item_2/id = 2

[node name="Location" type="VBoxContainer" parent="Body/Params"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Params/Location"]
layout_mode = 2
text = "Location"

[node name="X" type="SpinBox" parent="Body/Params/Location"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "X"
suffix = " m"

[node name="Y" type="SpinBox" parent="Body/Params/Location"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "Y"
suffix = " m"

[node name="Z" type="SpinBox" parent="Body/Params/Location"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "Z"
suffix = " m"

[node name="GenerateUVs" type="CheckBox" parent="Body/Params"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
focus_mode = 0
button_pressed = true
text = "Generate UVs"
```


## res://scenes/ui/viewport/sidebar.tscn
<!-- 9.8 KB | 377 lines -->
```ini
[gd_scene format=3]

[sub_resource type="ButtonGroup" id="ButtonGroup_rail"]

[node name="Sidebar" type="PanelContainer"]
custom_minimum_size = Vector2(304, 0)
layout_mode = 3
anchors_preset = 11
anchor_left = 1.0
anchor_right = 1.0
anchor_bottom = 1.0
offset_left = -312.0
offset_top = 60.0
offset_right = -8.0
offset_bottom = -8.0
grow_horizontal = 0
grow_vertical = 2

[node name="Body" type="HBoxContainer" parent="."]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Pages" type="TabContainer" parent="Body"]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
current_tab = 0
tabs_visible = false

[node name="Item" type="ScrollContainer" parent="Body/Pages"]
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 0

[node name="Content" type="VBoxContainer" parent="Body/Pages/Item"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Transform" type="VBoxContainer" parent="Body/Pages/Item/Content"]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Title" type="Label" parent="Body/Pages/Item/Content/Transform"]
layout_mode = 2
text = "Transform"

[node name="Location" type="VBoxContainer" parent="Body/Pages/Item/Content/Transform"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Item/Content/Transform/Location"]
layout_mode = 2
text = "Location"

[node name="X" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Location"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "X"
suffix = " m"

[node name="Y" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Location"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "Y"
suffix = " m"

[node name="Z" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Location"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -10000.0
max_value = 10000.0
step = 0.01
allow_greater = true
allow_lesser = true
prefix = "Z"
suffix = " m"

[node name="Rotation" type="VBoxContainer" parent="Body/Pages/Item/Content/Transform"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Item/Content/Transform/Rotation"]
layout_mode = 2
text = "Rotation"

[node name="X" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Rotation"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -360.0
max_value = 360.0
step = 0.1
allow_greater = true
allow_lesser = true
prefix = "X"
suffix = "°"

[node name="Y" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Rotation"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -360.0
max_value = 360.0
step = 0.1
allow_greater = true
allow_lesser = true
prefix = "Y"
suffix = "°"

[node name="Z" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Rotation"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -360.0
max_value = 360.0
step = 0.1
allow_greater = true
allow_lesser = true
prefix = "Z"
suffix = "°"

[node name="Scale" type="VBoxContainer" parent="Body/Pages/Item/Content/Transform"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Item/Content/Transform/Scale"]
layout_mode = 2
text = "Scale"

[node name="X" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Scale"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -1000.0
max_value = 1000.0
step = 0.01
value = 1.0
allow_greater = true
allow_lesser = true
prefix = "X"

[node name="Y" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Scale"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -1000.0
max_value = 1000.0
step = 0.01
value = 1.0
allow_greater = true
allow_lesser = true
prefix = "Y"

[node name="Z" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Scale"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
min_value = -1000.0
max_value = 1000.0
step = 0.01
value = 1.0
allow_greater = true
allow_lesser = true
prefix = "Z"

[node name="Dimensions" type="VBoxContainer" parent="Body/Pages/Item/Content/Transform"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Label" type="Label" parent="Body/Pages/Item/Content/Transform/Dimensions"]
layout_mode = 2
text = "Dimensions"

[node name="X" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Dimensions"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
max_value = 10000.0
step = 0.01
value = 2.0
allow_greater = true
prefix = "X"
suffix = " m"

[node name="Y" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Dimensions"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
max_value = 10000.0
step = 0.01
value = 2.0
allow_greater = true
prefix = "Y"
suffix = " m"

[node name="Z" type="SpinBox" parent="Body/Pages/Item/Content/Transform/Dimensions"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
max_value = 10000.0
step = 0.01
value = 2.0
allow_greater = true
prefix = "Z"
suffix = " m"

[node name="Tool" type="ScrollContainer" parent="Body/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 1

[node name="Content" type="VBoxContainer" parent="Body/Pages/Tool"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="ActiveTool" type="VBoxContainer" parent="Body/Pages/Tool/Content"]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Title" type="Label" parent="Body/Pages/Tool/Content/ActiveTool"]
layout_mode = 2
text = "Active Tool"

[node name="Name" type="HBoxContainer" parent="Body/Pages/Tool/Content/ActiveTool"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Tool/Content/ActiveTool/Name"]
custom_minimum_size = Vector2(72, 0)
layout_mode = 2
text = "Name"
vertical_alignment = 1

[node name="Value" type="Label" parent="Body/Pages/Tool/Content/ActiveTool/Name"]
layout_mode = 2
size_flags_horizontal = 3
text = "Select Box"
vertical_alignment = 1

[node name="Drag" type="HBoxContainer" parent="Body/Pages/Tool/Content/ActiveTool"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/Tool/Content/ActiveTool/Drag"]
custom_minimum_size = Vector2(72, 0)
layout_mode = 2
text = "Drag"
vertical_alignment = 1

[node name="Mode" type="OptionButton" parent="Body/Pages/Tool/Content/ActiveTool/Drag"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
selected = 0
item_count = 3
popup/item_0/text = "Tweak"
popup/item_0/id = 0
popup/item_1/text = "Select Box"
popup/item_1/id = 1
popup/item_2/text = "Active Tool"
popup/item_2/id = 2

[node name="View" type="ScrollContainer" parent="Body/Pages"]
visible = false
layout_mode = 2
horizontal_scroll_mode = 0
metadata/_tab_index = 2

[node name="Content" type="VBoxContainer" parent="Body/Pages/View"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 8

[node name="Lens" type="VBoxContainer" parent="Body/Pages/View/Content"]
layout_mode = 2
theme_override_constants/separation = 6

[node name="Title" type="Label" parent="Body/Pages/View/Content/Lens"]
layout_mode = 2
text = "View"

[node name="FocalLength" type="HBoxContainer" parent="Body/Pages/View/Content/Lens"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/View/Content/Lens/FocalLength"]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Focal"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Body/Pages/View/Content/Lens/FocalLength"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 1.0
max_value = 500.0
step = 1.0
value = 50.0
suffix = " mm"

[node name="ClipStart" type="HBoxContainer" parent="Body/Pages/View/Content/Lens"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/View/Content/Lens/ClipStart"]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Clip Start"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Body/Pages/View/Content/Lens/ClipStart"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 0.001
max_value = 100.0
step = 0.001
value = 0.01
suffix = " m"

[node name="ClipEnd" type="HBoxContainer" parent="Body/Pages/View/Content/Lens"]
layout_mode = 2
theme_override_constants/separation = 8

[node name="Label" type="Label" parent="Body/Pages/View/Content/Lens/ClipEnd"]
custom_minimum_size = Vector2(84, 0)
layout_mode = 2
text = "Clip End"
vertical_alignment = 1

[node name="Value" type="SpinBox" parent="Body/Pages/View/Content/Lens/ClipEnd"]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_horizontal = 3
min_value = 1.0
max_value = 100000.0
step = 10.0
value = 1000.0
suffix = " m"

[node name="Rail" type="VBoxContainer" parent="Body"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Item" type="Button" parent="Body/Rail"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thuộc tính Transform của đối tượng."
focus_mode = 0
toggle_mode = true
button_pressed = true
button_group = SubResource("ButtonGroup_rail")
text = "Item"

[node name="Tool" type="Button" parent="Body/Rail"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tùy chọn công cụ đang chọn."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_rail")
text = "Tool"

[node name="View" type="Button" parent="Body/Rail"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thông số góc nhìn và vùng cắt (Clip)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_rail")
text = "View"
```


## res://scenes/ui/viewport/toolbar.tscn
<!-- 3.1 KB | 113 lines -->
```ini
[gd_scene format=3]

[sub_resource type="ButtonGroup" id="ButtonGroup_tools"]

[node name="Toolbar" type="PanelContainer"]
layout_mode = 3
anchors_preset = 9
anchor_bottom = 1.0
offset_left = 8.0
offset_top = 60.0
offset_right = 64.0
offset_bottom = -8.0
grow_vertical = 2

[node name="Scroll" type="ScrollContainer" parent="."]
layout_mode = 2
horizontal_scroll_mode = 0
vertical_scroll_mode = 1

[node name="Tools" type="VBoxContainer" parent="Scroll"]
layout_mode = 2
theme_override_constants/separation = 4

[node name="Select" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Chọn vùng hộp (Select Box). Phím tắt: W"
focus_mode = 0
toggle_mode = true
button_pressed = true
button_group = SubResource("ButtonGroup_tools")
text = "Sel"

[node name="Cursor" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Di chuyển con trỏ 3D (3D Cursor)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Cur"

[node name="Move" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Di chuyển đối tượng (Move). Phím tắt: G"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Mov"

[node name="Rotate" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Xoay đối tượng (Rotate). Phím tắt: R"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Rot"

[node name="Scale" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thu phóng đối tượng (Scale). Phím tắt: S"
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Scl"

[node name="Transform" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Biến đổi tổng hợp (Move / Rotate / Scale)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Xfm"

[node name="Annotate" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Vẽ ghi chú trực tiếp trên khung nhìn."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Ann"

[node name="Measure" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Đo khoảng cách và góc."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Msr"

[node name="AddCube" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thêm khối lập phương (Cube)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Box"

[node name="AddPlane" type="Button" parent="Scroll/Tools"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Thêm mặt phẳng (Plane)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_tools")
text = "Pln"
```


## res://scenes/ui/viewport/viewport.tscn
<!-- 8.0 KB | 247 lines -->
```ini
[gd_scene format=3 uid="uid://d1q82sip27ok5"]

[ext_resource type="PackedScene" path="res://scenes/ui/viewport/viewport_header.tscn" id="1_header"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/toolbar.tscn" id="2_toolbar"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/sidebar.tscn" id="3_sidebar"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/adjust_last_operation.tscn" id="4_f9"]

[sub_resource type="Environment" id="Environment_world"]
background_mode = 1
background_color = Color(0.24, 0.24, 0.24, 1)
ambient_light_source = 2
ambient_light_color = Color(0.75, 0.78, 0.82, 1)
ambient_light_energy = 0.5
tonemap_mode = 2

[sub_resource type="StandardMaterial3D" id="StandardMaterial3D_cube"]
albedo_color = Color(0.72, 0.72, 0.72, 1)
roughness = 0.65

[sub_resource type="BoxMesh" id="BoxMesh_cube"]
material = SubResource("StandardMaterial3D_cube")

[sub_resource type="StandardMaterial3D" id="StandardMaterial3D_grid"]
albedo_color = Color(0.3, 0.3, 0.3, 1)
roughness = 0.9

[sub_resource type="PlaneMesh" id="PlaneMesh_grid"]
material = SubResource("StandardMaterial3D_grid")
size = Vector2(10, 10)

[node name="Viewport" type="VBoxContainer" unique_id=2088648857]
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 0

[node name="Header" parent="." unique_id=1046006876 instance=ExtResource("1_header")]
layout_mode = 2

[node name="Stage" type="Control" parent="." unique_id=1570268895]
clip_contents = true
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
mouse_filter = 1

[node name="Canvas" type="SubViewportContainer" parent="Stage" unique_id=665350147]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
stretch = true

[node name="RenderTarget" type="SubViewport" parent="Stage/Canvas" unique_id=1759203883]
own_world_3d = true
handle_input_locally = false
size = Vector2i(1920, 1036)
render_target_update_mode = 4

[node name="World" type="Node3D" parent="Stage/Canvas/RenderTarget" unique_id=1483398748]

[node name="Camera" type="Camera3D" parent="Stage/Canvas/RenderTarget/World" unique_id=530122870]
transform = Transform3D(0.788011, -0.250406, 0.562436, 0, 0.913545, 0.406737, -0.615661, -0.320513, 0.719884, 4, 3, 5)

[node name="Sun" type="DirectionalLight3D" parent="Stage/Canvas/RenderTarget/World" unique_id=408990210]
transform = Transform3D(0.819152, 0.40558, -0.40558, 0, 0.707107, 0.707107, 0.573576, -0.579228, 0.579228, 0, 5, 0)
shadow_enabled = true

[node name="Environment" type="WorldEnvironment" parent="Stage/Canvas/RenderTarget/World" unique_id=1405713383]
environment = SubResource("Environment_world")

[node name="Cube" type="MeshInstance3D" parent="Stage/Canvas/RenderTarget/World" unique_id=1801460558]
mesh = SubResource("BoxMesh_cube")

[node name="FloorGrid" type="MeshInstance3D" parent="Stage/Canvas/RenderTarget/World" unique_id=271324835]
transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, -0.5, 0)
mesh = SubResource("PlaneMesh_grid")

[node name="Axes" type="Node3D" parent="Stage/Canvas/RenderTarget/World" unique_id=398607206]

[node name="Overlay" type="Control" parent="Stage" unique_id=1187506024]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="HUD" type="VBoxContainer" parent="Stage/Overlay" unique_id=1240916227]
layout_mode = 1
offset_left = 72.0
offset_top = 8.0
offset_right = 460.0
offset_bottom = 64.0
mouse_filter = 2

[node name="Info" type="Label" parent="Stage/Overlay/HUD" unique_id=195168175]
visible = false
layout_mode = 2
text = "(1) Collection | Cube | User Perspective"

[node name="Stats" type="Label" parent="Stage/Overlay/HUD" unique_id=722785708]
visible = false
layout_mode = 2
text = "Objects 1/1 | Verts 8 | Edges 12 | Faces 6 | Tris 12"

[node name="DrawerHandles" type="Control" parent="Stage/Overlay" unique_id=279275848]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Left" type="Button" parent="Stage/Overlay/DrawerHandles" unique_id=1317809053]
custom_minimum_size = Vector2(44, 44)
layout_mode = 1
offset_left = 8.0
offset_top = 8.0
offset_right = 52.0
offset_bottom = 52.0
tooltip_text = "Bật/tắt Toolbar (T-Panel). Phím tắt: T"
focus_mode = 0
toggle_mode = true
text = ">"

[node name="Right" type="Button" parent="Stage/Overlay/DrawerHandles" unique_id=976609252]
custom_minimum_size = Vector2(44, 44)
layout_mode = 1
anchors_preset = 1
anchor_left = 1.0
anchor_right = 1.0
offset_left = -52.0
offset_top = 8.0
offset_right = -8.0
offset_bottom = 52.0
grow_horizontal = 0
tooltip_text = "Bật/tắt Sidebar (N-Panel). Phím tắt: N"
focus_mode = 0
toggle_mode = true
text = "<"

[node name="Toolbar" parent="Stage/Overlay" unique_id=1315442381 instance=ExtResource("2_toolbar")]
process_mode = 4
visible = false
layout_mode = 1

[node name="Navigation" type="VBoxContainer" parent="Stage/Overlay" unique_id=1434897676]
layout_mode = 1
anchors_preset = 1
anchor_left = 1.0
anchor_right = 1.0
offset_left = -204.0
offset_top = 8.0
offset_right = -60.0
offset_bottom = 260.0
grow_horizontal = 0
mouse_filter = 2
theme_override_constants/separation = 6

[node name="Compass" type="PanelContainer" parent="Stage/Overlay/Navigation" unique_id=766662002]
process_mode = 4
visible = false
custom_minimum_size = Vector2(136, 48)
layout_mode = 2
tooltip_text = "La bàn trục 3D — Chạm X/Y/Z để xoay thẳng góc nhìn."

[node name="Axes" type="HBoxContainer" parent="Stage/Overlay/Navigation/Compass" unique_id=994138930]
layout_mode = 2
theme_override_constants/separation = 2

[node name="X" type="Button" parent="Stage/Overlay/Navigation/Compass/Axes" unique_id=297955761]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
size_flags_horizontal = 3
tooltip_text = "Nhìn theo trục X. Phím tắt: Numpad 3"
focus_mode = 0
text = "X"

[node name="Y" type="Button" parent="Stage/Overlay/Navigation/Compass/Axes" unique_id=445165426]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
size_flags_horizontal = 3
tooltip_text = "Nhìn theo trục Y. Phím tắt: Numpad 1"
focus_mode = 0
text = "Y"

[node name="Z" type="Button" parent="Stage/Overlay/Navigation/Compass/Axes" unique_id=1661679566]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
size_flags_horizontal = 3
tooltip_text = "Nhìn theo trục Z. Phím tắt: Numpad 7"
focus_mode = 0
text = "Z"

[node name="TouchPad" type="VBoxContainer" parent="Stage/Overlay/Navigation" unique_id=49019330]
process_mode = 4
layout_mode = 2
size_flags_horizontal = 8
theme_override_constants/separation = 6

[node name="Zoom" type="Button" parent="Stage/Overlay/Navigation/TouchPad" unique_id=381090831]
custom_minimum_size = Vector2(64, 44)
layout_mode = 2
tooltip_text = "Kéo lên/xuống để Thu phóng khung nhìn (Zoom)."
focus_mode = 0
text = "Zoom"

[node name="Pan" type="Button" parent="Stage/Overlay/Navigation/TouchPad" unique_id=1957895734]
custom_minimum_size = Vector2(64, 44)
layout_mode = 2
tooltip_text = "Kéo để Di chuyển góc nhìn (Pan)."
focus_mode = 0
text = "Pan"

[node name="Camera" type="Button" parent="Stage/Overlay/Navigation/TouchPad" unique_id=646776141]
custom_minimum_size = Vector2(64, 44)
layout_mode = 2
tooltip_text = "Chuyển góc nhìn qua Camera chính. Phím tắt: Numpad 0"
focus_mode = 0
text = "Cam"

[node name="Projection" type="Button" parent="Stage/Overlay/Navigation/TouchPad" unique_id=2025337533]
custom_minimum_size = Vector2(64, 44)
layout_mode = 2
tooltip_text = "Chuyển Phối cảnh / Trực giao. Phím tắt: Numpad 5"
focus_mode = 0
text = "Ortho"

[node name="Sidebar" parent="Stage/Overlay" unique_id=384719881 instance=ExtResource("3_sidebar")]
process_mode = 4
visible = false
layout_mode = 1

[node name="AdjustLastOperation" parent="Stage/Overlay" unique_id=437875823 instance=ExtResource("4_f9")]
process_mode = 4
visible = false
layout_mode = 1

```


## res://scenes/ui/viewport/viewport_header.tscn
<!-- 10.5 KB | 382 lines -->
```ini
[gd_scene format=3 uid="uid://dumsruaetj3ay"]

[sub_resource type="ButtonGroup" id="ButtonGroup_shading"]

[node name="Header" type="PanelContainer" unique_id=1767298306]
custom_minimum_size = Vector2(0, 44)
anchors_preset = 10
anchor_right = 1.0
offset_bottom = 44.0
grow_horizontal = 2

[node name="Scroll" type="ScrollContainer" parent="." unique_id=970811603]
layout_mode = 2
vertical_scroll_mode = 0
scroll_deadzone = 8

[node name="Items" type="HBoxContainer" parent="Scroll" unique_id=39358807]
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 4

[node name="EditorType" type="OptionButton" parent="Scroll/Items" unique_id=1027761955]
custom_minimum_size = Vector2(116, 44)
layout_mode = 2
tooltip_text = "Chuyển loại trình soạn thảo."
focus_mode = 0
selected = 0
item_count = 4
popup/item_0/text = "3D Viewport"
popup/item_0/id = 0
popup/item_1/text = "Timeline"
popup/item_1/id = 1
popup/item_2/text = "Outliner"
popup/item_2/id = 2
popup/item_3/text = "Properties"
popup/item_3/id = 3

[node name="Mode" type="OptionButton" parent="Scroll/Items" unique_id=660267773]
custom_minimum_size = Vector2(124, 44)
layout_mode = 2
tooltip_text = "Chọn chế độ tương tác đối tượng. Phím tắt: Ctrl+Tab"
focus_mode = 0
selected = 0
item_count = 6
popup/item_0/text = "Object Mode"
popup/item_0/id = 0
popup/item_1/text = "Edit Mode"
popup/item_1/id = 1
popup/item_2/text = "Sculpt Mode"
popup/item_2/id = 2
popup/item_3/text = "Vertex Paint"
popup/item_3/id = 3
popup/item_4/text = "Weight Paint"
popup/item_4/id = 4
popup/item_5/text = "Texture Paint"
popup/item_5/id = 5

[node name="Menu" type="MenuBar" parent="Scroll/Items" unique_id=1961580622]
custom_minimum_size = Vector2(0, 44)
layout_mode = 2
size_flags_vertical = 4
prefer_global_menu = false

[node name="View" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=1513210215]
item_count = 7
item_0/text = "Toolbar"
item_0/checkable = 1
item_0/id = 0
item_1/text = "Sidebar"
item_1/checkable = 1
item_1/id = 1
item_2/text = "Adjust Last Operation"
item_2/checkable = 1
item_2/id = 2
item_3/id = 100
item_3/separator = true
item_4/text = "Navigation Gizmo"
item_4/checkable = 1
item_4/id = 3
item_5/text = "Frame Selected"
item_5/id = 4
item_6/text = "Camera"
item_6/id = 5

[node name="Select" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=5496720]
item_count = 4
item_0/text = "All"
item_0/id = 0
item_1/text = "None"
item_1/id = 1
item_2/text = "Invert"
item_2/id = 2
item_3/text = "Box Select"
item_3/id = 3

[node name="Add" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=1026263921]
item_count = 7
item_0/text = "Cube"
item_0/id = 0
item_1/text = "Plane"
item_1/id = 1
item_2/text = "UV Sphere"
item_2/id = 2
item_3/text = "Cylinder"
item_3/id = 3
item_4/id = 100
item_4/separator = true
item_5/text = "Camera"
item_5/id = 4
item_6/text = "Light"
item_6/id = 5

[node name="Object" type="PopupMenu" parent="Scroll/Items/Menu" unique_id=261238298]
item_count = 6
item_0/text = "Duplicate"
item_0/id = 0
item_1/text = "Delete"
item_1/id = 1
item_2/id = 100
item_2/separator = true
item_3/text = "Shade Smooth"
item_3/id = 2
item_4/text = "Shade Flat"
item_4/id = 3
item_5/text = "Apply Scale"
item_5/id = 4

[node name="Divider" type="VSeparator" parent="Scroll/Items" unique_id=1046278203]
layout_mode = 2

[node name="Orientation" type="OptionButton" parent="Scroll/Items" unique_id=789534305]
custom_minimum_size = Vector2(92, 44)
layout_mode = 2
tooltip_text = "Hệ trục tọa độ biến đổi (Transform Orientation)."
focus_mode = 0
selected = 0
item_count = 6
popup/item_0/text = "Global"
popup/item_0/id = 0
popup/item_1/text = "Local"
popup/item_1/id = 1
popup/item_2/text = "Normal"
popup/item_2/id = 2
popup/item_3/text = "Gimbal"
popup/item_3/id = 3
popup/item_4/text = "View"
popup/item_4/id = 4
popup/item_5/text = "Cursor"
popup/item_5/id = 5

[node name="Pivot" type="OptionButton" parent="Scroll/Items" unique_id=647307147]
custom_minimum_size = Vector2(124, 44)
layout_mode = 2
tooltip_text = "Tâm xoay và thu phóng (Transform Pivot Point)."
focus_mode = 0
selected = 0
item_count = 5
popup/item_0/text = "Median Point"
popup/item_0/id = 0
popup/item_1/text = "Bounding Box"
popup/item_1/id = 1
popup/item_2/text = "3D Cursor"
popup/item_2/id = 2
popup/item_3/text = "Individual Origins"
popup/item_3/id = 3
popup/item_4/text = "Active Element"
popup/item_4/id = 4

[node name="Snap" type="HBoxContainer" parent="Scroll/Items" unique_id=1890512877]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Toggle" type="Button" parent="Scroll/Items/Snap" unique_id=744350558]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Bật/tắt bắt điểm (Snapping). Phím tắt: Shift+Tab"
focus_mode = 0
toggle_mode = true
text = "Snap"

[node name="Target" type="OptionButton" parent="Scroll/Items/Snap" unique_id=1109609975]
custom_minimum_size = Vector2(96, 44)
layout_mode = 2
tooltip_text = "Chế độ bắt điểm."
focus_mode = 0
selected = 0
item_count = 5
popup/item_0/text = "Increment"
popup/item_0/id = 0
popup/item_1/text = "Vertex"
popup/item_1/id = 1
popup/item_2/text = "Edge"
popup/item_2/id = 2
popup/item_3/text = "Face"
popup/item_3/id = 3
popup/item_4/text = "Volume"
popup/item_4/id = 4

[node name="Proportional" type="HBoxContainer" parent="Scroll/Items" unique_id=1528576904]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Toggle" type="Button" parent="Scroll/Items/Proportional" unique_id=114307106]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Bật/tắt chỉnh sửa tỷ lệ (Proportional Editing). Phím tắt: O"
focus_mode = 0
toggle_mode = true
text = "Prop"

[node name="Falloff" type="OptionButton" parent="Scroll/Items/Proportional" unique_id=164068195]
custom_minimum_size = Vector2(92, 44)
layout_mode = 2
tooltip_text = "Đường cong suy giảm ảnh hưởng."
focus_mode = 0
selected = 0
item_count = 6
popup/item_0/text = "Smooth"
popup/item_0/id = 0
popup/item_1/text = "Sphere"
popup/item_1/id = 1
popup/item_2/text = "Root"
popup/item_2/id = 2
popup/item_3/text = "Sharp"
popup/item_3/id = 3
popup/item_4/text = "Linear"
popup/item_4/id = 4
popup/item_5/text = "Constant"
popup/item_5/id = 5

[node name="Spacer" type="Control" parent="Scroll/Items" unique_id=57778831]
layout_mode = 2
size_flags_horizontal = 3
mouse_filter = 2

[node name="Gizmos" type="HBoxContainer" parent="Scroll/Items" unique_id=1059991463]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Toggle" type="Button" parent="Scroll/Items/Gizmos" unique_id=583489362]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Hiện/ẩn Gizmo 3D. Phím tắt: Ctrl+`"
focus_mode = 0
toggle_mode = true
button_pressed = true
text = "Gzm"

[node name="Options" type="MenuButton" parent="Scroll/Items/Gizmos" unique_id=416325644]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tùy chọn hiển thị Gizmo."
focus_mode = 0
text = "v"
flat = false
item_count = 4
popup/item_0/text = "Move"
popup/item_0/checkable = 1
popup/item_0/checked = true
popup/item_0/id = 0
popup/item_1/text = "Rotate"
popup/item_1/checkable = 1
popup/item_1/id = 1
popup/item_2/text = "Scale"
popup/item_2/checkable = 1
popup/item_2/id = 2
popup/item_3/text = "Bounds"
popup/item_3/checkable = 1
popup/item_3/id = 3

[node name="Overlays" type="HBoxContainer" parent="Scroll/Items" unique_id=355625981]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Toggle" type="Button" parent="Scroll/Items/Overlays" unique_id=141234114]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Hiện/ẩn lớp phủ khung nhìn (Overlays)."
focus_mode = 0
toggle_mode = true
button_pressed = true
text = "Ovl"

[node name="Options" type="MenuButton" parent="Scroll/Items/Overlays" unique_id=1619226430]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tùy chọn hiển thị Overlays."
focus_mode = 0
text = "v"
flat = false
item_count = 5
popup/item_0/text = "Floor Grid"
popup/item_0/checkable = 1
popup/item_0/checked = true
popup/item_0/id = 0
popup/item_1/text = "Axes"
popup/item_1/checkable = 1
popup/item_1/checked = true
popup/item_1/id = 1
popup/item_2/text = "Text Info"
popup/item_2/checkable = 1
popup/item_2/id = 2
popup/item_3/text = "Statistics"
popup/item_3/checkable = 1
popup/item_3/id = 3
popup/item_4/text = "Wireframe"
popup/item_4/checkable = 1
popup/item_4/id = 4

[node name="XRay" type="Button" parent="Scroll/Items" unique_id=2066801167]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Bật/tắt chế độ xuyên thấu (X-Ray). Phím tắt: Alt+Z"
focus_mode = 0
toggle_mode = true
text = "XRay"

[node name="Shading" type="HBoxContainer" parent="Scroll/Items" unique_id=939072143]
layout_mode = 2
theme_override_constants/separation = 2

[node name="Wireframe" type="Button" parent="Scroll/Items/Shading" unique_id=1590370568]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Chế độ khung dây (Wireframe)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_shading")
text = "Wire"

[node name="Solid" type="Button" parent="Scroll/Items/Shading" unique_id=903385271]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Chế độ khối đặc (Solid)."
focus_mode = 0
toggle_mode = true
button_pressed = true
button_group = SubResource("ButtonGroup_shading")
text = "Sld"

[node name="MaterialPreview" type="Button" parent="Scroll/Items/Shading" unique_id=965465784]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Xem trước vật liệu (Material Preview)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_shading")
text = "Mat"

[node name="Rendered" type="Button" parent="Scroll/Items/Shading" unique_id=168151812]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Kết xuất trực tiếp (Rendered)."
focus_mode = 0
toggle_mode = true
button_group = SubResource("ButtonGroup_shading")
text = "Rnd"

[node name="Options" type="MenuButton" parent="Scroll/Items/Shading" unique_id=1717873301]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Tùy chọn đổ bóng Viewport."
focus_mode = 0
text = "v"
flat = false
item_count = 4
popup/item_0/text = "Studio Lighting"
popup/item_0/checkable = 1
popup/item_0/checked = true
popup/item_0/id = 0
popup/item_1/text = "Cavity"
popup/item_1/checkable = 1
popup/item_1/id = 1
popup/item_2/text = "Shadows"
popup/item_2/checkable = 1
popup/item_2/checked = true
popup/item_2/id = 2
popup/item_3/text = "Backface Culling"
popup/item_3/checkable = 1
popup/item_3/id = 3

```

