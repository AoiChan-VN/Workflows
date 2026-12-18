# AOIVERSE — MASTER ARCHITECTURE & AI PRODUCTION SPECIFICATION (v3.0)

> **Trạng thái:** Production-Ready 100% (Mobile AAA Standard & Cross-Platform)  
> **Engine:** Godot Engine `4.8-stable` | **Physics:** `Jolt Physics` | **Renderers:** `Forward+` / `Mobile` / `GL Compatibility`  
> **Mục tiêu Nền tảng:** Android (API 36, 16 KB Page Size Aligned), iOS, PC (Windows / Linux / macOS)  
> **Ngôn ngữ Lập trình:** GDScript (Strict Static Typing) + Godot Shading Language (`#include` Unified Suite)  

Tài liệu này là **Hiến pháp Kỹ thuật Duy nhất (Single Source of Truth)**. Mọi AI Coding Agent và lập trình viên **BẮT BUỘC** tuân thủ tuyệt đối các quy tắc, cây thư mục, ma trận phụ thuộc và ngưỡng hiệu năng dưới đây trước khi sinh bất kỳ dòng code hay file `.tscn`/`.json` nào.

---

## 1. HIẾN PHÁP KỸ THUẬT (12 ĐIỀU RĂN BẤT DI BẤT DỊCH)

1. **Đồ thị Phụ thuộc 1 Chiều (Strict DAG):** Mọi lời gọi/import chỉ được phép đi **từ tầng trên xuống tầng dưới**. Cấm tuyệt đối import ngược lên tầng cao hơn hoặc tạo vòng lặp phụ thuộc (`Cyclic Dependency`).
2. **Cách ly Tuyệt đối Module Bậc B:** Các hệ thống gameplay ngang hàng trong `domain/systems/` (Bậc 2B: `player`, `camera`, `artificial_intelligence`, `cultivation`, `inventory`, `quest`, `audio`, `visual_effects`, `dialogue`, `cinematics`) **CẤM TUYỆT ĐỐI** import/preload trực tiếp lẫn nhau. Giao tiếp giữa chúng chỉ đi qua `EventBus` (`domain/kernel/events/`), `@abstract` `interfaces/`, hoặc được lắp ghép tại `application/` (Tầng 3).
3. **1 Autoload Duy Nhất:** Chỉ tồn tại đúng **1 Autoload** trong `project.godot` là `App` (`res://foundation/app.gd`) đóng vai trò Composition Container. Cấm tạo Autoload riêng lẻ cho Player, Audio, EventBus, Save hay UI.
4. **Quy tắc Đặt tên "Thư mục Đầy đủ — File Chuẩn Viết tắt — Zero Lặp Cha–Con":**
   - **Thư mục (Folders):** **100% viết từ tiếng Anh đầy đủ, KHÔNG VIẾT TẮT** (`user_interface`, `visual_effects`, `artificial_intelligence`, `heads_up_display`, `utilities`, `definitions`, `configuration`, `documentation`, `bootstrap`, `localization`, `attributes`, `live_operations`, `background_music`, `sound_effects`, `source_artwork`, `data_validator`, `developer_overlay`).
   - **File (Files):** Dùng viết tắt theo **Bảng Chuẩn Mục 2**, ngắn gọn, rõ nghĩa.
   - **Zero Parent-Child Repetition:** **CẤM TUYỆT ĐỐI** tên thư mục con hoặc tên file lặp lại bất kỳ từ/gốc từ nào của thư mục cha hoặc thư mục tổ tiên (ví dụ: cấm `screens/loading_screen/`, cấm `definitions/skill_def.gd`, cấm `tests/foundation/pool_test.gd`, cấm `assets/visual_effects/vfx_slash.tscn`).
5. **Quản trị Interfaces Tập trung:**
   - Toàn bộ interfaces **CHỈ ĐƯỢC PHÉP** đặt tại `foundation/interfaces/` (thuần kỹ thuật) và `domain/kernel/interfaces/` (thuần nghiệp vụ).
   - **CẤM** tạo interface rải rác trong feature modules; **CẤM** tiền tố `i_` / `I_` (`i_damageable.gd`) và cấm hậu tố `_interface`.
   - Mọi interface dùng từ khóa `@abstract` (Godot 4.5+).
6. **Model 3D Tự trị Một Tầng (Portable Prefab Rule):**
   - Toàn bộ `.tscn` của Nhân vật chính, NPC, Quái thường, Boss nằm cùng **1 tầng duy nhất: `assets/actors/<tên_thực_thể>/prefab.tscn`** (đạo cụ môi trường tại `assets/environment/<tên>/prefab.tscn`).
   - Mỗi thư mục là 1 gói tự trị (`.tscn`, `.glb`, textures, `mat.tres`) **không gắn bất kỳ `.gd` script nào của dự án**, để copy nguyên 1 thư mục sang dự án khác chạy được ngay không cần ghép lại. Logic được bơm động tại `application/session/assembly.gd`.
7. **1 Tổ hợp Shader Duy nhất & Dual-Mode Graphics:**
   - **CẤM** tạo nhiều gói shader riêng cho từng renderer. Chỉ dùng **1 bộ shader thống nhất tại `assets/shaders/`** dùng `#include "*.gdshaderinc"` và macro `CURRENT_RENDERER`.
   - **Mô phỏng Siêu thực cho Mọi máy — Mở khóa Thật cho Máy Đạt chuẩn:** Mọi máy (kể cả Mobile 3–4 GB RAM) luôn có đầy đủ 100% hiệu ứng thị giác đẹp và chân thực bằng mô phỏng toán học nhẹ (`SIMULATED`). Chế độ nặng thật (`HARDWARE_REAL`: SSR, Volumetric Fog, SDFGI, Real SSS, Real Screen Refraction) mặc định **Khóa**, chỉ **Mở khóa** khi phần cứng & renderer đạt chuẩn (`capabilities.gd`).
8. **100% Quyền Kiểm soát Thuộc về Người Chơi (Zero Auto-Downgrade):**
   - **TUYỆT ĐỐI KHÔNG tự ý giảm chất lượng Shader hay tự tắt VFX** của người chơi trong lúc chơi. Mọi cấu hình thuộc quyền bật/tắt/chỉnh của người chơi qua Bảng Cài đặt (`user_interface/screens/settings/`). Khi máy nóng chỉ được phép hiển thị gợi ý nhẹ cho người chơi tự quyết định.
