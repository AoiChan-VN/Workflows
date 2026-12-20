# AI Context Bundle — `bundle_06.md` (Part 6/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Scenes/Resources
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_07.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_06.md | ... -->`.

## Files in this part
- `res://scenes/ui/modals/preferences.tscn`
- `res://scenes/ui/modals/splash_screen.tscn`
- `res://scenes/ui/modals/tooltip.tscn`
- `res://scenes/ui/outliner.tscn`

---

### `res://scenes/ui/modals/preferences.tscn` [lines 1-663 of 663 | sha256: 204ce2076309]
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

### `res://scenes/ui/modals/splash_screen.tscn` [lines 1-142 of 142 | sha256: b935d565b409]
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

### `res://scenes/ui/modals/tooltip.tscn` [lines 1-43 of 43 | sha256: b3c2dfa2f2f5]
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

### `res://scenes/ui/outliner.tscn` [lines 1-105 of 105 | sha256: 01c198f0483b]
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

<!-- END_OF_PART: bundle_06.md | PART: 6/9 | ENTRIES: 4 | NEXT: bundle_07.md -->
