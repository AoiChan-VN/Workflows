# 08. PROJECT STRUCTURE, BUILD PIPELINE & AI EXECUTION WORKFLOW
**DOCUMENT ID:** `DOC-08` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **DEPENDENCIES:** `DOC-01` -> `DOC-07`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này cung cấp bản đồ cây thư mục đầy đủ nhất của dự án (`res://`), tệp cấu hình `project.godot` chuẩn xác (chỉ 1 Autoload `GameEngine` duy nhất), lộ trình xây dựng từng bước từ lõi ra ngoài (Bottom-Up Build Order 7 Milestones) và quy trình kiểm thử QA bắt buộc trước khi xuất bản lên Android/iOS.

---

## 1. BẢN ĐỒ CÂY THƯ MỤC ĐẦY ĐỦ CỦA DỰ ÁN (`res://`)

```text
res://
├── llms.txt                                     [Bản đồ chỉ mục gốc để AI quét toàn bộ Repo]
├── project.godot                                [Cấu hình chuẩn Mobile: 60Hz Physics, GLES3/Mobile, 1 Autoload]
├── .github/
│   └── workflows/
│       └── build-ai-context.yml                 [GitHub Action tự động gộp docs/0*.md -> AI_FULL_CONTEXT.md]
│
├── docs/                                        [BỘ 8 TÀI LIỆU KIẾN TRÚC CHUẨN STUDIO AAA]
│   ├── AI_FULL_CONTEXT.md                       (Tệp gộp tự động toàn bộ 8 tài liệu cho AI đọc 1 lần)
│   ├── 01_CORE_ENGINE_AND_SUBSYSTEMS.md         (1 Autoload GameEngine, EngineSubsystem, 60Hz Physics/120Hz Render)
│   ├── 02_MEMORY_ARCHITECTURE_AND_POOLS.md      (2 Tầng Bộ Nhớ chống OOM máy 4GB & 4 Bể đối tượng chuyên biệt)
│   ├── 03_LOCAL_LEVELDB_PERSISTENCE.md          (Lưu trữ cục bộ LevelDB: MemTable + WAL CRC32 + ZSTD & user://)
│   ├── 04_LIVEOPS_CDN_AND_LOCALIZATION.md       (Hot-Update Fail-Safe Cloudflare/GitHub & Đa ngôn ngữ .po/.bbcode)
│   ├── 05_GAMELOOP_AND_DATA_DRIVEN_COMBAT.md    (Master GameLoop, Combo Graph, Block/Parry, Status Effects & AI)
│   ├── 06_WORLD_CULLING_MULTIMESH_AND_SHADERS.md (Culling 3 tầng, Quản lý MultiMesh tự động, PSOPrewarmer & Shaders)
│   ├── 07_MOBILE_UI_UX_AND_FULL_SETTINGS.md     (Giao diện 2026-2027, Balo 3-Tab PUBG, Lock-on % & Full Settings)
│   └── 08_PROJECT_STRUCTURE_AND_BUILD_PIPELINE.md (Cây thư mục, project.godot, Lộ trình Build 7 Milestones & QA)
│
├── content/                                     [TẦNG 3: NỘI DUNG GAME, NGHỆ THUẬT & DỮ LIỆU TĨNH]
│   ├── art/
│   │   ├── characters/                          (Mesh, Skeleton, AnimationTree của Player & Mobs)
│   │   ├── environments/                        (Mesh địa hình liên tục, kiến trúc, đá, Occluders, HLOD)
│   │   ├── vegetation/                          (Mesh cây, cỏ tối ưu cho MultiMeshInstance3D)
│   │   ├── items/                               (Mesh vũ khí, vật phẩm rơi 3D, icon trang bị 2D)
│   │   └── liquids/                             (Normal map, texture mặt nước & dung nham)
│   ├── vfx/                                     (Particle textures, mesh trails, impact decals)
│   ├── shaders/
│   │   ├── toon_mobile.gdshader                 (Cel-shading 2 nấc + Rim Light + Instance Hit Flash)
│   │   ├── vegetation_wind.gdshader             (Vertex displacement gió theo global parameter)
│   │   └── stylized_water.gdshader              (Dual-layer normal scroll + depth shore foam)
│   ├── audio/                                   (BGM nén OGG, SFX chiến đấu nén WAV/OGG)
│   ├── fonts/                                   (Font chữ hỗ trợ đầy đủ tiếng Việt & đa ngôn ngữ)
│   ├── schemas/
│   │   ├── live_ops_config.json                 (Công tắc Bật/Tắt Hot-Update & URL Web/CDN tách biệt)
│   │   ├── items.json                           (Thông số vũ khí, trang bị, vật phẩm tiêu hao)
│   │   ├── skills.json                          (Combo Graph, Frame Data, Parry, VFX ID, Status Effect ID)
│   │   ├── status_effects.json                  (Định nghĩa Burn, Freeze, Stun, Poison, Armor Break)
│   │   ├── actors.json                          (Chỉ số HP, tốc độ, tầm nhìn AI, bảng tỷ lệ rơi đồ)
│   │   └── quality_tiers.json                   (Preset đồ họa: Mượt / Cân bằng / HD / Cực đại)
│   └── locales/
│       ├── vi/
│       │   ├── strings/
│       │   │   ├── ui_hud.po                    (Văn bản giao diện, nút bấm, cài đặt - viết thuần text)
│       │   │   └── catalog.po                   (Tên ngắn vật phẩm, kỹ năng, quái vật)
│       │   └── lore/                            (Văn bản dài load theo yêu cầu, không chiếm RAM)
│       │       ├── items/
│       │       │   └── sword_origin.bbcode
│       │       └── quests/
│       │           └── chapter_01.bbcode
│       └── en/
│           ├── strings/
│           │   ├── ui_hud.po
│           │   └── catalog.po
│           └── lore/
│               └── ...
│
└── source/                                      [MÃ NGUỒN PHÂN TÁCH ENGINE FRAMEWORK VS GAMEPLAY]
    ├── engine/                                  [TẦNG 1: CORE FRAMEWORK TÁI SỬ DỤNG 100%]
    │   ├── core/
    │   │   ├── game_engine.gd                   (Autoload DUY NHẤT: Quản lý vòng đời các EngineSubsystem)
    │   │   ├── engine_subsystem.gd              (Lớp cơ sở trừu tượng cho mọi hệ thống con)
    │   │   ├── signal_subsystem.gd              (Kênh tín hiệu nội bộ 0 cấp phát rác)
    │   │   ├── config_subsystem.gd              (Quản lý user://config/preferences.cfg & Graphics/Audio)
    │   │   ├── platform_subsystem.gd            (Xử lý Mobile Suspend khi ẩn app vs Graceful Shutdown)
    │   │   └── audio_pool.gd                    (Bể tái sử dụng AudioStreamPlayer3D & Priority Stealing)
    │   ├── memory/
    │   │   └── memory_subsystem.gd              (Giám sát RAM, chuyển Vùng an toàn & Dynamic Resolution)
    │   ├── storage/
    │   │   ├── binary_wal_storage.gd            (Lõi LevelDB: MemTable + WAL CRC32 + ZSTD Atomic Write)
    │   │   └── save_subsystem.gd                (Quản lý Profile & WorldDelta Save, Backup & khôi phục lỗi)
    │   ├── live_ops/
    │   │   ├── live_ops_subsystem.gd            (Fail-Safe Hot-Update: Tắt/bật được, Rolling Single .pck)
    │   │   └── portal_bridge.gd                 (Mở trang Giới thiệu/Wiki/Hướng dẫn từ URL trong config)
    │   ├── rendering/
    │   │   ├── pso_prewarmer.gd                 (Biên dịch trước 100% Shaders lúc Boot chống giật khung hình)
    │   │   ├── vfx_pool.gd                      (Bể tái sử dụng Particles/Trails với cơ chế Ring-Buffer)
    │   │   ├── environment_fx.gd                (Điều khiển gió, sóng nước, sương mù tầm xa)
    │   │   └── procedural_multimesh_scatter.gd  (Rải cây/cỏ/đá tự động vào MultiMeshInstance3D theo địa hình)
    │   └── spatial/
    │       └── spatial_culling_subsystem.gd     (Lưới tọa độ ảo 32x32m lọc Bật/Tắt hiển thị quanh Player)
    │
    ├── gameplay/                                [TẦNG 2: LÕI GAMEPLAY ACTION-RPG]
    │   ├── data/
    │   │   ├── catalog_subsystem.gd             (Kho dữ liệu tĩnh O(1) đọc từ schemas/*.json)
    │   │   └── locale_subsystem.gd              (Nạp .po vào TranslationServer & đọc .bbcode theo yêu cầu)
    │   ├── world/
    │   │   ├── world_state.gd                   (Nguồn chân lý duy nhất giữ toàn bộ trạng thái thế giới)
    │   │   └── region_01_valley.tscn            (Bản đồ vùng liên tục chứa Mesh, MultiMesh, Occluders, HLOD)
    │   ├── combat/
    │   │   ├── master_game_loop.gd              (Điều phối _physics_process 60Hz, Input Buffer, Hit-Stop)
    │   │   ├── combat_formulas.gd               (Công thức sát thương, chí mạng, giảm giáp - static func)
    │   │   ├── status_effect_instance.gd        (Đối tượng hiệu ứng bất lợi: Burn, Freeze, Stun, Poison)
    │   │   └── actor_pool.gd                    (Bể đối tượng chuyên biệt cho Quái vật & Vật phẩm rơi)
    │   ├── actors/
    │   │   ├── action_camera.gd                 (Camera góc nhìn thứ 3, Directional Lock-on %, SpringArm)
    │   │   ├── combat_actor.gd                  (FSM 6 trạng thái, Combo Graph, Block/Parry, Back-Camera Culling)
    │   │   ├── enemy_brain.gd                   (AI FSM: Patrol, Pursuit, Telegraph Attack, 5Hz off-screen)
    │   │   ├── swarm_multimesh_controller.gd    (Quản lý đàn quái số lượng lớn bằng GPU VAT MultiMesh)
    │   │   └── loot_drop.gd                     (Vật phẩm rơi tự hút về phía người chơi)
    │   ├── progression/
    │   │   └── player_progression_model.gd      (Chỉ số nhân vật, 8 ô trang bị, túi đồ, nâng cấp kỹ năng)
    │   └── interface/
    │       ├── boot_screen.tscn/.gd             (Màn hình Loading 6 pha nạp RAM & biên dịch Shader)
    │       ├── shutdown_screen.tscn/.gd         (Lớp phủ khóa màn hình chờ lưu xong khi thoát game)
    │       ├── combat_hud.tscn/.gd              (HUD Mobile 2026-2027: Minimap, HP mảnh, Nút hình quạt)
    │       ├── touch_rig.gd                     (Joystick Floating/Fixed, Sprint Lock & Bàn rê Camera)
    │       ├── floating_ui_pool.gd              (Bể tái sử dụng nhãn số sát thương 2D)
    │       ├── character_inventory_overlay.tscn/.gd (Màn hình Nhân vật & Balo 3-Tab chuẩn PUBG Mobile)
    │       ├── lore_reader_modal.tscn/.gd       (Khung đọc truyền thuyết .bbcode tải theo yêu cầu)
    │       └── settings_panel.tscn/.gd          (Full Bộ Cài Đặt 4 Tab chuẩn Genshin Impact + PUBG Mobile)
    │
    └── main.tscn/.gd                            [ĐIỂM KHỞI CHẠY DUY NHẤT CỦA TRÒ CHƠI]
```

