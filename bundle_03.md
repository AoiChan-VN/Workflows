# AI Context Bundle — `bundle_03.md` (Part 3/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Config/Specs/Data, Core/Commands
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_04.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_03.md | ... -->`.

## Files in this part
- `res://_bundle/project_bundle.md` (chunk 3/3, L3535-4365)
- `res://data/schemas/database.sql`
- `res://data/tokens/design_tokens.json`
- `res://project.godot`
- `res://src/commands/undoable_command.gd`
- `res://src/core/command_bus.gd`
- `res://src/core/event_bus.gd`

---

### `res://_bundle/project_bundle.md` [CHUNK 3/3 | lines 3535-4365 of 4365 | sha256: 9507f79f2e4c]
````markdown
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

````

### `res://data/schemas/database.sql` [lines 1-99 of 99 | sha256: 97b4750c3d5d]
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

### `res://data/tokens/design_tokens.json` [lines 1-124 of 124 | sha256: febd2f5ea768]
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

### `res://project.godot` [lines 1-46 of 46 | sha256: eb67e16568f8]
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

### `res://src/commands/undoable_command.gd` [lines 1-46 of 46 | sha256: 9d14c706f675]
```gdscript
class_name UndoableCommand
extends RefCounted

var label: String = "Command"
var command_id: String = ""
var timestamp_msec: int = 0


func _init(p_label: String = "Command", p_command_id: String = "") -> void:
	label = p_label
	command_id = p_command_id
	timestamp_msec = Time.get_ticks_msec()


func execute() -> bool:
	push_error("UndoableCommand.execute() phai duoc override trong lop con: %s" % label)
	return false


func undo() -> bool:
	push_error("UndoableCommand.undo() phai duoc override trong lop con: %s" % label)
	return false


func is_adjustable() -> bool:
	return false


func get_adjust_params() -> Dictionary:
	return {}


func apply_adjust_params(_params: Dictionary) -> bool:
	return false


func can_merge_with(_other: UndoableCommand) -> bool:
	return false


func merge_with(_other: UndoableCommand) -> bool:
	return false


func get_memory_estimate_bytes() -> int:
	return 256
```