9. **Data-Driven + Typed Catalog + Deep Freeze:**
   - 100% chỉ số cân bằng, kỹ năng, quái, vật phẩm, cảnh giới, nhiệm vụ nằm ở `data/` (`.json`/`.po`).
   - Nạp 1 lần qua `DataStore` → kiểm định qua `Validation` → đóng băng đệ quy bằng `deep_freeze()` (vá lỗi `make_read_only()` nông của Godot) → chuyển thành đối tượng Typed DTO bất biến trong `domain/kernel/definitions/catalog.gd`. Gameplay **cấm** tra chuỗi raw `Dictionary`.
10. **Strict GDScript Typing (Chuẩn Godot 4.8):**
    - Trong `project.godot`, bật mức **`Error`** cho: `UNTYPED_DECLARATION`, `INFERENCE_ON_VARIANT`, `UNSAFE_CAST`, `UNSAFE_METHOD_ACCESS`, `UNSAFE_PROPERTY_ACCESS`, `UNSAFE_CALL_ARGUMENT`.
    - Đặt `INFERRED_DECLARATION = Disabled` (cho phép `var x := 10` và `const MAX_CAP := 3` hợp lệ theo chuẩn tĩnh kiểu GDScript).
    - Cấm `NodePath` chuỗi cứng trong code gameplay; dùng `@export` hoặc unique node `%NodeName` với hợp đồng rõ ràng.
11. **Zero-Allocation Combat & Industrial Object Pool:**
    - Tách Weather GPU (`GPUParticles3D` bám Camera) khỏi Node Pool.
    - Không gọi `instantiate()`/`queue_free()`/`add_child()`/`remove_child()` trong combat. Dùng `ObjectPool` với O(1) Ring-Buffer, `hard_cap`, chính sách `STEAL_OLDEST` / Priority, Spatial Coalescing và Time-sliced Prewarm (`<= 2ms/frame`).
12. **Bảo vệ Dữ liệu & Release Security:**
    - Save dùng **Single-file Envelope + SHA-256 + `WorkerThreadPool` + Atomic Rename + 3 Backup Rotation + Quarantine + Bounds Sanitizer**.
    - Cấm mọi công cụ dev (`tools/*`) và test (`tests/*`) lọt vào bản Release: bắt buộc cấu hình `exclude_filter = "tools/*, tests/*"` trong `export_presets.cfg`.

---

## 2. QUY CHUẨN ĐẶT TÊN & BẢNG VIẾT TẮT CHUẨN HÓA

### Bảng Viết tắt Chỉ Dùng Cho Tên File (Không dùng cho tên Thư mục)

| Viết tắt | Nghĩa đầy đủ | Ví dụ Hợp lệ | Vi phạm (CẤM) |
|---|---|---|---|
| `ctrl` | Controller | `player/ctrl.gd`, `widgets/touch_ctrl.tscn` | `player/player_ctrl.gd`, `ctrl/` |
| `cfg` | Configuration | `combat_cfg.gd` | `cfg/` |
| `mgr` | Manager | `pool_mgr.gd` | `mgr/` |
| `svc` | Service | `asset_svc.gd` | `services/asset_svc.gd` (lặp `services`) |
| `dmg` | Damage | `value_objects/dmg_payload.gd`, `combat/dmg_math.gd` | `damage_value_object.gd` |
| `mod` | Modifier | `value_objects/stat_mod.gd` | `modifier_value.gd` |
| `prog` | Progression | `cultivation/prog.gd` | `cultivation_prog.gd` |
| `brkthr` | Breakthrough | `cultivation/brkthr.gd` | `cultivation_brkthr.gd` |
| `buf` | Buffer | `player/input_buf.gd` | `buf/` |
| `occl` | Occlusion | `camera/occl.gd` | `camera_occl.gd` |
| `percept` | Perception | `artificial_intelligence/percept.gd` | `ai_percept.gd` |
| `coord` | Coordinator / Coordinate | `persistence/coord.gd`, `cell_coord.gd` | `persistence_coord.gd` |
| `rng` | Random Number Generator | `utilities/rng.gd` | `util_rng.gd` |
| `io` | Input / Output | `services/storage_io.gd` | `io/` |
| `cli` | Command Line Interface | `data_validator/cli.gd` | `validator_cli/` |
| `orm` | Occlusion-Roughness-Metallic | `hero/orm.png` | `hero/tex_orm.png` |
| `mat` | Material | `hero/mat.tres` | `hero/mat_hero.tres` |
| `fx` | Effect | `definitions/status_fx.gd`, `shaders/screen_fx.gdshader` | `visual_effects/vfx_slash.tscn` |
| `ns` | Namespace | `events/ns.gd` | `events/event_ns.gd` |
| `lod` | Level of Detail | `world/lod_proxy.gd` | `lod/` |
| `src` | Source | `interfaces/stat_src.gd` | `interfaces/i_stat_src.gd` |

---

## 3. KIẾN TRÚC PHÂN TẦNG & MA TRẬN PHỤ THUỘC (STRICT DAG)

```text
+-----------------------------------------------------------------------------+
| [LAYER 4] PRESENTATION & ENTRY                                              |
|   bootstrap/ (Khởi động tối giản)  |  user_interface/ (Screens, HUD, Panels)|
|   Chỉ nhận Read-only ViewModels & gửi Command tới Application.              |
+--------------------------------------+--------------------------------------+
                                       |
                                       v
+-----------------------------------------------------------------------------+
| [LAYER 3] APPLICATION ORCHESTRATION                                         |
|   application/ (Flow, InputRouter, Session, Assembly, Persistence,          |
|                 Coordinators, Live Operations, View Models)                 |
|   Composition Root: lắp ghép Actor, bơm phụ thuộc, điều phối đa hệ thống.   |
+--------------------------------------+--------------------------------------+
                                       |
                                       v
+-----------------------------------------------------------------------------+
| [LAYER 2] DOMAIN                                                            |
|  [2B] domain/systems/ (Feature Systems — CẤM import ngang hàng nhau!)       |
|       player | camera | artificial_intelligence | cultivation | inventory | |
|       quest  | audio  | visual_effects          | dialogue    | cinematics  |
|          \       |                 |                 |               /      |
|           v      v                 v                 v              v       |
|  [2A] domain/systems/ (Shared Simulation Primitives)                        |
|       attributes | locomotion | combat | world | navigation                 |
|          \            |           |        |        /                       |
|           v           v           v        v       v                        |
|  [2K] domain/kernel/ (Ngôn ngữ chung: Interfaces, Definitions, Events, VOs) |
+--------------------------------------+--------------------------------------+
                                       |
                                       v
+-----------------------------------------------------------------------------+
| [LAYER 1] FOUNDATION (Engine Foundation — 0% Khái niệm Gameplay/RPG)        |
|   foundation/ (app.gd, interfaces, patterns, services, integrations, utils) |
+--------------------------------------+--------------------------------------+
                                       |
                                       v
+-----------------------------------------------------------------------------+
| [LAYER 0] PURE DATA & ASSETS (Zero Gameplay Code)                           |
|   configuration/ | data/ | assets/                                          |
+-----------------------------------------------------------------------------+
```

