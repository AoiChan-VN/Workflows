# BLENDER 3D MOBILE & DESKTOP UI — PRODUCTION ARCHITECTURE SPECIFICATION (v2.0)

> **Trạng thái:** Production-Ready Blueprint  
> **Engine Target:** Godot Engine 4.3 – 4.6+ (Mobile Vulkan / Desktop Forward+ / Web GLES3 fallback)  
> **Tiêu chuẩn thiết kế:** Data-Driven, Modular `.tscn`, Zero-Parent-Repetition, Zero-Prefix-Abuse, Mobile-First Ergonomics (`>= 44dp`)

---

## 1. NỀN MÓNG DỰ ÁN, MÔI TRƯỜNG & CẤU TRÚC THƯ MỤC

### 1.1. Cấu trúc Thư mục Chuẩn Production (`res://`)
Tách biệt hoàn toàn **Tầng Giao diện (`.tscn`)**, **Tầng Dữ liệu/Cấu hình (`.json` / `.sql`)**, **Tầng Logic/Command (`.gd`)**, **Tài nguyên đồ họa**, **Công cụ Build/Audit**, và **Kiểm thử tự động**.

```text
res://
├── project.godot                        # Cấu hình Engine, Renderer, Input, Stretch, Low-Processor
├── docs/
│   └── ARCHITECTURE_PRODUCTION_READY.md
├── data/                                # SINGLE SOURCE OF TRUTH (Database & Registry)
│   ├── schemas/
│   │   ├── scene_graph.schema.json      # Schema dữ liệu Scene, Collection, Object, Transform, Keyframes
│   │   └── database.sql                 # Schema SQLite (Preferences, RecentFiles, Keymaps, AssetIndex)
│   ├── registries/
│   │   ├── tools.json                   # Định nghĩa 9 công cụ Toolbar + Icon + Shortcut + Tooltip
│   │   ├── workspaces.json              # Định nghĩa 10 Workspace + Bố cục vùng làm việc mặc định
│   │   ├── menus.json                   # Cấu trúc MenuBar (File, Edit, Render, Window, Help, Viewport)
│   │   └── keymaps_default.json         # Bộ phím tắt PC & Cử chỉ cảm ứng Mobile
│   └── tokens/
│       └── design_tokens.json           # Bảng màu Blender Dark/Light, Spacing (4/8dp), MinTouch (44dp)
├── assets/
│   ├── icons/                           # SVG/MSDF Icons (Vector sắc nét mọi DPI)
│   ├── fonts/                           # UI Font + Monospace Font (hỗ trợ Unicode/Tiếng Việt)
│   └── shaders/                         # Viewport Grid shader, Outline selection, MatCap
├── resources/                           # Tài nguyên dùng chung sinh tự động từ tokens (nếu cần)
├── scenes/                              # TẦNG TRÌNH DIỄN MODULAR (.tscn) - snake_case files
│   ├── blender_ui.tscn                  # Root lắp ráp khung chính & ModalLayer
│   └── ui/
│       ├── top_bar.tscn
│       ├── timeline.tscn
│       ├── outliner.tscn
│       ├── properties.tscn
│       ├── status_bar.tscn
│       ├── viewport/
│       │   ├── viewport.tscn
│       │   ├── viewport_header.tscn
│       │   ├── toolbar.tscn
│       │   ├── sidebar.tscn
│       │   └── adjust_last_operation.tscn
│       └── modals/
│           ├── preferences.tscn
│           ├── splash_screen.tscn
│           ├── context_menu.tscn
│           └── tooltip.tscn
├── src/                                 # TẦNG LOGIC & DATA RUNTIME (Giai đoạn tiếp theo)
│   ├── core/                            # EventBus, StateStore, CommandBus, UndoStack
│   ├── persistence/                     # SQLite/JSON Serializer, AutoSave Manager
│   ├── viewport3d/                      # Orbit/Pan/Zoom Controller, Raycast, Gizmo 3D
│   └── ui/                              # Presenter/View-Binding cho từng .tscn
├── tools/                               # CÔNG CỤ TỰ ĐỘNG HÓA & QA
│   ├── scene_generator.gd               # EditorScript tự sinh & đồng bộ 15 .tscn từ spec
│   └── scene_auditor.gd                 # Kiểm tra vi phạm đặt tên, SplitContainer, MouseFilter, >=44dp
└── tests/                               # Unit & Integration Tests (GUT / GdUnit4)
```

---

### 1.2. Cấu hình Môi trường & `project.godot` Chuẩn Hiệu suất Mobile/PC
Khởi tạo file `project.godot` với các tham số nền móng sau để đảm bảo **không hao pin, không giật khung hình, sắc nét mọi DPI**:

```ini
config_version=5

[application]
config/name="Blender3D_UI"
run/main_scene="res://scenes/blender_ui.tscn"
run/low_processor_mode=true
run/low_processor_mode_sleep_usec=8000
config/features=PackedStringArray("4.4", "Mobile")

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6
window/vsync/vsync_mode=1

[gui]
timers/tooltip_delay_sec=0.4

[input_devices]
pointing/emulate_mouse_from_touch=true

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="mobile"
textures/vram_compression/import_etc2_astc=true
anti_aliasing/quality/msaa_3d=1
scaling_3d/scale=1.0
```

