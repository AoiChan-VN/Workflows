# 07. PROJECT STRUCTURE, BUILD PIPELINE & AI EXECUTION WORKFLOW
**DOCUMENT ID:** `DOC-07` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **DEPENDENCIES:** `DOC-01` -> `DOC-06`

> **MỤC TIÊU KIẾN TRÚC:** Cung cấp bản đồ cây thư mục đầy đủ nhất của toàn bộ dự án (`res://`), tệp cấu hình `project.godot` chuẩn xác, lộ trình xây dựng từng bước từ lõi ra ngoài (Bottom-Up Build Order) để AI triển khai mã nguồn không bao giờ mắc lỗi phụ thuộc vòng, cùng quy trình kiểm thử và đóng gói xuất bản Android/iOS.

---

## 1. BẢN ĐỒ CÂY THƯ MỤC ĐẦY ĐỦ CỦA DỰ ÁN (`res://`)

```text
res://
├── llms.txt                                     [Bản đồ chỉ mục gốc để AI quét toàn bộ Repo]
├── project.godot                                [Cấu hình chuẩn Mobile: 60Hz, GLES3/Mobile, Landscape]
├── .github/
│   └── workflows/
│       └── build-ai-context.yml                 [GitHub Action tự động gộp docs/*.md -> AI_FULL_CONTEXT.md]
│
├── docs/                                        [BỘ TÀI LIỆU KIẾN TRÚC CHUẨN STUDIO AAA]
│   ├── AI_FULL_CONTEXT.md                       (Tệp gộp tự động toàn bộ 7 tài liệu cho AI đọc 1 lần)
│   ├── 01_SYSTEM_LAWS_AND_GUARDRAILS.md         (Luật thép kỹ thuật, lệnh cấm & chốt chặn Godot 4.7.2)
│   ├── 02_ENGINE_KERNEL_AND_LIFECYCLE.md        (GameInstance, Boot Pre-Allocation & PlatformLifecycle)
│   ├── 03_MEMORY_POOLS_AND_PERSISTENCE.md       (4 Bể đối tượng chuyên biệt, LevelDB WAL/ZSTD & user://)
│   ├── 04_LIVEOPS_CDN_AND_LOCALIZATION.md       (Hot-Update Fail-Safe Cloudflare/GitHub & Đa ngôn ngữ 2 tầng)
│   ├── 05_WORLD_CULLING_AND_60HZ_COMBAT.md      (WorldCullingGrid 32x32m, WorldState & Chiến đấu 60Hz)
│   ├── 06_SHADERS_VFX_AND_MOBILE_UI.md          (PSOPrewarmer, 3 Shaders Mobile & Giao diện 2026-2027)
│   └── 07_PROJECT_STRUCTURE_AND_BUILD_PIPELINE.md (Cấu trúc thư mục, project.godot & Quy trình Build)
│
├── content/                                     [TẦNG 3: TÀI NGUYÊN NGHỆ THUẬT & DỮ LIỆU TĨNH]
│   ├── art/
│   │   ├── characters/                          (Mesh, Skeleton, AnimationTree của Player & Mobs)
│   │   ├── environments/                        (Mesh địa hình liên tục, kiến trúc, đá, props)
│   │   ├── vegetation/                          (Mesh cây, cỏ tối ưu cho MultiMeshInstance3D)
│   │   ├── items/                               (Mesh vũ khí, vật phẩm rơi 3D, icon trang bị 2D)
│   │   └── liquids/                             (Normal map, texture mặt nước & dung nham)
│   ├── vfx/                                     (Particle textures, mesh trails, impact decals)
│   ├── shaders/
│   │   ├── toon_mobile.gdshader                 (Cel-shading 2 nấc + Rim Light + Hit Flash)
│   │   ├── vegetation_wind.gdshader             (Vertex displacement gió theo global parameter)
│   │   └── stylized_water.gdshader              (Dual-layer normal scroll + depth shore foam)
│   ├── audio/                                   (BGM nén OGG, SFX chiến đấu nén WAV/OGG)
│   ├── fonts/                                   (Font chữ hỗ trợ đầy đủ tiếng Việt & đa ngôn ngữ)
│   ├── schemas/
│   │   ├── live_ops_config.json                 (Công tắc Bật/Tắt Hot-Update & URL Web/CDN tách biệt)
│   │   ├── items.json                           (Thông số vũ khí, giáp, vật phẩm tiêu hao)
│   │   ├── skills.json                          (Frame data, sát thương, hồi chiêu, VFX ID)
│   │   ├── actors.json                          (Chỉ số HP, tốc độ, tầm nhìn AI của quái)
│   │   └── quality_tiers.json                   (Preset đồ họa: Tiết kiệm pin / Cân bằng / Mượt / Cực đại)
│   └── locales/
│       ├── vi/
│       │   ├── strings/
│       │   │   ├── ui_hud.po                    (Văn bản giao diện, nút bấm, thông báo - viết thuần text)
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
└── source/                                      [MÃ NGUỒN PHÂN TÁCH LÕI ENGINE VS LÕI GAMEPLAY]
    ├── engine/                                  [TẦNG 1: HẠ TẦNG ENGINE DÙNG CHUNG]
    │   ├── core/
    │   │   ├── game_instance.gd                 (Autoload: Thực thể trung tâm điều phối Boot & Subsystems)
    │   │   ├── platform_lifecycle.gd            (Autoload: Xử lý Suspend khi ẩn app vs Graceful Shutdown)
    │   │   ├── gameplay_events.gd               (Autoload: Kênh tín hiệu nội bộ 0 cấp phát rác)
    │   │   ├── user_settings.gd                 (Autoload: Lưu/Nạp cấu hình Graphics, Culling, Audio)
    │   │   └── audio_pool.gd                    (Bể tái sử dụng AudioStreamPlayer3D & SFX)
    │   ├── storage/
    │   │   ├── binary_wal_storage.gd            (Lõi lưu trữ MemTable + WAL CRC32 + ZSTD Atomic Write)
    │   │   └── save_repository.gd               (Quản lý đọc/ghi Slot Save, Backup & khôi phục lỗi)
    │   ├── live_ops/
    │   │   ├── patch_downloader.gd              (Fail-Safe Hot-Update: Tắt/bật được, không treo khi thiếu link)
    │   │   └── portal_bridge.gd                 (Mở trang Giới thiệu/Wiki/Hướng dẫn từ URL trong config)
    │   ├── rendering/
    │   │   ├── pso_prewarmer.gd                 (Biên dịch trước 100% Shaders lúc Boot chống giật khung hình)
    │   │   ├── vfx_pool.gd                      (Bể tái sử dụng Particles/Trails với cơ chế Ring-Buffer)
    │   │   └── environment_fx.gd                (Điều khiển tham số gió, sóng nước, sương mù tầm xa)
    │   └── spatial/
    │       └── world_culling_grid.gd            (Lưới tọa độ ảo 32x32m lọc Bật/Tắt hiển thị quanh Player)
    │
    ├── gameplay/                                [TẦNG 2: LÕI GAMEPLAY ACTION-RPG 60Hz]
    │   ├── data/
    │   │   ├── data_registry.gd                 (Autoload: Kho dữ liệu tĩnh O(1) đọc từ schemas/*.json)
    │   │   └── locale_service.gd                (Nạp .po vào TranslationServer & đọc .bbcode theo yêu cầu)
    │   ├── world/
    │   │   ├── world_state.gd                   (Nguồn chân lý duy nhất giữ toàn bộ trạng thái thế giới)
    │   │   └── world_scene.tscn                 (Bản đồ thế giới liên tục duy nhất chứa Mesh & MultiMesh)
    │   ├── combat/
    │   │   ├── combat_clock.gd                  (Vòng lặp 60Hz cố định, Hit-Stop, Input Buffer 150ms)
    │   │   ├── combat_formulas.gd               (Công thức sát thương, chí mạng, kháng cự - static func)
    │   │   └── actor_pool.gd                    (Bể đối tượng chuyên biệt cho Quái vật & Vật phẩm rơi)
    │   ├── actors/
    │   │   ├── action_camera.gd                 (Camera hành động góc nhìn thứ 3, Lock-on, chống xuyên tường)
    │   │   ├── combat_actor.gd                  (Lớp nền nhân vật/quái: Sockets vũ khí, Hit-flash, State)
    │   │   └── loot_drop.gd                     (Vật phẩm rơi tự hút về phía người chơi)
    │   └── interface/
    │       ├── boot_screen.tscn/.gd             (Màn hình Loading nạp toàn bộ RAM & biên dịch Shader)
    │       ├── shutdown_screen.tscn/.gd         (Lớp phủ khóa màn hình chờ lưu xong khi thoát game)
    │       ├── combat_hud.tscn/.gd              (HUD Mobile 2026-2027: Minimap, HP mảnh, Nút hình quạt)
    │       ├── touch_rig.gd                     (Dynamic Floating Joystick & Vuốt xoay Camera mượt)
    │       ├── floating_ui_pool.gd              (Bể tái sử dụng nhãn số sát thương 2D)
    │       └── settings_panel.tscn/.gd          (Cài đặt Đồ họa, Bán kính Culling 2-8, Âm thanh, Điều khiển)
    │
    └── main.tscn/.gd                            [ĐIỂM KHỞI CHẠY DUY NHẤT CỦA TRÒ CHƠI]
```