### Ma trận Quyền Import (Dependency Matrix)

| Tầng Nguồn | Được phép Import / Tham chiếu | Bị CẤM Tuyệt đối |
|---|---|---|
| **Layer 0** (`data/`, `configuration/`, `assets/`) | Chỉ tham chiếu nội bộ cùng tầng Layer 0 | Mọi `.gd` script của Layer 1–4 |
| **Layer 1** (`foundation/`) | Layer 0 (`configuration/`, `data/`), nội bộ Layer 1 (theo hướng: `interfaces` ← `utilities` ← `patterns` ← `services` ← `integrations` ← `app.gd`) | Layer 2, Layer 3, Layer 4 |
| **Layer 2K** (`domain/kernel/`) | Layer 1 (`foundation/`) | Layer 2A, 2B, 3, 4 |
| **Layer 2A** (`attributes`, `locomotion`, `combat`, `world`, `navigation`) | Layer 1, Layer 2K, và các primitive thấp hơn theo thứ tự: `attributes` / `locomotion` ← `combat` / `navigation` ← `world` | Layer 2B, Layer 3, Layer 4 |
| **Layer 2B** (`player`, `camera`, `artificial_intelligence`, `cultivation`, `inventory`, `quest`, `audio`, `visual_effects`, `dialogue`, `cinematics`) | Layer 0 (`assets/visual_effects`, `assets/audio`, `assets/shaders`), Layer 1, Layer 2K, Layer 2A | **Mọi hệ thống 2B khác**, Layer 3, Layer 4 |
| **Layer 3** (`application/`) | Layer 1, Layer 2 (2K, 2A, 2B) | Layer 4 (`user_interface/`, `bootstrap/`) |
| **Layer 4** (`bootstrap/`, `user_interface/`) | Layer 0 (`assets/user_interface/`), Layer 1 (`Result`, `SafeArea`), Layer 3 (`flow`, `input_router`, `view_models`) | Truy cập trực tiếp Layer 2 (`domain/`) hay sửa đổi State game |

---

## 4. CÂY THƯ MỤC DỰ ÁN HOÀN CHỈNH (PRODUCTION TREE)