> **Giải thích kỹ thuật các cờ hiệu suất quan trọng:**
> * `run/low_processor_mode=true`: **Bắt buộc** cho ứng dụng CAD/3D UI trên Mobile. Godot chỉ render lại khi có thao tác chạm, animation playback hoặc thay đổi cảnh, giúp giảm ~70% tiêu thụ pin và nhiệt độ máy.
> * `renderer/rendering_method="mobile"`: Tối ưu cho Vulkan Mobile GPU (Adreno/Mali/Apple GPU), nhẹ hơn `forward_plus` mà vẫn hỗ trợ PBR, Shadow và SubViewport 3D.
> * `scaling_3d/scale`: Có thể hạ xuống `0.75` trong `Preferences -> Viewport` cho máy cấu hình yếu mà giữ nguyên UI `canvas_items` sắc nét 100%.

---

### 1.3. Ngân sách Hiệu suất & Chuẩn Ergonomics (Performance & UX SLA)

| Hạng mục | Chỉ tiêu Production (SLA) | Cơ chế đảm bảo |
| :--- | :--- | :--- |
| **Frame Time (Mobile 60 FPS)** | `<= 16.6 ms` | `SubViewport` bật `render_target_update_mode = UPDATE_WHEN_VISIBLE` (tắt cập nhật liên tục khi Modal che kín). |
| **Idle CPU / Battery** | `< 3% CPU` khi không chạm | `low_processor_mode = true`; mọi panel bị ẩn (`Visible = Off`) đặt `process_mode = PROCESS_MODE_DISABLED`. |
| **Touch Target Tối thiểu** | **`>= 44 x 44 dp`** | Toàn bộ nút bấm trên `TopBar`, `Header`, `Toolbar`, `ContextMenu`, `Navigation` có `custom_minimum_size >= Vector2(44, 44)`. |
| **Safe Area (Tai thỏ / Bo góc)** | Không che khuất nút mép | Root `Layout` áp dụng padding động từ `DisplayServer.get_display_safe_area()` khi khởi chạy. |
| **Draw Calls UI** | `< 60 calls` ở Clean View | Gom icon vào Atlas / SVG Theme; hạn chế lồng quá nhiều `PanelContainer` thừa. |

---

## 2. THIẾT KẾ CƠ SỞ DỮ LIỆU & KIẾN TRÚC LUỒNG DỮ LIỆU

### 2.1. Kiến trúc Phân tầng (Layered Architecture)
```text
+-------------------------------------------------------------------------+
| PRESENTATION LAYER (.tscn Scenes — Không chứa Logic nghiệp vụ)          |
|   BlenderUI -> TopBar | Viewport | Timeline | Outliner | Properties ... |
+------------------------------------+------------------------------------+
                                     | Bắn Action / Lắng nghe Signal
                                     v
+-------------------------------------------------------------------------+
| APPLICATION & COMMAND LAYER (CommandBus + UndoRedoManager)              |
|   Execute(Cmd) -> Ghi HistoryStack -> Cho phép Undo / Redo / F9 Adjust  |
+------------------------------------+------------------------------------+
                                     | Đọc / Ghi trạng thái chuẩn hóa
                                     v
+-------------------------------------------------------------------------+
| DATABASE & STATE LAYER (Single Source of Truth)                         |
|   1. StateStore (In-Memory Scene Graph, Active Tool, Selection, Panels) |
|   2. Registry (tools.json, workspaces.json, menus.json, tokens.json)    |
|   3. Persistence DB (SQLite / JSON .bui project, user://prefs.json)     |
+-------------------------------------------------------------------------+
```

---

### 2.2. Schema Cơ sở dữ liệu Hệ thống (SQLite / Relational Spec)
Dùng để lưu **User Preferences**, **Recent Projects**, **Custom Keymaps**, **Workspace Presets** và **Asset Metadata** (`data/schemas/database.sql`):

```sql
-- 1. Quản lý lịch sử dự án gần đây (SplashScreen -> Recent)
CREATE TABLE recent_projects (
    id              TEXT PRIMARY KEY,
    name            TEXT NOT NULL,
    file_path       TEXT NOT NULL UNIQUE,
    thumbnail_path  TEXT,
    last_opened_at  INTEGER NOT NULL,
    vertex_count    INTEGER DEFAULT 0,
    object_count    INTEGER DEFAULT 0
);

-- 2. Cấu hình người dùng (Preferences - 7 danh mục)
CREATE TABLE user_preferences (
    category        TEXT NOT NULL,   -- Interface | Themes | Viewport | Navigation | Keymap | System | SaveLoad
    key             TEXT NOT NULL,
    value_json      TEXT NOT NULL,
    updated_at      INTEGER NOT NULL,
    PRIMARY KEY (category, key)
);

-- 3. Ánh xạ phím tắt & cử chỉ cảm ứng (Keymap)
CREATE TABLE keymap_bindings (
    action_id       TEXT PRIMARY KEY, -- vd: "transform.move", "view.toggle_toolbar"
    preset_name     TEXT NOT NULL,    -- "Blender" | "Industry" | "MobileTouch"
    key_chord       TEXT,             -- vd: "G", "Ctrl+Tab", "Shift+D"
    touch_gesture   TEXT,             -- vd: "1F_Drag_Gizmo", "2F_Drag", "Pinch", "LongPress"
    context_scope   TEXT NOT NULL     -- "Global" | "Viewport3D" | "Timeline" | "Outliner"
);

-- 4. Trạng thái bật/tắt các vùng UI theo từng Workspace
CREATE TABLE workspace_layouts (
    workspace_id    TEXT PRIMARY KEY, -- "Layout", "Modeling", ...
    panel_flags_json TEXT NOT NULL,   -- {"toolbar": false, "sidebar": false, "timeline": false, ...}
    split_ratios_json TEXT NOT NULL   -- {"columns": 0.75, "primary": 0.72, "side": 0.45}
);
```