---

## 2. TỆP CẤU HÌNH `project.godot` CHUẨN STUDIO AAA

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameEngine="*res://source/engine/core/game_engine.gd"

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6

[input_devices]
pointing/emulate_touch_from_mouse=true

[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
common/physics_interpolation=true

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
occlusion_culling/use_occlusion_culling=true
shadows/directional_shadow/size=2048
environment/defaults/default_clear_color=Color(0.08, 0.1, 0.14, 1)
[shader_globals]
wind_strength={
"type": "float",
"value": 0.35
}
wind_direction={
"type": "vec2",
"value": Vector2(1, 0.4)
}
```

## 3. LỘ TRÌNH SINH CODE 7 MILESTONES (BOTTOM-UP BUILD ORDER)

AI phải triển khai mã nguồn theo đúng trình tự 7 giai đoạn từ tầng lõi dưới cùng lên tầng giao diện trên cùng:
1. Milestone 1 — Core Engine & Subsystems (source/engine/core/ & project.godot):
	• engine_subsystem.gd, game_engine.gd (Autoload duy nhất), signal_subsystem.gd, config_subsystem.gd, platform_subsystem.gd, audio_pool.gd, memory_subsystem.gd.
2. Milestone 2 — LevelDB Persistence & LiveOps CDN (source/engine/storage/ & live_ops/):
	• binary_wal_storage.gd, save_subsystem.gd, live_ops_subsystem.gd, portal_bridge.gd, cùng tệp mẫu live_ops_config.json.
3. Milestone 3 — 3-Tier Culling, MultiMesh & Mobile Shaders (source/engine/spatial/, rendering/ & content/shaders/):
	• toon_mobile.gdshader, vegetation_wind.gdshader, stylized_water.gdshader, pso_prewarmer.gd, vfx_pool.gd, environment_fx.gd, procedural_multimesh_scatter.gd, spatial_culling_subsystem.gd.
4. Milestone 4 — Data Catalog, 2-Tier Localization & World State (source/gameplay/data/ & world/):
	• catalog_subsystem.gd, locale_subsystem.gd, world_state.gd, cùng dữ liệu mẫu skills.json, items.json, actors.json, status_effects.json, ui_hud.po, sword_origin.bbcode.
5. Milestone 5 — Data-Driven Combat 60Hz & AI (source/gameplay/combat/ & actors/):
	• combat_formulas.gd, status_effect_instance.gd, master_game_loop.gd, actor_pool.gd, combat_actor.gd, enemy_brain.gd, swarm_multimesh_controller.gd, action_camera.gd, loot_drop.gd.
6. Milestone 6 — Character Progression & 3-Tab Inventory (source/gameplay/progression/ & interface/):
	• player_progression_model.gd, character_inventory_overlay.gd, lore_reader_modal.gd.
7. Milestone 7 — Combat HUD, Full Settings & Entry Point (source/gameplay/interface/ & main.gd):
	• boot_screen.gd, shutdown_screen.gd, floating_ui_pool.gd, touch_rig.gd, combat_hud.gd, settings_panel.gd, main.gd.

4. DANH SÁCH KIỂM THỬ NGHIỆM THU BẮT BUỘC (PRODUCTION QA CHECKLIST)

1. Kiểm tra 1 Autoload & Zero-Runtime-Allocation: Xác nhận trong project.godot chỉ có duy nhất GameEngine. Chạy Profiler trong lúc giao tranh 25 quái vật + 40 VFX; xác nhận Object Count không tăng sau màn hình BootScreen.
2. Kiểm tra RAM trên thiết bị 4GB & Chuyển Vùng: Xác nhận tổng RAM ổn định dưới 900MB, khi chuyển sang Vùng 2, bộ nhớ Vùng 1 được giải phóng sạch sẽ trước khi nạp Vùng 2.
3. Kiểm tra Culling 3 Tầng: Quay lưng Camera lại phía đàn quái và cảnh vật -> Xác nhận VisibleOnScreenNotifier3D hạ AI xuống 5Hz và tắt AnimationTree; đứng sau núi -> Xác nhận OccluderInstance3D cắt giảm Draw Calls.
4. Kiểm tra Vòng Đời Mobile: Nhấn nút Home -> Xác nhận game tạm dừng ngay, ghi Checkpoint Save xuống .sst, quay lại app tiếp tục ngay lập tức (0s loading). Nhấn Thoát Game -> Xác nhận ShutdownScreen khóa màn hình chạy đủ 4 bước rồi mới thoát ứng dụng.
5. Kiểm tra Chiến Đấu & Settings: Kiểm tra Combo Graph (thêm/bớt số hit chỉ bằng file JSON), Perfect Parry (0.15s), thanh trượt Auto Lock-on (0% -> 100%), thanh trượt Chunk Render Distance (1 -> Max World Chunks tối đa 16) và khử răng cưa (Off / FXAA / MSAA 2x / MSAA 4x).