```text
aoiverse/
├── .gitattributes                         # Git LFS: *.glb, *.png, *.ogg, *.wav, *.ttf
├── .gitignore                             # .godot/, builds/, *.tmp, *.log
├── AGENTS.md                              # File Hiến pháp này
├── project.godot                          # 1 Autoload: App; Main: res://bootstrap/entry.tscn
├── export_presets.cfg                     # Android API 36 (16KB aligned), iOS, PC; exclude tools/*, tests/*
│
├── source_artwork/                        # [NON-RUNTIME] .gdignore (.blend, .psd, .kra)
├── documentation/                         # [NON-RUNTIME] .gdignore (GDD, Balance sheets)
├── builds/                                # [NON-RUNTIME] .gdignore (.aab, .ipa, .exe)
│
├── configuration/                         # [LAYER 0] Cấu hình kỹ thuật & nền tảng
│   ├── rendering/
│   │   ├── capabilities.json              # Ngưỡng phần cứng mở khóa hiệu ứng "Thật"
│   │   ├── presets.json                   # Preset khởi tạo (Low/Medium/High/Ultra)
│   │   └── tiers.json                     # Định mức Pool Budget & Texture Streaming theo cấp VFX
│   ├── physics/
│   │   └── layers.json                    # Quy định cứng 32 Physics Collision Layers & Masks
│   ├── input/
│   │   └── bindings.json                  # Ánh xạ Touch / Gamepad / Keyboard & Mouse
│   └── telemetry/
│       └── flags.json                     # Cờ Crash reporting, Analytics, Thermal warning
│
├── data/                                  # [LAYER 0] 100% Dữ liệu cân bằng & Nội dung
│   ├── manifest.json                      # Mục lục nạp dữ liệu & thứ tự kiểm định
│   ├── schemas/
│   │   ├── combat.json
│   │   ├── skills.json
│   │   ├── enemies.json
│   │   └── items.json
│   ├── registries/
│   │   ├── actors.json                    # ID -> assets/actors/<name>/prefab.tscn + bone limits
│   │   ├── visual_effects.json            # ID -> scene path + soft_cap + hard_cap + overflow_policy
│   │   ├── sound_effects.json             # ID -> audio stream + polyphony cap + priority
│   │   └── icons.json
│   ├── balance/
│   │   ├── combat.json
│   │   ├── cultivation.json
│   │   ├── economy.json
│   │   └── artificial_intelligence.json
│   ├── catalog/
│   │   ├── archetypes.json
│   │   ├── realms.json
│   │   ├── skills.json
│   │   ├── status_effects.json
│   │   ├── enemies.json
│   │   ├── items.json
│   │   ├── loot_tables.json
│   │   ├── quests.json
│   │   └── dialogues/
│   ├── world/
│   │   ├── manifest.json
│   │   ├── regions.json
│   │   └── points_of_interest.json
│   └── localization/
│       ├── vi.po
│       └── en.po
│
├── assets/                                # [LAYER 0] Tài nguyên đã tối ưu
│   ├── shaders/                           # 1 TỔ HỢP SHADER THỐNG NHẤT CHO MỌI RENDERER
│   │   ├── includes/
│   │   │   ├── common.gdshaderinc         # CURRENT_RENDERER macros, ORM unpack, Global Uniforms
│   │   │   └── illusions.gdshaderinc      # Fake SSS, Fake Silk/Rim, Fake Depth/Fog, Wind Sway
│   │   ├── surface.gdshader               # Nhân vật, Quái, Kiến trúc, Đạo cụ (+ u_dither_fade, g_world_wetness)
│   │   ├── foliage.gdshader               # Cây cỏ, Hoa lá (MultiMesh + Wind + Backlit + Dither)
│   │   ├── terrain.gdshader               # Địa hình 4 lớp Height-Blend + Anti-tiling
│   │   ├── water.gdshader                 # Sông/Hồ (Dual-normal + Fake Fresnel / Real SSR nếu Forward+)
│   │   ├── particle_fx.gdshader           # Mưa/Bão/Lửa/Khói/Kiếm khí (Tối ưu Fill-rate TBDR)
│   │   ├── sky_atmosphere.gdshader        # Bầu trời, Mây tầng, Mặt trời/Trăng siêu nhẹ
│   │   └── screen_fx.gdshader             # 1 Shader Toàn Màn Hình (Mưa ướt mặt, Bơi/Lặn, Sốc, Tốc độ)
│   │
│   ├── actors/                            # MỘT TẦNG DUY NHẤT: Nhân vật, Quái, Boss, NPC (Tự trị 0% code)
│   │   ├── humanoid_animations/           # SkeletonProfileHumanoid + AnimLibrary dùng chung
│   │   ├── hero/                          # Copy 1 thư mục -> chạy mọi dự án!
│   │   │   ├── prefab.tscn                # Rig + Mesh + AnimTree + Sockets + Hit/Hurt Volumes
│   │   │   ├── mesh.glb
│   │   │   ├── albedo.png
│   │   │   ├── normal.png
│   │   │   ├── orm.png
│   │   │   └── mat.tres
│   │   ├── wolf/
│   │   │   ├── prefab.tscn
│   │   │   └── ...
│   │   └── elder_npc/
│   │       └── ...
│   │
│   ├── environment/                       # Đạo cụ môi trường tự trị theo cùng chuẩn gói
│   │   ├── pine_tree/
│   │   └── rock_cliff/
│   │
│   ├── visual_effects/                    # Pure visual scenes (triển khai Poolable + Trail3D)
│   │   ├── combat/
│   │   │   └── wind_slash_01.tscn
│   │   └── weather/
│   │       └── rain_storm_rig.tscn        # GPUParticles3D bám Camera (0% CPU allocation)
│   │
│   ├── audio/
│   │   ├── background_music/              # Bắt buộc Ogg Vorbis streaming
│   │   └── sound_effects/                 # SFX ngắn WAV / IMA-ADPCM
│   │
│   └── user_interface/
│       ├── icons/
│       └── fonts/
│
├── foundation/                            # [LAYER 1] Engine Foundation (Tái sử dụng đa dự án)
│   ├── app.gd                             # [DUY NHẤT AUTOLOAD] Container & Service Locator
│   ├── interfaces/                        # Interface kỹ thuật tập trung (KHÔNG i_)
│   │   ├── poolable.gd                    # @abstract Poolable
│   │   ├── resettable.gd                  # @abstract Resettable
│   │   ├── crash_reporter.gd              # @abstract CrashReporter
│   │   ├── cloud_storage.gd               # @abstract CloudStorage
│   │   ├── store_billing.gd               # @abstract StoreBilling
│   │   └── analytics.gd                   # @abstract Analytics
│   ├── patterns/
│   │   ├── result.gd                      # Error handling không throw exception thô
│   │   ├── state_machine.gd
│   │   ├── object_pool.gd                 # O(1) Ring-Buffer + HardCap + StealOldest + Zero Churn
│   │   └── event_bus.gd                   # Pub/Sub tĩnh kiểu theo Type
│   ├── services/
│   │   ├── logger.gd
│   │   ├── data_store.gd                  # Nạp, validate và lưu bản đọc bất biến
│   │   ├── asset_loader.gd                # Threaded load + Scoped cache (Permanent / Region)
│   │   ├── capabilities.gd                # Probe phần cứng Godot 4.8 (Read-only HardwareReport)
│   │   ├── settings.gd                    # Cài đặt người chơi + Capability Gate + Global Uniforms
│   │   ├── storage_io.gd                  # Single-file Atomic + WorkerThreadPool
│   │   ├── lifecycle.gd                   # Focus, Pause Auto-Save, Swappy Resume Fix, Thermal Alert
│   │   └── permissions.gd
│   ├── integrations/                      # Cô lập mọi SDK bên thứ 3
│   │   ├── sentry.gd                      # NDK Tombstones + GDScript (16 KB aligned)
│   │   ├── google_play.gd                 # PAD + Play Billing + Play Games
│   │   ├── apple_store.gd                 # ODR + StoreKit + Game Center
│   │   └── null_adapter.gd                # Offline / Desktop test adapter
│   └── utilities/
│       ├── validation.gd
│       ├── freeze.gd                      # deep_freeze() đệ quy chống lọt Nested Dict/Array
│       ├── safe_area.gd
│       ├── rng.gd
│       └── clock.gd                       # TimeScale / Pause / Hitstop đồng bộ
│
├── domain/                                # [LAYER 2] Nghiệp vụ Gameplay
│   ├── kernel/                            # [2K] Hạt nhân dùng chung
│   │   ├── interfaces/                    # Interface nghiệp vụ tập trung (KHÔNG i_)
│   │   │   ├── persistent.gd
│   │   │   ├── damageable.gd
│   │   │   ├── stat_src.gd
│   │   │   └── interactable.gd
│   │   ├── definitions/                   # Typed DTO bất biến (Parse 1 lần từ JSON -> DRY!)
│   │   │   ├── catalog.gd
│   │   │   ├── combat.gd
│   │   │   ├── skill.gd
│   │   │   ├── enemy.gd
│   │   │   ├── item.gd
│   │   │   ├── realm.gd
│   │   │   ├── quest.gd
│   │   │   └── status_fx.gd
│   │   ├── events/                        # Namespace Events (Events.HitLanded, ...)
│   │   │   ├── base.gd
│   │   │   ├── ns.gd
│   │   │   ├── hit_landed.gd
│   │   │   ├── entity_defeated.gd
│   │   │   ├── item_granted.gd
│   │   │   ├── realm_brkthr.gd
│   │   │   ├── quest_prog.gd
│   │   │   ├── region_chg.gd
│   │   │   ├── camera_impulse.gd
│   │   │   ├── camera_mode.gd
│   │   │   └── env_exposure.gd
│   │   └── value_objects/
│   │       ├── dmg_payload.gd
│   │       ├── stat_mod.gd
│   │       └── cell_coord.gd
│   │
│   └── systems/
│       ├── attributes/                    # [2A] Shared Primitives
│       │   ├── block.gd                   # StatBlock (Base -> Flat -> PctAdd -> Mult)
│       │   └── stack.gd
│       ├── locomotion/                    # [2A] Dùng chung Player & AI (DRY 100%)
│       │   ├── motor.gd
│       │   └── knockback.gd
│       ├── combat/                        # [2A]
│       │   ├── pipeline.gd
│       │   ├── health.gd
│       │   ├── hitbox.gd
│       │   ├── hurtbox.gd
│       │   ├── skill_runner.gd            # Đồng bộ Timeline với Clock & Hitstop
│       │   └── status_runner.gd
│       ├── navigation/                    # [2A] Tìm đường theo Cell streaming
│       │   ├── baker.gd                   # Quản lý NavigationRegion3D theo Cell
│       │   ├── agent.gd
│       │   └── avoidance.gd
│       ├── world/                         # [2A]
│       │   ├── grid.gd                    # Phân vùng Cell 100m x 100m
│       │   ├── streamer.gd                # Async load + Scoped Asset Eviction + LightmapGI
│       │   ├── cell_state.gd              # Delta persistence (Chest, Boss, Herb)
│       │   ├── lod_proxy.gd               # HLOD & Impostor tầm xa
│       │   └── origin_shift.gd            # Floating Origin Shifting chống lỗi float32
│       │
│       ├── player/                        # [2B] Feature Controllers
│       │   ├── ctrl.gd
│       │   ├── input_buf.gd               # Input Buffering + Coyote Time
│       │   └── states/                    # idle.gd, move.gd, dodge.gd, attack.gd, hurt.gd, dead.gd
│       ├── camera/                        # [2B]
│       │   ├── rig.tscn
│       │   ├── rig.gd
│       │   ├── anti_clip.gd               # SphereCast + 4 Corner Whiskers
│       │   ├── occl.gd                    # Opaque Dither + Behind-camera throttling
│       │   ├── shake.gd                   # Trauma + Directional Shockwave + Fall + FOV
│       │   └── modes/                     # first.gd, second.gd, third.gd
│       ├── artificial_intelligence/       # [2B]
│       │   ├── director.gd                # Token budget giới hạn quái đánh cùng lúc
│       │   ├── percept.gd
│       │   ├── ctrl.gd
│       │   └── states/                    # patrol.gd, chase.gd, attack.gd, stagger.gd, dead.gd
│       ├── cultivation/                   # [2B]
│       │   ├── prog.gd
│       │   └── brkthr.gd
│       ├── inventory/                     # [2B]
│       │   ├── bag.gd
│       │   ├── equip.gd
│       │   └── slot.gd
│       ├── quest/                         # [2B]
│       │   ├── tracker.gd
│       │   └── journal.gd
│       ├── dialogue/                      # [2B]
│       │   ├── runner.gd
│       │   ├── choice.gd
│       │   └── history.gd
│       ├── cinematics/                    # [2B]
│       │   ├── director.gd
│       │   └── track.gd
│       ├── audio/                         # [2B]
│       │   ├── mixer.gd                   # Low-pass underwater + Focus ducking
│       │   ├── sfx_ctrl.gd                # Hard polyphony cap (12-16) + Distance culling
│       │   └── bgm_ctrl.gd
│       └── visual_effects/                # [2B]
│           ├── spawner.gd                 # Pool Mgr + Spatial Coalescing + Overdraw cap
│           ├── warmup.gd                  # Time-sliced prewarm + Compatibility warmup
│           ├── weather.gd                 # Camera-bound GPUParticles3D + g_world_wetness
│           ├── screen_fx.tscn             # 1 ColorRect duy nhất dưới UI
│           └── screen_fx.gd               # Auto visible=false khi rảnh
│
├── application/                           # [LAYER 3] Orchestration & Persistence
│   ├── flow.gd                            # BOOT -> MENU -> LOADING -> GAMEPLAY
│   ├── input_router.gd                    # Auto-switch Touch / Gamepad / KBM
│   ├── session/
│   │   ├── runner.gd                      # Quản lý vòng đời session & Persistent registry
│   │   └── assembly.gd                    # Lắp ghép actors/<id>/prefab.tscn + Components
│   ├── persistence/
│   │   ├── coord.gd                       # Single-writer lock + Coalescing + Pause Auto-save
│   │   ├── bundle.gd                      # 1-File Envelope + SHA-256 + Bounds Sanitizer
│   │   ├── migrator.gd                    # v1 -> v2 -> ...
│   │   └── recovery.gd                    # Quarantine + Backup fallback (.bak1..bak3)
│   ├── live_operations/
│   │   ├── asset_packs.gd                 # Base <= 150MB + Modular .pck (PAD/ODR)
│   │   ├── patcher.gd                     # Data/Asset pack updater (SHA-256 verified)
│   │   └── cloud_sync.gd                  # Giải quyết xung đột Save Local vs Cloud
│   ├── coordinators/
│   │   ├── loot.gd
│   │   ├── rewards.gd
│   │   └── interact.gd
│   └── view_models/
│       ├── hud.gd
│       ├── inventory.gd
│       ├── cultivation.gd
│       ├── quest.gd
│       └── settings.gd                    # Kết nối HardwareReport (Lock/Unlock) + Settings UI
│
├── bootstrap/                             # [LAYER 4]
│   ├── entry.tscn
│   └── entry.gd
│
├── user_interface/                        # [LAYER 4]
│   ├── theme/
│   │   ├── default.tres
│   │   └── styles/
│   ├── widgets/
│   │   ├── dialog.tscn
│   │   ├── stat_bar.tscn
│   │   ├── item_slot.tscn
│   │   └── touch_ctrl.tscn                # Native VirtualJoystick (Godot 4.7+) + Custom layout
│   ├── screens/
│   │   ├── main_menu/                     # view.tscn, view.gd
│   │   ├── settings/                      # Bảng Cài đặt ĐẦY ĐỦ + Trạng thái Khóa Phần cứng
│   │   ├── loading/
│   │   └── pause/
│   ├── heads_up_display/
│   │   ├── layout.tscn
│   │   ├── layout.gd
│   │   ├── minimap.tscn
│   │   └── boss_bar.tscn
│   └── panels/
│       ├── inventory/                     # view.tscn, view.gd
│       ├── cultivation/
│       ├── quest/
│       └── dialogue/
│
├── tools/                                 # [EXCLUDE TRONG EXPORT RELEASE]
│   ├── developer_overlay/
│   └── data_validator/
│       └── cli.gd                         # Kiểm tra JSON, Cross-ref, UID, Locale keys, Overflow
│
└── tests/                                 # [EXCLUDE TRONG EXPORT RELEASE]
    ├── run.gd
    ├── foundation/                        # result.gd, pool_stress.gd, freeze.gd, storage.gd
    ├── data/                              # manifest.gd, xref.gd, locale.gd
    ├── persistence/                       # atomic.gd, migrator.gd, recovery.gd
    ├── combat/                            # dmg_math.gd, timeline.gd, hitstop.gd
    ├── integration/                       # rpg_loop.gd, streaming.gd
    └── benchmarks/                        # combat_stress.gd, memory_soak.gd, frame_pacing.gd
```