---

### 2.3. Schema Dữ liệu Cảnh 3D & Lệnh F9 (`data/schemas/scene_graph.schema.json`)
Mô hình hóa dữ liệu trong `StateStore` cho **Outliner**, **Properties (15 Tabs)**, **Timeline**, và **Adjust Last Operation (F9)**:

```json
{
  "project": {
    "version": "2.0.0",
    "active_scene_id": "scene_main",
    "active_workspace": "Layout"
  },
  "scenes": [
    {
      "id": "scene_main",
      "name": "Scene",
      "active_view_layer_id": "vl_default",
      "frame_current": 1,
      "frame_start": 1,
      "frame_end": 250,
      "unit_system": "METRIC",
      "collections": [
        {
          "id": "col_root",
          "name": "Scene Collection",
          "parent_id": null,
          "flags": { "selectable": true, "hide_viewport": false, "disable_render": false }
        }
      ],
      "objects": [
        {
          "id": "obj_cube_01",
          "name": "Cube",
          "type": "MESH",
          "collection_id": "col_root",
          "parent_id": null,
          "transform": {
            "location": [0.0, 0.0, 0.0],
            "rotation_euler": [0.0, 0.0, 0.0],
            "scale": [1.0, 1.0, 1.0]
          },
          "flags": { "selectable": true, "hide_viewport": false, "disable_render": false },
          "modifiers": [],
          "constraints": [],
          "material_slots": ["mat_default"],
          "keyframes": []
        }
      ]
    }
  ],
  "command_history": {
    "max_steps": 32,
    "last_operator": {
      "op_id": "mesh.primitive_cube_add",
      "label": "Add Cube",
      "params": { "size": 2.0, "align": "WORLD", "location": [0, 0, 0], "generate_uvs": true }
    }
  }
}
```

---

### 2.4. Design Tokens Chuẩn (`data/tokens/design_tokens.json`)
Tất cả kích thước, khoảng cách và màu sắc lấy từ bộ token thống nhất:

```json
{
  "touch": {
    "min_target_dp": 44,
    "header_height_dp": 44,
    "status_height_dp": 28,
    "toolbar_width_dp": 56,
    "sidebar_width_dp": 260,
    "modal_margin_dp": 20
  },
  "spacing": { "xs": 2, "sm": 4, "md": 8, "lg": 12, "xl": 20 },
  "breakpoints": {
    "compact_mobile_max_w": 767,
    "tablet_landscape_min_w": 768,
    "desktop_min_w": 1200
  },
  "palette_blender_dark": {
    "bg_window": "#1D1D1D",
    "bg_panel": "#282828",
    "bg_header": "#303030",
    "bg_input": "#3D3D3D",
    "accent_primary": "#4772B3",
    "accent_active_axis_x": "#E64555",
    "accent_active_axis_y": "#62A844",
    "accent_active_axis_z": "#3B7DE0",
    "text_primary": "#E5E5E5",
    "text_muted": "#9E9E9E"
  }
}
```

---

## 3. BẢN VẼ KỸ THUẬT, LUỒNG INPUT & QUY CHUẨN ĐẶT TÊN SẠCH

### 3.1. Bộ Luật Đặt Tên Nghiêm Ngặt (Strict Naming Contract)
1. **File `.tscn` & thư mục:** Dùng `snake_case` chuẩn Godot (`blender_ui.tscn`, `top_bar.tscn`, `viewport_header.tscn`).
2. **Node trong Scene Tree:** Dùng `PascalCase` chuẩn Godot (`TopBar`, `Workspaces`, `Location`, `X`).
3. **CẤM LẶP TÊN CHA (Zero-Parent-Repetition / DRY Hierarchy):**
   * Node con **tuyệt đối không** nhắc lại từ khóa của Node cha hoặc Node tổ tiên.
   * *ĐÚNG:* `Transform/Location/X`, `Timeline/Header`, `Outliner/Header`, `Workspaces/Layout`, `SplashScreen/Dialog/Footer/Close`, `Viewport/Stage/Overlay/HUD/Info`.
   * *SAI (Cấm):* `Location_Axes/Location_X`, `Timeline/Timeline_Header`, `Workspaces/Btn_Workspace_Layout`, `SplashScreen/Splash_Window/Splash_Footer/Btn_Close_Splash`.
4. **CẤM LẠM DỤNG PREFIX/SUFFIX (Zero-Type-Affix):**
   * **Cấm hoàn toàn** tiền tố kiểu Node (`Btn_`, `Lbl_`, `Pnl_`, `Chk_`, `Cbo_`, `Sld_`) và hậu tố dư thừa (`_Row`, `_VBox`, `_HBox`, `_Panel`, `_Layout`, `_Container`).
   * Đặt tên thuần túy theo **Vai trò Nghiệp vụ / Chức năng** (`Move`, `Rotate`, `Scale`, `Snap`, `XRay`, `Close`, `Search`, `Pin`).

---

### 3.2. Sơ đồ Kiến trúc Đóng gói & Luồng Điều hướng Input (Input & Event Architecture)

