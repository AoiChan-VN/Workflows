# AI Context Bundle — `bundle_07.md` (Part 7/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Scenes/Resources
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_08.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_07.md | ... -->`.

## Files in this part
- `res://scenes/ui/properties.tscn`
- `res://scenes/ui/status_bar.tscn`
- `res://scenes/ui/timeline.tscn`
- `res://scenes/ui/top_bar.tscn`
- `res://scenes/ui/viewport/adjust_last_operation.tscn`

---

### `res://scenes/ui/properties.tscn` [lines 1-1127 of 1127 | sha256: 8bef7e736980]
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

### `res://scenes/ui/status_bar.tscn` [lines 1-51 of 51 | sha256: 6f119b87860b]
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

### `res://scenes/ui/timeline.tscn` [lines 1-146 of 146 | sha256: 55f1c1ac2c58]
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

### `res://scenes/ui/top_bar.tscn` [lines 1-265 of 265 | sha256: 3a15e7110b54]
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

### `res://scenes/ui/viewport/adjust_last_operation.tscn` [lines 1-139 of 139 | sha256: 71c7a8d78a95]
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

<!-- END_OF_PART: bundle_07.md | PART: 7/9 | ENTRIES: 5 | NEXT: bundle_08.md -->