---

## 2. TỆP CẤU HÌNH `project.godot` CHUẨN XÁC

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameplayEvents="*res://source/engine/core/gameplay_events.gd"
UserSettings="*res://source/engine/core/user_settings.gd"
DataRegistry="*res://source/gameplay/data/data_registry.gd"
PlatformLifecycle="*res://source/engine/core/platform_lifecycle.gd"
GameInstance="*res://source/engine/core/game_instance.gd"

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

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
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

---

## 3. LỘ TRÌNH XÂY DỰNG DỰ ÁN THEO THỨ TỰ PHỤ THUỘC (AI BUILD ORDER)

Khi yêu cầu AI viết mã nguồn cho dự án, phải thực hiện lần lượt qua **6 Giai Đoạn (Milestones)** từ tầng dưới cùng lên tầng trên cùng để đảm bảo không bao giờ phát sinh lỗi tham chiếu chéo:

* **Milestone 1 — Hạ Tầng Lõi & Cấu Hình (`source/engine/core/` & `project.godot`):**
  * Sinh mã nguồn hoàn chỉnh cho `gameplay_events.gd`, `user_settings.gd`, `audio_pool.gd`, `platform_lifecycle.gd`, `game_instance.gd` và cấu hình `project.godot`.
* **Milestone 2 — Hệ Thống Lưu Trữ & Live-Ops (`source/engine/storage/` & `live_ops/`):**
  * Sinh mã nguồn cho `binary_wal_storage.gd`, `save_repository.gd`, `patch_downloader.gd`, `portal_bridge.gd` và tệp mẫu `live_ops_config.json`.