```text
[Chạm / Chuột / Phím]
        |
        v
+-----------------------+     Chặn nếu trúng Modal      +-----------------------------+
| ModalLayer            |------------------------------>| Preferences / Splash / Menu |
| (Mouse = Ignore trống)|                               +-----------------------------+
+-----------+-----------+
            | Xuyên qua nếu Modal đang ẩn / vùng trống
            v
+-----------------------+     Chặn nếu trúng UI         +-----------------------------+
| Main UI Panels        |------------------------------>| TopBar / Outliner / Props   |
+-----------+-----------+                               +-----------------------------+
            | Đi vào Viewport/Stage
            v
+-----------------------+     Chặn nếu trúng nút/panel  +-----------------------------+
| Viewport/Stage/Overlay|------------------------------>| Header / Toolbar / Sidebar  |
| (Mouse = Ignore trống)|                               +-----------------------------+
+-----------+-----------+
            | Xuyên thẳng xuống 3D Canvas
            v
+-------------------------------------------------------------------------+
| Gesture & Gizmo Arbitrator (SubViewportContainer -> SubViewport -> World)|
|  • Tap nhanh        -> Raycast Select Object / 3D Cursor                |
|  • Long-Press 0.45s -> Hiện ContextMenu tại điểm chạm                   |
|  • Kéo trúng Gizmo  -> Thực thi Move / Rotate / Scale Command           |
|  • 1-Finger Drag    -> Orbit Camera (Turntable / Trackball)             |
|  • 2-Finger Drag    -> Pan Camera                                       |
|  • 2-Finger Pinch   -> Zoom Camera                                      |
+-------------------------------------------------------------------------+
```

---

### 3.3. Sơ đồ Cây Node Đã Chuẩn hóa (Clean DRY Trees cho Toàn bộ 15 `.tscn`)

#### 1. `blender_ui.tscn` (Root Assembly)
```text
BlenderUI (Control)                     [Full Rect]
 ├── Layout (VBoxContainer)             [Full Rect, Separation = 0]
 │    ├── TopBar                        (Instance top_bar.tscn)
 │    ├── Columns (HSplitContainer)     [Fill + Expand]
 │    │    ├── Primary (VSplitContainer)[Stretch Ratio = 3.0]
 │    │    │    ├── Viewport            (Instance viewport.tscn)
 │    │    │    └── Timeline            (Instance timeline.tscn)       [Visible = Off]
 │    │    └── Side (VSplitContainer)   [Stretch Ratio = 1.0]          [Visible = Off]
 │    │         ├── Outliner            (Instance outliner.tscn)       [Visible = Off]
 │    │         └── Properties          (Instance properties.tscn)     [Visible = Off]
 │    └── StatusBar                     (Instance status_bar.tscn)     [Visible = Off]
 └── ModalLayer (Control)               [Full Rect, Mouse = Ignore]
      ├── Preferences                   (Instance preferences.tscn)    [Visible = Off]
      ├── SplashScreen                  (Instance splash_screen.tscn)  [Visible = Off]
      ├── ContextMenu                   (Instance context_menu.tscn)   [Visible = Off]
      └── Tooltip                       (Instance tooltip.tscn)        [Visible = Off]
```

#### 2. `top_bar.tscn`
```text
TopBar (PanelContainer)                 [MinSize Y = 44]
 └── Scroll (ScrollContainer)           [H-Scroll = Auto, V-Scroll = Disabled]
      └── Items (HBoxContainer)         [Separation = 6]
           ├── Splash (Button)          [MinSize = 44x40]
           ├── Menu (MenuBar)
           │    ├── File (PopupMenu)
           │    ├── Edit (PopupMenu)
           │    ├── Render (PopupMenu)
           │    ├── Window (PopupMenu)  [Checkable: Timeline, Outliner, Properties, StatusBar]
           │    └── Help (PopupMenu)
           ├── Divider (VSeparator)
           ├── Workspaces (HBoxContainer)
           │    ├── Layout, Modeling, Sculpting, UVEditing, TexturePaint,
           │    │   Shading, Animation, Rendering, Compositing, Scripting (Button, Toggle)
           │    └── Add (Button)
           ├── Spacer (Control)         [H-Expand]
           ├── Scene (HBoxContainer)
           │    ├── Selector (OptionButton)
           │    ├── Create (Button)
           │    └── Delete (Button)
           ├── ViewLayer (HBoxContainer)
           │    ├── Selector (OptionButton)
           │    └── Create (Button)
           └── Settings (Button)        [MinSize = 44x40]
```

