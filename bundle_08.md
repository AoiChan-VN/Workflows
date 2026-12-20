# AI Context Bundle — `bundle_08.md` (Part 8/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Scenes/Resources
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_09.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_08.md | ... -->`.

## Files in this part
- `res://scenes/ui/viewport/sidebar.tscn`
- `res://scenes/ui/viewport/toolbar.tscn`
- `res://scenes/ui/viewport/viewport.tscn`
- `res://scenes/ui/viewport/viewport_header.tscn`

---

### `res://scenes/ui/viewport/sidebar.tscn` [lines 1-377 of 377 | sha256: aeef579b149b]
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

### `res://scenes/ui/viewport/toolbar.tscn` [lines 1-113 of 113 | sha256: 55aa12777e06]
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

### `res://scenes/ui/viewport/viewport.tscn` [lines 1-246 of 246 | sha256: f7d5f7253715]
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

### `res://scenes/ui/viewport/viewport_header.tscn` [lines 1-381 of 381 | sha256: db0a5d620942]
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

<!-- END_OF_PART: bundle_08.md | PART: 8/9 | ENTRIES: 4 | NEXT: bundle_09.md -->