• Milestone 3 — Đồ Họa Mobile, Shaders & Lưới Culling (source/engine/rendering/, spatial/ & content/shaders/):
	• Viết 3 tệp .gdshader (toon_mobile, vegetation_wind, stylized_water), pso_prewarmer.gd, vfx_pool.gd, environment_fx.gd và world_culling_grid.gd.
• Milestone 4 — Dữ Liệu Tĩnh, Đa Ngôn Ngữ & Thế Giới (source/gameplay/data/ & world/):
	• Sinh mã nguồn cho data_registry.gd, locale_service.gd, world_state.gd cùng các tệp mẫu .json, .po và .bbcode.
• Milestone 5 — Chiến Đấu 60Hz & Thực Thể 3D (source/gameplay/combat/ & actors/):
	• Sinh mã nguồn cho combat_formulas.gd, combat_clock.gd, actor_pool.gd, combat_actor.gd, action_camera.gd và loot_drop.gd.
• Milestone 6 — Giao Diện Mobile 2026–2027 & Điểm Khởi Chạy (source/gameplay/interface/ & main.gd):
	• Sinh mã nguồn cho boot_screen.gd, shutdown_screen.gd, floating_ui_pool.gd, touch_rig.gd, combat_hud.gd, settings_panel.gd và main.gd.

## 4. DANH SÁCH KIỂM THỬ BẮT BUỘC TRƯỚC KHI XUẤT BẢN (QA CHECKLIST)

1. Kiểm tra Bộ nhớ (Zero-Runtime-Allocation Test): Mở Profiler của Godot, cho nhân vật chạy xuyên qua 10 ô lưới WorldCullingGrid và tung liên tục 50 đòn đánh kỹ năng; xác nhận số lượng Object Count và dung lượng Static Memory không tăng thêm sau khi kết thúc màn hình BootScreen.
2. Kiểm tra Vòng đời Mobile (Suspend vs Exit Test):
	• Nhấn nút Home khi đang giữa trận đánh -> Xác nhận game tạm dừng ngay, âm thanh tắt, tệp .sst được cập nhật trên đĩa, và khi mở lại game từ đa nhiệm thì tiếp tục chơi ngay lập tức với 0s loading.
	• Nhấn nút Thoát Game -> Xác nhận ShutdownScreen hiện thông báo khóa màn hình, thanh tiến trình chạy đủ 4 bước rồi mới đóng ứng dụng; mở lại game xác nhận dữ liệu nguyên vẹn 100%.
3. Kiểm tra Hot-Update Fail-Safe: Bật chế độ máy bay (tắt Wi-Fi/4G) rồi mở game -> Xác nhận game bỏ qua bước kiểm tra cập nhật trong dưới 0.1s và vào thẳng màn hình chính không báo lỗi.
4. Kiểm tra Thanh Trượt Render Distance (2 -> 8 Chunks): Kéo thanh trượt trong SettingsPanel -> Xác nhận tầm nhìn các cụm cây/đá/quái vật và sương mù thay đổi tức thì theo thời gian thực.