#### 3. `viewport.tscn` & 4 Sub-Scene trong `viewport/`
```text
Viewport (VBoxContainer)                [Fill + Expand]
 ├── Header (Instance viewport_header.tscn)
 └── Stage (Control)                    [Fill + Expand, Clip Contents = On]
      ├── Canvas (SubViewportContainer) [Full Rect, Stretch = On, Mouse = Pass]
      │    └── RenderTarget (SubViewport)
      │         └── World (Node3D)
      │              ├── Camera (Camera3D)
      │              ├── Sun (DirectionalLight3D)
      │              ├── Environment (WorldEnvironment)
      │              ├── Cube (MeshInstance3D)
      │              ├── FloorGrid (MeshInstance3D)
      │              └── Axes (Node3D)
      └── Overlay (Control)             [Full Rect, Mouse = Ignore]
           ├── HUD (VBoxContainer)      [Top Left (72, 8), Mouse = Ignore]
           │    ├── Info (Label)        [Visible = Off]
           │    └── Stats (Label)       [Visible = Off]
           ├── DrawerHandles (Control)  [Full Rect, Mouse = Ignore]
           │    ├── Left (Button)       [Top Left (8, 8), 44x44]
           │    └── Right (Button)      [Top Right (-52, 8), 44x44]
           ├── Toolbar                  (Instance toolbar.tscn)        [Visible = Off]
           ├── Navigation (VBoxContainer)[Top Right (-148, 8), Mouse = Ignore]
           │    ├── Compass (PanelContainer)                           [Visible = Off]
           │    │    └── Axes (HBoxContainer -> X, Y, Z [Button])
           │    └── TouchPad (VBoxContainer)                           [Visible = Off]
           │         └── Zoom, Pan, Camera, Projection (Button, 44x44)
           ├── Sidebar                  (Instance sidebar.tscn)        [Visible = Off]
           └── AdjustLastOperation      (Instance adjust_last_operation.tscn) [Visible = Off]
```

* **`viewport_header.tscn`** (`Header` `PanelContainer`, MinSize Y = `44`):
  `Scroll` -> `Items` (`EditorType`, `Mode`, `Menu` [`View`, `Select`, `Add`, `Object`], `Divider`, `Orientation`, `Pivot`, `Snap` [`Toggle`, `Target`], `Proportional` [`Toggle`, `Falloff`], `Spacer`, `Gizmos` [`Toggle`, `Options`], `Overlays` [`Toggle`, `Options`], `XRay`, `Shading` [`Wireframe`, `Solid`, `MaterialPreview`, `Rendered`, `Options`]).
* **`toolbar.tscn`** (`Toolbar` `PanelContainer`, Anchors `Left Wide`, MinSize X = `56`):
  `Scroll` -> `Actions` (`VBoxContainer`) -> `SelectBox`, `Cursor`, `SepSelect`, `Move`, `Rotate`, `Scale`, `Transform`, `SepTransform`, `Annotate`, `Measure`, `SepCreate`, `AddCube` *(mỗi nút `48x44`)*!
* **`sidebar.tscn`** (`Sidebar` `PanelContainer`, Anchors `Right Wide`, MinSize X = `260`):
  `Tabs` (`TabContainer`) -> `Item` | `Tool` | `View` (`ScrollContainer` -> `Body` -> Collapsible Sections `Transform` -> `Location/X/Y/Z`, `Rotation/X/Y/Z`, `Scale/X/Y/Z`, `Dimensions/X/Y/Z`; `ActiveTool`; `Lens` -> `FocalLength`, `ClipStart`, `ClipEnd`; `Cursor3D`; `Lock`).
* **`adjust_last_operation.tscn`** (`AdjustLastOperation` `PanelContainer`, Anchors `Bottom Left`):
  `Body` -> `Bar` (`Collapse`, `Title`, `Close`), `Params` (`Size` [`Label`, `Value`], `Align` [`Label`, `Selector`], `Location` [`Label`, `X`, `Y`, `Z`], `GenerateUVs`).

#### 4. `timeline.tscn`, `outliner.tscn`, `properties.tscn`, `status_bar.tscn`
* **`timeline.tscn`** (`Timeline` `VBoxContainer`):
  `Header` (`Scroll` -> `Items`: `EditorType`, `Menu` [`View`, `Marker`, `Playback`], `SpacerA`, `Transport` [`JumpStart`, `PrevKey`, `PlayReverse`, `PlayForward`, `NextKey`, `JumpEnd`], `Keying` [`AutoKey`, `Set`], `SpacerB`, `Range` [`Current`, `Preview`, `Start`, `End`]) + `Body` (`HSplitContainer`: `Channels` [`VBoxContainer`: `Filter`, `Tree`] + `Track` [`VBoxContainer`: `Scrubber` -> `Slider`, `CanvasScroll` -> `KeyCanvas`]).
* **`outliner.tscn`** (`Outliner` `VBoxContainer`):
  `Header` (`Items`: `EditorType`, `DisplayMode`, `Search`, `Filter`, `NewCollection`) + `Content` (`PanelContainer` -> `Tree`, 4 cột).
* **`properties.tscn`** (`Properties` `VBoxContainer`):
  `Header` (`Items`: `EditorType`, `Search`, `Pin`, `Options`) + `Breadcrumb` (`Path`) + `Body` (`HBoxContainer`: `Rail` [`ScrollContainer` -> `Tabs`: 15 nút tab `44x44`] + `Pages` [`TabContainer`, `tabs_visible = false`: `Tool`, `Render`, `Output`, `ViewLayer`, `Scene`, `World`, `Collection`, `Object`, `Modifiers`, `Particles`, `Physics`, `Constraints`, `ObjectData`, `Material`, `Texture`]).
  *(Bên trong mỗi Section đóng mở dùng cặp chuẩn tương thích 100% Godot 4.3–4.6+: `SectionName` (`VBoxContainer`) -> `Toggle` (`Button`, `toggle_mode = true`) + `Fields` (`VBoxContainer` / `GridContainer`), tránh phụ thuộc node mới `FoldableContainer` nếu team có máy chạy Godot 4.3/4.4).*
* **`status_bar.tscn`** (`StatusBar` `PanelContainer`, MinSize Y = `28`):
  `Items` (`Hints`, `DivA`, `Message`, `Progress`, `DivB`, `Stats`).