---

## 5. ĐẶC TẢ KỸ THUẬT CÁC HỆ THỐNG CỐT LÕI

### 5.1. Quy hoạch 32 Lớp Va chạm Vật lý (`configuration/physics/layers.json`)
Cấm tuyệt đối hardcode số bit va chạm trong code hay Scene. Toàn bộ hệ thống dùng chung bảng quy hoạch:

| Bit | Tên Lớp (`Layer Name`) | Mục đích & Tương tác |
|---|---|---|
| `1` | `WORLD_SOLID` | Địa hình, tường, đá cố định (Mọi thực thể va chạm). |
| `2` | `WORLD_CAMERA_SOLID` | Chỉ tường/đất/công trình lớn làm dừng `camera/anti_clip.gd` (Loại bỏ tán lá, hàng rào mỏng). |
| `3` | `CAMERA_OCCLUDABLE` | Vật cản lớn giữa Camera và Player (Cột đình, tán cây to) dùng cho `occlusion.gd` Dither Fade. |
| `4` | `PLAYER_BODY` | Thân `CharacterBody3D` người chơi. |
| `5` | `ENEMY_BODY` | Thân `CharacterBody3D` quái vật & Boss. |
| `6` | `PLAYER_HITBOX` | Vùng tấn công của Người chơi (Mask quét `ENEMY_HURTBOX`). |
| `7` | `ENEMY_HITBOX` | Vùng tấn công của Quái vật (Mask quét `PLAYER_HURTBOX`). |
| `8` | `PLAYER_HURTBOX` | Vùng nhận sát thương của Người chơi. |
| `9` | `ENEMY_HURTBOX` | Vùng nhận sát thương của Quái vật. |
| `10` | `INTERACTABLE` | Rương, NPC, Thảo dược, Cổng dịch chuyển (`Interactable` interface). |
| `11` | `ENVIRONMENT_SENSOR` | Vùng Nước (`Submerged`), Mái hiên che mưa, Vùng chuyển Region. |
| `12–16` | `PROJECTILE_RESERVE` | Đạn phép, vật thể ném, bẫy môi trường. |

