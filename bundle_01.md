# AI Context Bundle — `bundle_01.md` (Part 1/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Config/Specs/Data
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_02.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_01.md | ... -->`.

## Files in this part
- `res://_bundle/project_bundle.md` (chunk 1/3, L1-1767)

---

### `res://_bundle/project_bundle.md` [CHUNK 1/3 | lines 1-1767 of 4365 | sha256: 9507f79f2e4c]
````markdown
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
````

<!-- END_OF_PART: bundle_01.md | PART: 1/9 | ENTRIES: 1 | NEXT: bundle_02.md -->