#### 5. Modals (`preferences.tscn`, `splash_screen.tscn`, `context_menu.tscn`, `tooltip.tscn`)
* **`preferences.tscn`**: `Preferences` -> `Backdrop`, `Margin` -> `Dialog` -> `Body` -> `TitleBar` (`Title`, `Search`, `Close`), `Split` (`Categories` [`Interface`, `Themes`, `Viewport`, `Navigation`, `Keymap`, `System`, `SaveLoad`], `Pages` [`Interface`, `Themes`, `Viewport`, `Navigation`, `Keymap`, `System`, `SaveLoad`]), `Footer` (`AutoSave`, `Spacer`, `Reset`, `Save`).
* **`splash_screen.tscn`**: `SplashScreen` -> `Backdrop`, `Dialog` -> `Body` -> `Banner` (`Artwork`, `Title`, `Version`), `Columns` (`NewFile` [`General`, `Animation2D`, `Sculpting`, `VFX`, `VideoEditing`], `Recent` [`Open`, `Recover`, `List`]), `Footer` (`Close`).
* **`context_menu.tscn`**: `ContextMenu` -> `Items` (`Title`, `DivHeader`, `ShadeSmooth`, `ShadeFlat`, `DivEdit`, `Subdivide`, `Duplicate`, `OriginToGeometry`, `Parent`, `ConvertTo`, `DivDanger`, `Delete`).
* **`tooltip.tscn`**: `Tooltip` -> `Margin` -> `Content` (`Title`, `Description`, `Divider`, `Shortcut`).

---

## 4. SINH CODE `.tscn` TRỰC TIẾP (ZERO-MANUAL-CLICK PIPELINE)

Thay vì tạo thủ công bằng tay trên màn hình điện thoại, toàn bộ Scene được xây dựng trực tiếp bằng **mã nguồn `.tscn` chuẩn `format=3`** (có thể dán thẳng vào file `.tscn` hoặc sinh tự động qua `tools/scene_generator.gd`).

### 4.1. Code `.tscn` Chuẩn Production-Ready — Các Scene Cốt Lõi

#### File 1: `res://scenes/ui/modals/tooltip.tscn`
```ini
[gd_scene format=3]

[node name="Tooltip" type="PanelContainer"]
layout_mode = 3
anchors_preset = 0
offset_right = 240.0
offset_bottom = 96.0
custom_minimum_size = Vector2(240, 0)
mouse_filter = 2

[node name="Margin" type="MarginContainer" parent="."]
layout_mode = 2
mouse_filter = 2
theme_override_constants/margin_left = 10
theme_override_constants/margin_top = 8
theme_override_constants/margin_right = 10
theme_override_constants/margin_bottom = 8

[node name="Content" type="VBoxContainer" parent="Margin"]
layout_mode = 2
mouse_filter = 2
theme_override_constants/separation = 4

[node name="Title" type="Label" parent="Margin/Content"]
layout_mode = 2
text = "Move"

[node name="Description" type="Label" parent="Margin/Content"]
custom_minimum_size = Vector2(220, 0)
layout_mode = 2
text = "Di chuyển đối tượng hoặc đỉnh đang chọn theo trục tọa độ."
autowrap_mode = 3

[node name="Divider" type="HSeparator" parent="Margin/Content"]
layout_mode = 2
mouse_filter = 2

[node name="Shortcut" type="Label" parent="Margin/Content"]
layout_mode = 2
text = "Phím tắt: G  |  Chạm: Kéo mũi tên Gizmo"
```

#### File 2: `res://scenes/ui/viewport/toolbar.tscn` (Đủ 9 công cụ, Touch Target `>= 44x44`)
```ini
[gd_scene format=3]

[node name="Toolbar" type="PanelContainer"]
layout_mode = 3
anchors_preset = 9
anchor_bottom = 1.0
offset_left = 8.0
offset_top = 60.0
offset_right = 64.0
offset_bottom = -8.0
grow_vertical = 2
custom_minimum_size = Vector2(56, 0)

[node name="Scroll" type="ScrollContainer" parent="."]
layout_mode = 2
horizontal_scroll_mode = 0

[node name="Actions" type="VBoxContainer" parent="Scroll"]
layout_mode = 2
size_flags_horizontal = 3
theme_override_constants/separation = 4

[node name="SelectBox" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Select Box — Kéo khung chọn nhiều đối tượng. Phím tắt: B / W"
focus_mode = 0
toggle_mode = true
button_pressed = true
text = "[ ]"

[node name="Cursor" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "3D Cursor — Đặt tâm con trỏ 3D làm gốc thao tác. Chạm trực tiếp bề mặt."
focus_mode = 0
toggle_mode = true
text = "⌖"

[node name="SepSelect" type="HSeparator" parent="Scroll/Actions"]
layout_mode = 2

[node name="Move" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Move — Di chuyển đối tượng dọc theo trục X/Y/Z. Phím tắt: G"
focus_mode = 0
toggle_mode = true
text = "✥"

[node name="Rotate" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Rotate — Xoay đối tượng quanh tâm Pivot. Phím tắt: R"
focus_mode = 0
toggle_mode = true
text = "↻"

[node name="Scale" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Scale — Thu phóng đối tượng theo trục hoặc đồng đều. Phím tắt: S"
focus_mode = 0
toggle_mode = true
text = "⤢"

[node name="Transform" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Transform — Hiển thị đồng thời bộ tay nắm Move, Rotate và Scale."
focus_mode = 0
toggle_mode = true
text = "❖"

[node name="SepTransform" type="HSeparator" parent="Scroll/Actions"]
layout_mode = 2

[node name="Annotate" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Annotate — Vẽ ghi chú trực tiếp lên khung nhìn 3D."
focus_mode = 0
toggle_mode = true
text = "✎"

[node name="Measure" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Measure — Đo khoảng cách và góc trong không gian 3D."
focus_mode = 0
toggle_mode = true
text = "📏"

[node name="SepCreate" type="HSeparator" parent="Scroll/Actions"]
layout_mode = 2

[node name="AddCube" type="Button" parent="Scroll/Actions"]
custom_minimum_size = Vector2(48, 44)
layout_mode = 2
tooltip_text = "Add Cube — Kéo vẽ khối hộp tương tác trực tiếp trên mặt sàn."
focus_mode = 0
toggle_mode = true
text = "🧊"
```