### `res://src/core/command_bus.gd` [lines 1-209 of 209 | sha256: e2272e02afd5]
```gdscript
extends Node

# Autoload: CommandBus - Quan ly Undo/Redo stack (RefCounted) va cap nhat live F9.

var max_steps: int = 64
var _undo_stack: Array[UndoableCommand] = []
var _redo_stack: Array[UndoableCommand] = []
var _is_executing: bool = false


func _ready() -> void:
	if EventBus != null and not EventBus.setting_changed.is_connected(_on_setting_changed):
		EventBus.setting_changed.connect(_on_setting_changed)


func _exit_tree() -> void:
	if EventBus != null and EventBus.setting_changed.is_connected(_on_setting_changed):
		EventBus.setting_changed.disconnect(_on_setting_changed)
	_undo_stack.clear()
	_redo_stack.clear()


func execute(command: UndoableCommand, record_history: bool = true) -> bool:
	if command == null or _is_executing:
		return false
	_is_executing = true
	var ok: bool = command.execute()
	_is_executing = false
	if not ok:
		return false
	if record_history:
		var merged: bool = false
		if not _undo_stack.is_empty():
			var top: UndoableCommand = _undo_stack[_undo_stack.size() - 1]
			if top.can_merge_with(command):
				merged = top.merge_with(command)
		if not merged:
			_undo_stack.append(command)
			_trim_history()
		_redo_stack.clear()
	_emit_history_changed()
	_emit_last_op_state()
	return true


func undo() -> bool:
	if _is_executing or _undo_stack.is_empty():
		return false
	var cmd: UndoableCommand = _undo_stack.pop_back()
	_is_executing = true
	var ok: bool = cmd.undo()
	_is_executing = false
	if not ok:
		_undo_stack.append(cmd)
		return false
	_redo_stack.append(cmd)
	_emit_history_changed()
	_emit_last_op_state()
	return true


func redo() -> bool:
	if _is_executing or _redo_stack.is_empty():
		return false
	var cmd: UndoableCommand = _redo_stack.pop_back()
	_is_executing = true
	var ok: bool = cmd.execute()
	_is_executing = false
	if not ok:
		_redo_stack.append(cmd)
		return false
	_undo_stack.append(cmd)
	_emit_history_changed()
	_emit_last_op_state()
	return true


func update_last_command(params: Dictionary) -> bool:
	if _is_executing or _undo_stack.is_empty():
		return false
	var last_cmd: UndoableCommand = _undo_stack[_undo_stack.size() - 1]
	if not last_cmd.is_adjustable():
		return false
	_is_executing = true
	var ok: bool = last_cmd.apply_adjust_params(params)
	_is_executing = false
	if ok:
		_emit_history_changed()
		_emit_last_op_state()
	return ok


func get_last_command() -> UndoableCommand:
	if _undo_stack.is_empty():
		return null
	return _undo_stack[_undo_stack.size() - 1]


func can_undo() -> bool:
	return not _undo_stack.is_empty()


func can_redo() -> bool:
	return not _redo_stack.is_empty()


func get_undo_label() -> String:
	if _undo_stack.is_empty():
		return ""
	return _undo_stack[_undo_stack.size() - 1].label


func get_redo_label() -> String:
	if _redo_stack.is_empty():
		return ""
	return _redo_stack[_redo_stack.size() - 1].label


func get_history_snapshot() -> Array[Dictionary]:
	var entries: Array[Dictionary] = []
	for i: int in range(_undo_stack.size()):
		var cmd: UndoableCommand = _undo_stack[i]
		entries.append({
			"index": i,
			"label": cmd.label,
			"command_id": cmd.command_id,
			"is_applied": true,
			"is_current": (i == _undo_stack.size() - 1),
		})
	for j: int in range(_redo_stack.size() - 1, -1, -1):
		var cmd: UndoableCommand = _redo_stack[j]
		entries.append({
			"index": _undo_stack.size() + (_redo_stack.size() - 1 - j),
			"label": cmd.label,
			"command_id": cmd.command_id,
			"is_applied": false,
			"is_current": false,
		})
	return entries


func jump_to_history_index(target_index: int) -> bool:
	var total: int = _undo_stack.size() + _redo_stack.size()
	if target_index < -1 or target_index >= total:
		return false
	var target_undo_count: int = target_index + 1
	while _undo_stack.size() > target_undo_count:
		if not undo():
			return false
	while _undo_stack.size() < target_undo_count:
		if not redo():
			return false
	return true


func set_max_steps(steps: int) -> void:
	max_steps = clampi(steps, 16, 256)
	_trim_history()
	_emit_history_changed()


func estimate_total_memory_bytes() -> int:
	var total: int = 0
	for cmd: UndoableCommand in _undo_stack:
		total += cmd.get_memory_estimate_bytes()
	for cmd: UndoableCommand in _redo_stack:
		total += cmd.get_memory_estimate_bytes()
	return total


func clear() -> void:
	_undo_stack.clear()
	_redo_stack.clear()
	_emit_history_changed()
	_emit_last_op_state()


func _trim_history() -> void:
	while _undo_stack.size() > max_steps:
		_undo_stack.remove_at(0)


func _on_setting_changed(key: String, value: Variant) -> void:
	if key == "undo_steps":
		set_max_steps(int(value))


func _emit_history_changed() -> void:
	if EventBus != null:
		EventBus.command_history_changed.emit(
			can_undo(),
			can_redo(),
			get_undo_label(),
			get_redo_label()
		)


func _emit_last_op_state() -> void:
	if EventBus == null:
		return
	var last_cmd: UndoableCommand = get_last_command()
	if last_cmd == null:
		EventBus.last_operation_updated.emit("", false, {})
		return
	EventBus.last_operation_updated.emit(
		last_cmd.label,
		last_cmd.is_adjustable(),
		last_cmd.get_adjust_params()
	)
```