*(Lưu ý Render Layer riêng cho Camera `VisualInstance3D.layers` ở Ngôi thứ 1: Bit `1` = Mặc định, Bit `2` = `LOCAL_PLAYER_HEAD` để `Camera3D.cull_mask` ẩn đầu khi ở Ngôi thứ 1 trong khi vẫn giữ `cast_shadow = SHADOWS_ONLY`).*

### 5.2. Hệ thống Shader Thống nhất & Global Uniforms (`assets/shaders/`)
Chỉ tồn tại **7 shader chính** dùng chung 2 file include (`common.gdshaderinc`, `illusions.gdshaderinc`) kết hợp `#if CURRENT_RENDERER == RENDERER_FORWARD_PLUS` / `RENDERER_MOBILE` / `RENDERER_COMPATIBILITY`:

- **Danh sách Global Shader Parameters (`project.godot` -> `shader_globals`)**:
  - `g_water_mode` (`int`: `0=Off`, `1=Simulated Sky/Fresnel`, `2=Hardware Real SSR`)
  - `g_gi_mode` (`int`: `1=Simulated Hemisphere+Cavity`, `2=Hardware Real GI`)
  - `g_sss_mode` (`int`: `0=Off`, `1=Simulated Wrap+Backlit`, `2=Hardware Real SSS`)
  - `g_fog_mode` (`int`: `0=Off`, `1=Simulated Height/Dist`, `2=Hardware Real Volumetric`)
  - `g_silk_mode` (`int`: `0=Off`, `1=Simulated Anisotropic`, `2=Hardware Real Clearcoat`)
  - `g_screen_fx_mode` (`int`: `0=Off`, `1=Simulated Overlay`, `2=Hardware Real Refraction`)
  - `g_world_wetness` (`float` `0.0..1.0`: Độ ướt bề mặt toàn thế giới khi trời mưa)
  - `g_wind_dir` (`vec3`: Hướng và cường độ gió toàn cầu cho cây/cỏ/lụa)
- **Bảo vệ Mobile Driver (Adreno/Mali):** Mọi `mat.tres` đều bind texture fallback `1x1` (white, flat normal, default orm) để không bao giờ sampling texture trống trên ubershader. Bật **Godot 4.8 Shader Baker** lúc Export cho Vulkan/Metal và chạy `warmup.gd` lúc Loading cho Compatibility.

### 5.3. Capability Gate & Player Settings (`capabilities.gd` + `settings.gd`)
1. Lúc Boot, `capabilities.gd` chạy Read-only Probe bằng:
   - `RenderingServer.get_current_rendering_method()` (`"forward_plus"`, `"mobile"`, `"gl_compatibility"`)
   - `RenderingServer.get_rendering_device()` + `RenderingServer.get_video_adapter_type()` + `get_video_adapter_name()`
   - `OS.get_memory_info()["physical"]`
2. Đối chiếu `configuration/rendering/capabilities.json` → sinh `HardwareReport` bất biến.
3. Trong `user_interface/screens/settings/`:
   - Người chơi **tự do chỉnh mọi mục**.
   - Nếu máy **không đạt chuẩn** ở hạng mục nào → Nút `"Thật (Hardware)"` ở mục đó hiện **Ổ khóa + lý do phần cứng**, người chơi vẫn chỉnh được giữa `Tắt` ↔ `Mô phỏng Siêu thực` (đảm bảo game luôn đẹp và đầy đủ hiệu ứng!).
   - Nếu máy **đạt chuẩn** → Mở khóa hoàn toàn để người chơi tự do bật tắt `"Thật"`.