#### File 3: `res://scenes/ui/viewport/viewport.tscn` (Lắp ráp Modular + Mobile Clean View)
```ini
[gd_scene format=3]

[ext_resource type="PackedScene" path="res://scenes/ui/viewport/viewport_header.tscn" id="1_header"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/toolbar.tscn" id="2_toolbar"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/sidebar.tscn" id="3_sidebar"]
[ext_resource type="PackedScene" path="res://scenes/ui/viewport/adjust_last_operation.tscn" id="4_f9"]

[sub_resource type="BoxMesh" id="BoxMesh_cube"]

[sub_resource type="PlaneMesh" id="PlaneMesh_grid"]
size = Vector2(10, 10)

[node name="Viewport" type="VBoxContainer"]
layout_mode = 3
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
size_flags_horizontal = 3
size_flags_vertical = 3
theme_override_constants/separation = 0

[node name="Header" parent="." instance=ExtResource("1_header")]
layout_mode = 2

[node name="Stage" type="Control" parent="."]
clip_contents = true
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3
mouse_filter = 1

[node name="Canvas" type="SubViewportContainer" parent="Stage"]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 1
stretch = true

[node name="RenderTarget" type="SubViewport" parent="Stage/Canvas"]
own_world_3d = true
handle_input_locally = false
size = Vector2i(1280, 632)
render_target_update_mode = 4

[node name="World" type="Node3D" parent="Stage/Canvas/RenderTarget"]

[node name="Camera" type="Camera3D" parent="Stage/Canvas/RenderTarget/World"]
transform = Transform3D(0.788011, -0.250406, 0.562436, 0, 0.913545, 0.406737, -0.615661, -0.320513, 0.719884, 4, 3, 5)

[node name="Sun" type="DirectionalLight3D" parent="Stage/Canvas/RenderTarget/World"]
transform = Transform3D(0.819152, 0.40558, -0.40558, 0, 0.707107, 0.707107, 0.573576, -0.579228, 0.579228, 0, 5, 0)
shadow_enabled = true

[node name="Environment" type="WorldEnvironment" parent="Stage/Canvas/RenderTarget/World"]

[node name="Cube" type="MeshInstance3D" parent="Stage/Canvas/RenderTarget/World"]
mesh = SubResource("BoxMesh_cube")

[node name="FloorGrid" type="MeshInstance3D" parent="Stage/Canvas/RenderTarget/World"]
transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, -0.5, 0)
mesh = SubResource("PlaneMesh_grid")

[node name="Axes" type="Node3D" parent="Stage/Canvas/RenderTarget/World"]

[node name="Overlay" type="Control" parent="Stage"]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="HUD" type="VBoxContainer" parent="Stage/Overlay"]
layout_mode = 1
offset_left = 72.0
offset_top = 8.0
offset_right = 400.0
offset_bottom = 64.0
mouse_filter = 2

[node name="Info" type="Label" parent="Stage/Overlay/HUD"]
visible = false
layout_mode = 2
text = "(1) Collection | Cube | User Perspective"

[node name="Stats" type="Label" parent="Stage/Overlay/HUD"]
visible = false
layout_mode = 2
text = "Objects 1/1 | Verts 8 | Edges 12 | Faces 6 | Tris 12"

[node name="DrawerHandles" type="Control" parent="Stage/Overlay"]
layout_mode = 1
anchors_preset = 15
anchor_right = 1.0
anchor_bottom = 1.0
grow_horizontal = 2
grow_vertical = 2
mouse_filter = 2

[node name="Left" type="Button" parent="Stage/Overlay/DrawerHandles"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 1
offset_left = 8.0
offset_top = 8.0
offset_right = 52.0
offset_bottom = 52.0
tooltip_text = "Bật/tắt Toolbar (T-Panel). Phím tắt: T"
focus_mode = 0
toggle_mode = true
text = "›"

[node name="Right" type="Button" parent="Stage/Overlay/DrawerHandles"]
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
text = "‹"

[node name="Toolbar" parent="Stage/Overlay" instance=ExtResource("2_toolbar")]
visible = false
layout_mode = 1

[node name="Navigation" type="VBoxContainer" parent="Stage/Overlay"]
layout_mode = 1
anchors_preset = 1
anchor_left = 1.0
anchor_right = 1.0
offset_left = -152.0
offset_top = 8.0
offset_right = -60.0
offset_bottom = 260.0
grow_horizontal = 0
mouse_filter = 2
theme_override_constants/separation = 6

[node name="Compass" type="PanelContainer" parent="Stage/Overlay/Navigation"]
visible = false
custom_minimum_size = Vector2(88, 48)
layout_mode = 2
tooltip_text = "La bàn trục 3D — Chạm X/Y/Z để xoay thẳng góc nhìn."

[node name="Axes" type="HBoxContainer" parent="Stage/Overlay/Navigation/Compass"]
layout_mode = 2
theme_override_constants/separation = 2

[node name="X" type="Button" parent="Stage/Overlay/Navigation/Compass/Axes"]
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
text = "X"

[node name="Y" type="Button" parent="Stage/Overlay/Navigation/Compass/Axes"]
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
text = "Y"

[node name="Z" type="Button" parent="Stage/Overlay/Navigation/Compass/Axes"]
layout_mode = 2
size_flags_horizontal = 3
focus_mode = 0
text = "Z"

[node name="TouchPad" type="VBoxContainer" parent="Stage/Overlay/Navigation"]
visible = false
layout_mode = 2
size_flags_horizontal = 8
theme_override_constants/separation = 4

[node name="Zoom" type="Button" parent="Stage/Overlay/Navigation/TouchPad"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Kéo lên/xuống để Thu phóng khung nhìn (Zoom)."
focus_mode = 0
text = "🔍"

[node name="Pan" type="Button" parent="Stage/Overlay/Navigation/TouchPad"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Kéo để Di chuyển góc nhìn (Pan)."
focus_mode = 0
text = "✋"

[node name="Camera" type="Button" parent="Stage/Overlay/Navigation/TouchPad"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Chuyển góc nhìn qua Camera chính. Phím tắt: Numpad 0"
focus_mode = 0
text = "📷"

[node name="Projection" type="Button" parent="Stage/Overlay/Navigation/TouchPad"]
custom_minimum_size = Vector2(44, 44)
layout_mode = 2
tooltip_text = "Chuyển Phối cảnh / Trực giao. Phím tắt: Numpad 5"
focus_mode = 0
text = "◩"

[node name="Sidebar" parent="Stage/Overlay" instance=ExtResource("3_sidebar")]
visible = false
layout_mode = 1

[node name="AdjustLastOperation" parent="Stage/Overlay" instance=ExtResource("4_f9")]
visible = false
layout_mode = 1
```