### `res://src/core/event_bus.gd` [lines 1-80 of 80 | sha256: a9a354f1d4ae]
```gdscript
extends Node

@warning_ignore_start("unused_signal")

# Scene & Document
signal document_loaded(document: SceneDocument)
signal document_dirty_changed(is_dirty: bool)
signal scene_list_changed()
signal view_layer_list_changed()
signal world_environment_changed(bg_color: Color, strength: float)

# Selection & Objects
signal selection_changed(selected_ids: Array[String], active_id: String)
signal object_added(object_id: String)
signal object_removed(object_id: String)
signal object_renamed(object_id: String, new_name: String)
signal object_transform_changed(object_id: String, source: String)
signal object_visibility_changed(object_id: String)
signal object_material_changed(object_id: String)
signal object_modifiers_changed(object_id: String)
signal collection_added(collection_id: String)
signal outliner_refresh_requested()

# Viewport, Tools, Gizmos & Shading
signal workspace_changed(workspace_name: String)
signal interaction_mode_changed(mode_index: int)
signal active_tool_changed(tool_id: String)
signal transform_orientation_changed(orientation_index: int)
signal pivot_point_changed(pivot_index: int)
signal snap_changed(enabled: bool, target_index: int)
signal proportional_changed(enabled: bool, falloff_index: int)
signal xray_changed(enabled: bool)
signal shading_mode_changed(mode_index: int)
signal shading_option_changed(option_id: int, enabled: bool)
signal gizmos_changed(enabled: bool)
signal gizmo_option_changed(option_id: int, enabled: bool)
signal overlays_changed(enabled: bool)
signal overlay_option_changed(option_id: int, enabled: bool)
signal viewport_action_requested(action_id: String, payload: Dictionary)
signal viewport_stats_updated(stats: Dictionary)

# Timeline & Animation
signal timeline_frame_changed(frame: int)
signal timeline_range_changed(start_frame: int, end_frame: int)
signal timeline_playback_changed(is_playing: bool)
signal timeline_autokey_changed(enabled: bool)
signal keyframes_changed(object_id: String)

# UI Panels & Modals
signal panel_visibility_changed(panel_id: String, is_visible: bool)
signal properties_tab_changed(tab_index: int)
signal properties_pin_changed(is_pinned: bool)
signal adjust_last_op_state_changed(is_visible: bool, is_collapsed: bool)
signal modal_requested(modal_id: String, payload: Dictionary)
signal modal_close_requested(modal_id: String)
signal context_menu_requested(screen_pos: Vector2, title: String, actions: Array[Dictionary])
signal tooltip_show_requested(anchor_pos: Vector2, title: String, description: String, shortcut: String)
signal tooltip_hide_requested()
signal safe_area_changed(margins: Vector4)

# Status Bar & Dialogs
signal status_hint_changed(hint_text: String)
signal toast_requested(message: String, severity: String, duration_sec: float)
signal progress_updated(ratio: float, is_active: bool)
signal app_notice_requested(title: String, message: String)

# Settings, Theme & Persistence
signal setting_changed(key: String, value: Variant)
signal settings_reloaded()
signal theme_changed(preset_index: int, accent_color: Color)
signal keymap_changed(preset_name: String)
signal recent_projects_changed()
signal persistence_saved(backend_name: String)
signal persistence_failed(error_message: String)

# CommandBus (Undo / Redo / F9)
signal command_history_changed(can_undo: bool, can_redo: bool, undo_label: String, redo_label: String)
signal last_operation_updated(command_label: String, is_adjustable: bool, params: Dictionary)

@warning_ignore_restore("unused_signal")
```

<!-- END_OF_PART: bundle_03.md | PART: 3/9 | ENTRIES: 7 | NEXT: bundle_04.md -->