### 5.4. Bể Đối tượng Công nghiệp & VFX Toàn Màn Hình
- **Mưa/Bão/Tuyết/Lá rơi:** 100% dùng `GPUParticles3D` gắn bám Camera (`rain_storm_rig.tscn`), **không** cấp phát qua Node Pool.
- **VFX Chiến đấu/Lửa/Khói/Kiếm khí:** Dùng `ObjectPool` (`object_pool.gd`):
  - Prewarm rải khung hình (`<= 2ms/frame`).
  - O(1) Ring-buffer / Free index stack; `hard_cap` tuân theo cấp độ VFX người chơi chọn.
  - Tràn `hard_cap` → `STEAL_OLDEST` (VFX/SFX) hoặc `DROP_BY_PRIORITY` (Projectile).
  - Zero `add_child`/`remove_child` runtime — chỉ gọi `Poolable.on_activate()` / `on_deactivate()`.
  - Spatial Coalescing (`< 0.5m` trong `< 50ms`) + Giới hạn `<= 2` đèn động pooled toàn cảnh để chống GPU hang.
- **Full-Screen VFX (`screen_fx.tscn` + `screen_fx.gdshader`):**
  - 1 `ColorRect` duy nhất đặt dưới UI `CanvasLayer`.
  - Khi mọi tham số (`u_wet_lens`, `u_submerged`, `u_damage_pulse`, `u_shockwave`, `u_speed_lines`) `== 0` hoặc người chơi chọn `Tắt`: đặt `visible = false` (0% chi phí, 0% copy back-buffer).
  - Chế độ `Mô phỏng` chạy Overlay/UV cực nhẹ (0 copy back-buffer); Chế độ `Thật` bật `hint_screen_texture` khúc xạ thật.

### 5.5. Camera Toàn diện (`domain/systems/camera/`)
- **Anti-Clip (`anti_clip.gd`):** SphereCast + 4 Whiskers trên mask `WORLD_CAMERA_SOLID`, rút nhanh khi đụng tường, nhả êm khi thoát tường, ép Dither nhân vật nếu `< 0.65m`.
- **Occlusion (`occl.gd`):** `OccluderInstance3D` + Frustum culling + Behind-camera throttling cho AI/Anim/VFX + Opaque Object Dither cho vật thể trên `CAMERA_OCCLUDABLE`.
- **Shake (`shake.gd`):** 3 kênh tách rời trên `OffsetRig` (Trauma Noise, Directional Shockwave Impulse, Landing/FOV Kick), suy giảm theo khoảng cách, có thanh trượt Accessibility (0–100%).
- **3 Góc Nhìn (`modes/`):** `third.gd` (Orbit/Shoulder/Lock-on), `first.gd` (`SocketHeadEye`, `cull_mask` ẩn `LOCAL_PLAYER_HEAD` + `SHADOWS_ONLY`), `second.gd` (Target/Boss/NPC POV hướng về Player, fallback mượt về Ngôi thứ 3 nếu mất mục tiêu).

### 5.6. Combat, Animation, Navigation, Audio & World Streaming
- **Combat & Locomotion:** `LocomotionMotor` dùng chung Player & AI; `SkillRunner` chạy theo `Clock` (đồng bộ Hitstop & AttackSpeed); `AIDirector` giới hạn token quái đánh đồng thời.
- **Animation (Godot 4.8):** Cấm dùng `SkeletonIK3D` (deprecated); bắt buộc dùng `SkeletonModifier3D` (`LookAtModifier3D`, `SpringBoneSimulator3D`). Bone budget: Mob `<= 45`, Hero/Boss `<= 80`, max `4 weights/vertex`. Quái xa `> 20m` hoặc sau lưng Camera hạ tick `AnimationTree` xuống 15–30 Hz.
- **World & Navigation:** Cell `100m x 100m`, `origin_shift.gd` dịch gốc tọa độ khi vượt `512m–1000m`, Baked `LightmapGI` + `ReflectionProbe` làm nền chuẩn cho Mobile/Compatibility, `navigation/baker.gd` nạp/xả `NavigationRegion3D` theo Cell.
- **Audio:** SFX ngắn dùng `WAV/IMA-ADPCM`; BGM/Thoại dùng `Ogg Vorbis` streaming; `sfx_ctrl.gd` giới hạn `12–16` voice đồng thời trên Mobile; `mixer.gd` bật Low-pass khi lặn nước.

---

## 6. NGÂN SÁCH HIỆU NĂNG THỰC CHIẾN & BẢO MẬT PHÁT HÀNH (AAA GATES)

| Tiêu chí | Ngưỡng Bắt buộc (Mobile 3–4 GB RAM) | Cách Kiểm chứng |
|---|---|---|
| **Frame Time** | `<= 16.6ms` (60 FPS) / `<= 33.3ms` (30 FPS ổn định) | `tests/benchmarks/frame_pacing.gd` + `dumpsys SurfaceFlinger` |
| **Draw Calls** | `<= 100 – 150` / frame | `tests/benchmarks/combat_stress.gd` (25 quái + mưa) |
| **Active Triangles** | `<= 150k – 300k` / frame | HLOD + Baked Occlusion Culling |
| **Working RAM** | `<= 1.2 GB` thực dụng (Chừa RAM cho OS Android) | `tests/benchmarks/memory_soak.gd` (1000 chu kỳ Streaming) |
| **Textures** | **ASTC (4x4/6x6)**, Max `1024–2048px`, Godot 4.8 Mip Streaming | Strip S3TC/BPTC trong Export Mobile |
| **Scaling & AA** | Bilinear Scaling 3D + FXAA (**Cấm MSAA 4x trên Mobile**) | `configuration/rendering/tiers.json` |
| **Base Install Size** | `<= 150 MB` cho Base APK/AAB; còn lại tách Modular `.pck` | `application/live_operations/asset_packs.gd` |
| **16 KB Page Size** | **BẮT BUỘC 100% `.so` đạt chuẩn 16 KB (Deadline 01/02/2027)** | Kiểm tra ELF alignment trước mọi bản Android release |
| **Swappy Fix** | Re-apply `Engine.max_fps` sau `NOTIFICATION_APPLICATION_RESUMED` | `foundation/services/lifecycle.gd` |
| **Crash Reporting** | Tích hợp `sentry-godot` + lưu `debugsymbols_android_release.zip` | Upload lên Play Console trong CI/CD |

---