#### File 4: `res://scenes/blender_ui.tscn` (Scene Gốc — Không Warning SplitContainer)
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
layout_mode = 2

[node name="Side" type="VSplitContainer" parent="Layout/Columns"]
visible = false
layout_mode = 2
size_flags_horizontal = 3
size_flags_vertical = 3

[node name="Outliner" parent="Layout/Columns/Side" instance=ExtResource("4_outliner")]
visible = false
layout_mode = 2

[node name="Properties" parent="Layout/Columns/Side" instance=ExtResource("5_properties")]
visible = false
layout_mode = 2

[node name="StatusBar" parent="Layout" instance=ExtResource("6_status")]
visible = false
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
layout_mode = 1

[node name="SplashScreen" parent="ModalLayer" instance=ExtResource("8_splash")]
visible = false
layout_mode = 1

[node name="ContextMenu" parent="ModalLayer" instance=ExtResource("9_context")]
visible = false
layout_mode = 1

[node name="Tooltip" parent="ModalLayer" instance=ExtResource("10_tooltip")]
visible = false
layout_mode = 1
```

---

### 4.2. Quy trình Sinh Đồng loạt & Kiểm toán Tự động (`tools/scene_generator.gd` & `scene_auditor.gd`)
Thay vì bấm tay hàng trăm lần trên điện thoại để dựng 11 file `.tscn` còn lại (`top_bar.tscn`, `viewport_header.tscn`, `sidebar.tscn`, `adjust_last_operation.tscn`, `timeline.tscn`, `outliner.tscn`, `properties.tscn`, `status_bar.tscn`, `preferences.tscn`, `splash_screen.tscn`, `context_menu.tscn`):
1. Lưu cấu trúc khai báo cây Node hoặc sinh trực tiếp file văn bản `.tscn` theo định dạng `[gd_scene format=3]` từ `PackedScene.pack()` thông qua `EditorScript` (`File -> Run` trong Godot Editor trên Android/PC).
2. Mọi file sinh ra phải vượt qua bộ kiểm toán `scene_auditor.gd` tự động kiểm tra 5 quy tắc trước khi commit:
   * **Rule 1 (Zero Parent Repetition):** Không có cặp `(parent, child)` nào chia sẻ cùng từ gốc trong tên Node.
   * **Rule 2 (Zero Prefix/Suffix Abuse):** Không có Node nào bắt đầu bằng `Btn_`, `Lbl_`, `Pnl_`, `Chk_` hay kết thúc bằng `_VBox`, `_HBox`, `_Panel`, `_Row`.
   * **Rule 3 (Touch Target >= 44dp):** Mọi `BaseButton` có `custom_minimum_size.x >= 44` và `.y >= 44` (trừ nút thu nhỏ đặc biệt trên StatusBar).
   * **Rule 4 (SplitContainer Pair Check):** Mọi `HSplitContainer`/`VSplitContainer` phải có đúng `>= 2` con thuộc lớp `Container`.
   * **Rule 5 (Clean Mobile Default):** Các instance phụ trong `Viewport` và `BlenderUI` mặc định `visible = false` nhưng trong file gốc của chính nó phải `visible = true`.