## 7. LỘ TRÌNH XÂY DỰNG TỪ PHASE 0 → PHASE 7 (KÈM ACCEPTANCE GATES)

- **Phase 0 — Khởi tạo & Hiến pháp Repo:**
  - Tạo cây thư mục chuẩn v3.0, `.gdignore` (`source_artwork/`, `documentation/`, `builds/`), cấu hình Strict Typing trong `project.godot`, `configuration/physics/layers.json`, `shader_globals`, `export_presets.cfg` (`exclude_filter = "tools/*, tests/*"`).
  - *Gate:* `data_validator` xác minh cây thư mục 0% vi phạm quy tắc đặt tên & 0% warning cấu hình.
- **Phase 1 — Layer 1 Foundation & Interfaces:**
  - Code `foundation/interfaces/*`, `Result`, `StateMachine`, `EventBus`, `deep_freeze()`, `Clock`, `Logger`, `ObjectPool` (O(1) + `hard_cap` + `STEAL_OLDEST`), `StorageIO` (1-file Atomic + `WorkerThreadPool`), `AssetLoader` (Scoped Cache), `Capabilities` (Hardware Probe), `Settings` + `Lifecycle` (Swappy Fix + Pause Hook), `App` Autoload.
  - *Gate:* Pass 100% `tests/foundation/` (bao gồm stress test 10.000 chu kỳ `ObjectPool` 0 leak & `deep_freeze` nested).
- **Phase 2 — Data Kernel, Persistence & Entry Flow:**
  - Code `domain/kernel/` (`interfaces`, `definitions/catalog.gd`, `events`, `value_objects`), `DataStore`, `data_validator/cli.gd`, `persistence/` (`coord.gd`, `bundle.gd`, `migrator.gd`, `recovery.gd`), `application/flow.gd`, `bootstrap/entry`, `main_menu` & `settings` UI (hiển thị nút Khóa/Mở khóa phần cứng).
  - *Gate:* Pass 100% `tests/data/` & `tests/persistence/` (giả lập crash giữa chừng khi ghi save -> tự hồi phục từ `.bak1` & đưa file hỏng vào `quarantine/`).
- **Phase 3 — Unified Shaders, Actors, Camera & Combat Core:**
  - Viết bộ 7 Shader thống nhất (`assets/shaders/`), dựng `assets/actors/hero/prefab.tscn` tự trị 0% code, `attributes/`, `locomotion/`, `combat/` (`SkillRunner` đồng bộ `Clock`), `camera/` (đủ 3 ngôi + `anti_clip` + `occl` + `shake`), `player/`, `InputRouter` + `VirtualJoystick`.
  - *Gate:* Pass `tests/combat/`; kiểm tra thực tế copy `assets/actors/hero/` sang project trống chạy ngay; kiểm tra Ngôi 1/2/3 & chống xuyên tường mượt.
- **Phase 4 — AI, Navigation, Audio & Full-Screen VFX:**
  - Code `navigation/`, `artificial_intelligence/` (`director.gd` token limit), `audio/` (`mixer.gd`, `sfx_ctrl.gd` polyphony cap), `visual_effects/` (`spawner.gd`, `warmup.gd`, `weather.gd`, `screen_fx.tscn` + `screen_fx.gdshader`).
  - *Gate:* `tests/benchmarks/combat_stress.gd` đạt `>= 60 FPS` (hoặc `30 FPS` ổn định ở máy yếu) với 25 quái + mưa bão + combat VFX liên hoàn, Draw Calls `<= 150`, 0 allocation spike.
- **Phase 5 — RPG Loops, Dialogue & Cinematics:**
  - Code `cultivation/`, `inventory/`, `quest/`, `dialogue/`, `cinematics/`, `coordinators/` (`loot`, `rewards`, `interact`), `view_models/` & UI `heads_up_display/` + `panels/`.
  - *Gate:* Pass `tests/integration/rpg_loop.gd` (Đánh quái → Nhặt đồ → Đột phá cảnh giới → Làm nhiệm vụ → Đối thoại → Save/Reload khớp 100%).
- **Phase 6 — World Streaming, Floating Origin & Live-Ops:**
  - Code `world/` (`grid`, `streamer`, `cell_state`, `lod_proxy`, `origin_shift`), `live_operations/` (`asset_packs`, `patcher`, `cloud_sync`), tích hợp `integrations/` (`sentry`, `google_play`, `apple_store`).
  - *Gate:* Pass `tests/benchmarks/memory_soak.gd` & kiểm tra trên thiết bị Android RAM 3–4 GB chạy qua nhiều Cell không vượt 1.2 GB Working RAM, không stutter.
- **Phase 7 — Release Hardening & Store Compliance:**
  - Audit 16 KB Page Size Alignment trên mọi `.so`, xuất `debugsymbols`, chạy full `tests/` + `data_validator` kiểm tra tràn chữ tiếng Việt/Anh trên UI, xác nhận `tools/` & `tests/` bị loại 100% khỏi gói đóng gói cuối cùng.

---

## 8. GIAO THỨC THỰC THI BẮT BUỘC CHO AI CODING AGENT

Trước khi viết hoặc chỉnh sửa **BẤT KỲ** file nào, AI bắt buộc tự kiểm tra 5 bước sau:
1. **Check Path & Naming:** Thư mục có viết tắt không? Tên file có lặp tên thư mục cha/tổ tiên không? Interface có nằm đúng trong `foundation/interfaces/` hoặc `domain/kernel/interfaces/` và không có tiền tố `i_` không?
2. **Check Dependency Matrix:** File đang viết thuộc Layer nào? Mọi câu lệnh `preload()` / `class_name` bên trong có vi phạm DAG hay chạm vào module Bậc 2B anh em không?
3. **Check Static Typing:** Tất cả biến, tham số hàm, giá trị trả về có khai báo kiểu tường minh chưa? Có phát sinh `Variant` ẩn nào không?
4. **Check Hot-Path Memory & Shader Rule:** Trong `_process()` / `_physics_process()` / Combat / VFX có `instantiate()`, `add_child()`, `Dictionary["key"]`, hay tách shader theo renderer không? Nếu có → **Từ chối & Refactor ngay**.
5. **Check Control & Data Integrity:** Có tự ý sửa cài đặt đồ họa của người chơi không? Chỉ số gameplay có được đọc từ `Catalog` Typed DTO (thay vì hardcode) không? Sau khi viết xong, chạy test tương ứng trong `tests/` để xác nhận PASS.