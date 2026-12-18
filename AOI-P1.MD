# BẢN 1: `01_AOIVERSE_CONSTITUTION_AND_WORKSPACE.md`

> **CHỈ THỊ DÀNH CHO MỌI AI AGENT:**
> Đây là **Tài liệu Gốc #1/4** của dự án **AOIVERSE**. Mọi thao tác tạo thư mục, đặt tên file, cấu hình Engine, hoặc viết code/dữ liệu ở các tài liệu #2, #3, #4 **BẮT BUỘC** tuân thủ tuyệt đối tài liệu này. Không tự ý đổi tên thư mục, không thêm viết tắt ngoài Từ điển Khóa cứng, không phá vỡ Ma trận Phụ thuộc DAG.

---

## PHẦN A — TỔNG QUAN KỸ THUẬT & MỤC TIÊU NỀN TẢNG

| Hạng mục | Đặc tả Khóa cứng |
| :--- | :--- |
| **Tên dự án / Codebase Root** | `aoiverse` (`res://`) |
| **Thể loại & Quy mô** | 3D Action RPG Tu Tiên / Kiếm Hiệp (Cross-Platform Mobile-First AAA) |
| **Engine & Physics** | **Godot Engine `4.8-stable`** + **Jolt Physics** (3D) + **3D Physics Interpolation = ON** |
| **Nền tảng & Tuân thủ Store** | **Android** (Target API 36, **16 KB ELF Page Size Aligned** trước hạn 01/02/2027) [3.4.9], **iOS**, **PC (Windows/Linux)** |
| **Renderers Hỗ trợ** | `Mobile` (Mặc định Mobile), `Forward+` (PC / Flagship High-End), `GL Compatibility` (Fallback GPU cũ) |
| **Ngân sách Mobile Mục tiêu** | `<= 33.3 ms` (30 FPS ổn định) hoặc `<= 16.6 ms` (60 FPS trên máy đủ ngưỡng); `<= 150` Draw Calls; `<= 1.2 GB` Working RAM; `<= 150 MB` Base APK/AAB |
| **Ngôn ngữ & Bản địa hóa** | GDScript Strict Static Typing (`4.8`), Localization `vi` (Tiếng Việt) & `en` (Tiếng Anh) |

---

## PHẦN B — HIẾN PHÁP KỸ THUẬT (12 ĐIỀU RĂN BẤT BIẾN — v3.1)

### Điều 1 — Kiến trúc Phân tầng Nghiêm ngặt (Strict DAG)
Dự án chia thành **5 Tầng theo chiều phụ thuộc một chiều từ trên xuống dưới (Cấm tuyệt đối import ngược hoặc vòng lặp)**:
* **Layer 0 (`assets/`, `data/`, `configuration/`):** Dữ liệu thuần và tài nguyên thô. **CẤM 100% tham chiếu tới bất kỳ `.gd` script nào của Layer 1–4.**
* **Layer 1 (`foundation/`):** Tiện ích cốt lõi, `Result`, `ObjectPool`, `EventBus` (cơ chế phát/nhận generic), Interfaces dịch vụ nền tảng, `App` host. Chỉ đọc được Layer 0 (`configuration/` nếu cần lúc boot). **Cấm biết đến gameplay (`domain/`), `application/`, `user_interface/`.**
* **Layer 2 (`domain/`):** Chia làm 2 tiểu tầng:
  * **Layer 2K (`domain/kernel/`):** Definitions (Data DTO), Constants, Value Objects, Events DTOs, Capability/Service `@abstract` Contracts. Chỉ phụ thuộc Layer 1 & đọc Schema/DTO.
  * **Layer 2A (`domain/systems/` lõi cơ bản):** `attributes`, `locomotion` ← `combat`, `navigation` ← `world`. Chỉ phụ thuộc Layer 1 & 2K (và đúng chiều mũi tên nội bộ 2A).
  * **Layer 2B (`domain/systems/` tính năng độc lập):** `player`, `camera`, `artificial_intelligence`, `cultivation`, `inventory`, `economy`, `quest`, `dialogue`, `environment`, `audio`, `visual_effects`, `cinematics`. Chỉ phụ thuộc Layer 1, 2K, 2A. **TUYỆT ĐỐI CẤM module 2B này import trực tiếp module 2B khác!**
* **Layer 3 (`application/`):** Nhạc trưởng điều phối (`session/assembly.gd`, `coordinators/`, `persistence/`, `live_operations/`, `capabilities/`, `view_models/`). Có quyền kết nối toàn bộ Layer 1, 2K, 2A, 2B.
* **Layer 4 (`user_interface/`, `bootstrap/`):**
  * `user_interface/`: Chỉ được import Layer 0 (`assets/fonts/`, `assets/user_interface/`), Layer 1 (`Result`, `SafeArea`), và **Layer 3 (`view_models/`, `flow.gd`, `input_router.gd`)**. **CẤM TUYỆT ĐỐI** import bất kỳ file nào trong `domain/` (kể cả `domain/kernel/events/`).
  * `bootstrap/`: Điểm khởi động (`entry.tscn`, `entry.gd`), nối `App` và `flow.gd`.
* **Ngoại lệ Cô lập (`tests/`, `tools/`):** Chỉ chạy ở Dev/CI, **tuyệt đối không được `preload()` hay `import` bởi Layer 1–4**. `tools/developer_overlay/` chỉ được gắn động ở Runtime khi `OS.is_debug_build() == true` và `ResourceLoader.exists(...)`.

### Điều 2 — Pure Dependency Injection & Cô lập EventBus
* `App` (`foundation/app.gd`) là **Autoload DUY NHẤT** trong toàn dự án, đóng vai trò **Composition Root & Lifecycle Host**.
* **CẤM Layer 2 (`domain/`) gọi trực tiếp singleton `App`!** Mọi dependency dùng chung (`EventBus`, `Clock`, `Logger`, `DataStore`, `ObjectPool`, `AssetLoader`) được `application/session/assembly.gd` **tiêm (Inject)** vào các system thông qua constructor/method `configure(...)` hoặc `setup(...)`.
* Giao tiếp ngang giữa các hệ thống Layer 2B chỉ đi qua **EventBus (`foundation/patterns/event_bus.gd`) với Payload thuộc `domain/kernel/events/`**, hoặc thông qua **Capability Contracts (`domain/kernel/interfaces/`)**, hoặc được ghép nối tại Layer 3 (`application/`).
* Giao tiếp giữa Layer 3 (`view_models/`) và Layer 4 (`user_interface/`) chỉ đi qua **Godot `signal`** và **Read-only View Snapshot** của `view_models/`.

### Điều 3 — Quản lý Bộ nhớ, Cache & Vòng đời Session (Teardown Gate)
* Toàn bộ tài nguyên nạp qua `foundation/services/asset_loader.gd` có **Giới hạn Cache Cứng** (LRU theo Region Cell).
* Khi thoát ra Main Menu hoặc nạp Save khác, `application/session/teardown.gd` phải chạy chuỗi hủy bắt buộc: Dừng Simulation → Xả/Dọn `AIDirector` & Combat → Flush Save → Thu hồi 100% `ObjectPool` → Gỡ Region đang stream → **Kiểm tra `EventBus.get_total_subscriber_count() == 0` (hoặc bằng baseline)** → Reset `Clock` & Global Shader Uniforms.

### Điều 4 — Quy tắc Đặt tên Tuyệt đối (Thư mục Đầy đủ — File Viết tắt Chuẩn — Zero Lặp Cha–Con)
* **4A — Tên Thư mục (`snake_case` Tiếng Anh ĐẦY ĐỦ):** Cấm mọi từ viết tắt ở tên thư mục (`user_interface/`, `visual_effects/`, `artificial_intelligence/`, `heads_up_display/`, `live_operations/`, `developer_overlay/`, `shared_libraries/`).
* **4B — Tên File (`snake_case` DÙNG TỪ VIẾT TẮT CHUẨN):** Mọi file bắt buộc dùng chính xác từ viết tắt đã khóa cứng trong **Phần C (Từ điển Viết tắt)** nếu từ gốc nằm trong bảng đó.
* **4C — Zero Lặp Gốc từ Cha–Con:** Tên file **TUYỆT ĐỐI KHÔNG** chứa từ hoặc gốc từ (kể cả dạng viết tắt) đã xuất hiện ở **thư mục cha trực tiếp** của nó (ví dụ: cấm `visual_effects/screen_fx.tscn`, phải đặt `visual_effects/camera_overlay.tscn`; cấm `user_interface/common/ui_router.gd`, phải đặt `user_interface/common/panel_stack.gd`; cấm `player/player_ctrl.gd`, phải đặt `player/ctrl.gd`).

### Điều 5 — Hợp đồng `@abstract` & Capability Component Pattern (Khắc phục Đơn kế thừa GDScript)
* Trong Godot 4.8, GDScript chỉ hỗ trợ **đơn kế thừa** (chưa có `traits` đa kế thừa) [5.1.3]. Mọi hợp đồng kiến trúc dùng từ khóa **`@abstract`** (Godot 4.5+) [2.3.2] nhưng chia làm 2 dạng:
  1. **Service / Strategy / State Contract (`@abstract class` kế thừa trực tiếp):** Dùng cho `CrashReporter`, `CloudStorage`, `StoreBilling`, `Analytics`, `CameraMode`, `EntityState`.
  2. **Multi-Role Entity Capability (`@abstract class <Capability> extends Node` hoặc `RefCounted` Adapter):** Dùng cho `DamageReceiver`, `InteractTarget`, `StatSrc`, `PersistentAgent`, `Targetable`, `Poolable`, `Resettable`. Entity chính (`CharacterBody3D`, `Node3D`) **KHÔNG** `extends` chúng mà gắn chúng làm **Child Node / Attached Capability** và đăng ký vào `CapabilityRegistry` (`assembly.gd`) để tra cứu O(1). **CẤM dùng Duck Typing (`has_method()`)** trong hot-path!

### Điều 6 — Model 3D & Prefab Layer 0 Tự trị Tuyệt đối
* Toàn bộ Prefab thực thể (`assets/actors/<tên>/prefab.tscn`), môi trường (`assets/environment/<tên>/prefab.tscn`), và hiệu ứng (`assets/visual_effects/<nhóm>/<tên>.tscn`) nằm ở **Layer 0 với 0% `.gd` script gắn trên `.tscn`**.
* Mỗi `assets/actors/<tên>/` là **1 gói tự trị**: copy nguyên thư mục đó sang dự án trống khác phải mở và chạy được idle animation mà không vỡ dependency. Thư viện chuyển động dùng chung nằm riêng tại `assets/shared_libraries/humanoid_animations/` và được gắn/remap vào `AnimationMixer` ở runtime tại Layer 3 (`assembly.gd`), không hard-reference chéo giữa các thư mục actor.
* **Scale Root & `Skeleton3D` Bắt buộc = `(1.0, 1.0, 1.0)`** (mọi scale phải Apply trong Blender trước khi export `.glb`) để tránh lỗi vật lý của `SpringBoneSimulator3D` [4.3.2, 5.4.1].

### Điều 7 — Kiến trúc Shader & Dual-Renderer Trung thực
* Duy trì **1 tổ hợp Shader duy nhất** dùng `#if CURRENT_RENDERER == RENDERER_FORWARD_PLUS / RENDERER_MOBILE / RENDERER_COMPATIBILITY` (Godot 4.4+) [3.2.1].
* Mọi `.gdshaderinc` phải xử lý đồng bộ sự khác biệt của `GL Compatibility` (**OpenGL NDC Z `[-1, 1]`**, **sRGB LDR buffer không HDR**, không có `FXAA` và không có `Texture Mip-Level Streaming`) [3.1.8, 3.2.3, 3.2.6, 4.2.4].
* Phân biệt rõ tính năng **Hardware Real**: `Real SSR`, `Volumetric Fog`, `SDFGI/SSIL` **CHỈ** mở khóa trên `Forward+` (không khả dụng trên `Mobile` renderer) [4.2.4, 4.2.8]. `Warm-up PSO` (`warmup.gd`) chạy **cho cả 3 renderer** khi tải màn chơi (không bỏ qua Vulkan/Metal kể cả khi dùng Shader Baker, vì Shader Baker không chạy khi export `--headless` và không thay thế được bước link PSO của GPU driver Mobile) [5.4.6, 6.2.2, 6.2.8].

### Điều 8 — Cổng Kiểm định Phần cứng Trung thực (Honest Capability Gate)
* Tại Boot, `application/capabilities/probe.gd` phân loại máy thành Tier (`ULTRA_PC`, `HIGH_MOBILE`, `MID_MOBILE`, `LOW_MOBILE`, `LEGACY_COMPAT`).
* Trên `GL Compatibility`, vì `RenderingServer.get_rendering_device()` là `null` và `get_video_adapter_type()` trả về `DEVICE_TYPE_OTHER` [4.2.4], bắt buộc probe bổ sung qua `get_video_adapter_name()`, `OS.get_memory_info()` và whitelist GPU.
* **Không tự ý downgrade âm thầm FPS/Visual của người chơi** (kiểm soát Swappy `swappy_mode` [5.2.1] không tự hạ 60→30 FPS ngoài ý muốn; nếu đổi Renderer giữa `Mobile` và `Forward+`, thông báo rõ cần restart app). Cảnh báo người chơi rõ ràng khi bật cài đặt vượt ngưỡng khuyến nghị của Tier.

### Điều 9 — Kiến trúc Data-Driven & Kiểm định Schema Toàn phần
* Mọi chỉ số chiến đấu, kỹ năng, quái vật, vật phẩm, cảnh giới, kinh tế, vùng bản đồ, quest, dialogue nằm ở `data/` (`.json`, `.po`).
* **100% file `.json` bắt buộc có JSON Schema tương ứng** trong `data/schemas/` và phải vượt qua `tools/data_validator/cli.gd` (kiểm tra kiểu, phạm vi, ID duy nhất, tham chiếu chéo `xref`, vòng lặp Quest/Dialogue, bảng chữ cái Unicode Tiếng Việt).
* `DataStore` không truyền raw `Variant` vào `domain/`; mọi dữ liệu đọc từ JSON phải đi qua `foundation/utilities/json_coerce.gd` để ép đúng kiểu tĩnh (`int`, `float`, `Vector3`, Typed Array) trước khi tạo `Definition`.

### Điều 10 — Strict Static Typing Tuyệt đối & Error Boundary
* Bắt buộc `class_name`, ép kiểu tĩnh 100% tham số, biến, kiểu trả về (`-> Result`, `-> void`, v.v.).
* Trong `project.godot`, bật **`Error` (level 2)** cho:
  * `UNTYPED_DECLARATION`
  * `INFERENCE_ON_VARIANT`
  * `UNSAFE_PROPERTY_ACCESS`
  * `UNSAFE_METHOD_ACCESS`
  * `UNSAFE_CAST`
  * `UNSAFE_CALL_ARGUMENT`
  * `RETURN_VALUE_DISCARDED` *(Ép mọi caller không được bỏ quên `Result`)*
  * `INTEGER_DIVISION`
  * `SHADOWED_VARIABLE`
  * `STATIC_CALLED_ON_INSTANCE`
  * `UNUSED_PARAMETER`
* Đặt `INFERRED_DECLARATION = 0 (Disabled)` để cho phép `var x := 10` khi vế phải đã có kiểu tĩnh xác định.
* Toàn bộ hàm I/O, load, save, transaction, parse phải trả về `Result` (`foundation/patterns/result.gd`) — **cấm nuốt lỗi im lặng**.

### Điều 11 — Zero-Allocation Combat, Physics Interpolation & Multi-Channel Clock
* Trong vòng lặp nóng (Combat, Camera Anti-Clip, AI Perception, Projectiles): **CẤM** tạo `Object/Node`, **CẤM** nối chuỗi, **CẤM** `preload()`/`load()`, **CẤM** dùng `intersect_ray()`/`intersect_shape()` cấp phát `Dictionary` truyền thống — **BẮT BUỘC dùng Godot 4.8 Allocation-Free Physics Queries (`*_into`: `intersect_ray_into`, `intersect_shape_into`, `cast_motion_into`)** với Result Buffer cấp phát sẵn [6.1.5].
* Bật **3D Physics Interpolation** để tách simulation `60 Hz` khỏi render `30/40/45/60/90/120 Hz`.
* `Clock` (`foundation/utilities/clock.gd`) vận hành tối thiểu 3 kênh độc lập: `SimTime` (chịu Pause/TimeScale), `EntityLocalTime` (Hitstop cục bộ cho kẻ đánh & kẻ trúng), `UnscaledTime` (UI, Camera Shake, Audio BGM).
* Mọi thực thể Pooled (kể cả `Trail3D` của Godot 4.8 [3.1.8] và `GPUParticles3D`) phải được `PoolAdapter` reset/clear sạch buffer trước khi dịch chuyển vị trí tái sử dụng.

### Điều 12 — Release Security, Atomic Pause Save & Store Compliance
* **Release Filter Chính xác:** `export_presets.cfg` dùng **`exclude_filter="tools/*,tests/*"` (TUYỆT ĐỐI KHÔNG có khoảng trắng sau dấu phẩy)** + kích hoạt `script_export_mode` (compiled/binary tokens) + chạy `tools/release_auditor/` kiểm định lại `.pck`/`.aab` đầu ra đạt `0` file `tools/*`, `tests/*` và **100% `.so` đạt 16 KB ELF Page Alignment** [3.4.9].
* **Atomic Save & Pause Flush:** Mọi ghi Save dùng Write-Temp → `flush()` → Atomic Rename + Quarantine bản hỏng. Khi nhận `NOTIFICATION_APPLICATION_PAUSED`, áp dụng **Debounce 300ms** (chống Android Vulkan bắn sự kiện 2 lần [7.4.3]) và chạy **Synchronous Emergency Flush (timeout tối đa `1500ms` cho iOS)** trước khi OS đóng băng tiến trình [7.4.8].
* **Live-Ops Security:** Mọi `.pck` patch tải ngoài phải qua xác minh **Chữ ký số Ed25519** + **SHA-256** (`patcher.gd`). Mọi dữ liệu người dùng tuân thủ Store Privacy & In-App Account Deletion (`privacy_account.gd`).

---

## PHẦN C — TỪ ĐIỂN VIẾT TẮT KHÓA CỨNG (BẮT BUỘC CHO 100% TÊN FILE)

> **Quy tắc:** Khi đặt tên file `.gd`, `.tscn`, `.tres`, `.gdshader`, `.json`, nếu khái niệm có mặt trong bảng dưới đây, **BẮT BUỘC** dùng đúng từ viết tắt cột bên trái. Tên **thư mục** luôn dùng cột **Từ gốc Đầy đủ** (không viết tắt). **Cấm tuyệt đối** tạo viết tắt mới ngoài bảng này.

| Viết tắt chuẩn (Dùng cho File) | Từ gốc Đầy đủ (Dùng cho Folder / Tài liệu) | Ví dụ Áp dụng Hợp lệ | Ví dụ Cấm (Lặp Cha–Con hoặc Sai chuẩn) |
| :--- | :--- | :--- | :--- |
| `ai` | Artificial Intelligence *(chỉ dùng trong định danh code nếu cần, file trong `artificial_intelligence/` không cần tiền tố `ai_`)* | `artificial_intelligence/percept.gd` | `artificial_intelligence/ai_ctrl.gd` |
| `anim` | Animation | `shared_libraries/humanoid_animations/anim_map.tres` | `hero/animation_controller.gd` |
| `api` | Application Programming Interface | `live_operations/api_client.gd` | `live_operations/interface_client.gd` |
| `bgm` | Background Music | `audio/bgm_ctrl.gd` | `audio/background_music_ctrl.gd` |
| `brkthr` | Breakthrough | `cultivation/brkthr.gd`, `events/realm_brkthr.gd` | `cultivation/breakthrough.gd` |
| `buf` | Buffer | `combat/hit_buf.gd` | `combat/hit_buffer.gd` |
| `cam` | Camera | *(File ngoài `camera/`)* `tests/cam_rig.gd` | `camera/cam_rig.gd` *(Lặp cha–con!)* |
| `cfg` | Configuration | `configuration/runtime/app_cfg.json` | `configuration/configuration.json` |
| `chg` | Changed | `events/region_chg.gd`, `events/item_chg.gd` | `events/region_changed.gd` |
| `cli` | Command-Line Interface | `tools/data_validator/cli.gd` | `tools/data_validator/command_line.gd` |
| `coord` | Coordinator / Coordinate | `persistence/coord.gd` | `coordinators/coord.gd` *(Lặp cha–con!)* |
| `ctrl` | Controller | `player/ctrl.gd`, `audio/sfx_ctrl.gd` | `player/controller.gd` |
| `ctx` | Context | `combat/cast_ctx.gd` | `combat/cast_context.gd` |
| `def` | Definition | *(File ngoài `definitions/`)* `tools/def_check.gd` | `definitions/combat_def.gd` *(Lặp cha–con!)* |
| `dir` | Direction / Directory | `world/wind_dir.gd` | `world/wind_direction.gd` |
| `dmg` | Damage | `combat/dmg_math.gd`, `value_objects/dmg_payload.gd` | `combat/damage_math.gd` |
| `env` | Environment | `events/env_exposure.gd` | `environment/env_ctrl.gd` *(Lặp cha–con!)* |
| `equip` | Equipment | `inventory/equip.gd` | `inventory/equipment.gd` |
| `err` | Error | `constants/err_codes.gd` | `constants/error_codes.gd` |
| `fx` | Effect / Effects | `shaders/particle_fx.gdshader` | `visual_effects/screen_fx.tscn` *(Lặp cha–con!)* |
| `hud` | Heads-Up Display | `view_models/hud.gd` | `heads_up_display/hud.tscn` *(Lặp cha–con!)* |
| `id` / `ids` | Identifier / Identifiers | `registries/global_ids.json` | `registries/global_identifiers.json` |
| `impl` / `impls` | Implementation / Implementations | `services/stub_impls.gd` | `services/stub_implementations.gd` |
| `io` | Input/Output | `services/storage_io.gd` | `services/storage_input_output.gd` |
| `lod` | Level of Detail | `world/lod_proxy.gd` | `world/level_of_detail_proxy.gd` |
| `mat` | Material | `hero/mat.tres` | `hero/material.tres` |
| `mgr` | Manager | `live_operations/pack_mgr.gd` | `live_operations/pack_manager.gd` |
| `mod` | Modifier | `value_objects/stat_mod.gd`, `attributes/mod_stack.gd` | `attributes/modifier_stack.gd` |
| `nav` | Navigation | *(File ngoài `navigation/`)* `tests/nav_mesh.gd` | `navigation/nav_baker.gd` *(Lặp cha–con!)* |
| `ns` | Namespace | `events/ns.gd` | `events/namespace.gd` |
| `occl` | Occlusion | `camera/occl.gd` | `camera/occlusion.gd` |
| `orm` | Occlusion / Roughness / Metallic | `hero/orm.png` | `hero/occlusion_roughness_metallic.png` |
| `percept` | Perception | `artificial_intelligence/percept.gd` | `artificial_intelligence/perception.gd` |
| `pos` | Position | `value_objects/world_pos.gd` | `value_objects/world_position.gd` |
| `prog` | Progression | `cultivation/prog.gd`, `events/quest_prog.gd` | `cultivation/progression.gd` |
| `proj` | Projectile | `combat/proj_runner.gd` | `combat/projectile_runner.gd` |
| `req` | Request | `value_objects/cast_req.gd` | `value_objects/cast_request.gd` |
| `res` | Resource / Result / Response | `patterns/res_codes.gd` | `patterns/response_codes.gd` |
| `rng` | Random Number Generator | `utilities/rng.gd` | `utilities/random_generator.gd` |
| `rpg` | Role-Playing Game | `tests/integration/rpg_loop.gd` | `tests/integration/role_playing_loop.gd` |
| `sfx` | Sound Effects | `audio/sfx_ctrl.gd` | `audio/sound_effects_ctrl.gd` |
| `sim` | Simulation | `utilities/sim_clock.gd` | `utilities/simulation_clock.gd` |
| `src` | Source | `interfaces/stat_src.gd` | `interfaces/stat_source.gd` |
| `svc` | Service | `services/telemetry_svc.gd` | `services/telemetry_service.gd` |
| `tgt` | Target / Targeting | `combat/tgt_lock.gd`, `events/combat_tgt.gd` | `combat/targeting_lock.gd` |
| `ui` | User Interface | *(File ngoài `user_interface/`)* `tools/ui_audit.gd` | `user_interface/common/ui_router.gd` *(Lặp cha–con!)* |
| `vfx` | Visual Effects | *(File ngoài `visual_effects/`)* `services/vfx_pool.gd` | `visual_effects/vfx_spawner.gd` *(Lặp cha–con!)* |
| `xref` | Cross-Reference | `tests/data/xref.gd` | `tests/data/cross_reference.gd` |

---

## PHẦN D — MA TRẬN PHỤ THUỘC DAG BẤT BIẾN

```text
[Layer 0] assets/ , data/ , configuration/
             ▲ (Chỉ đọc dữ liệu/tài nguyên, Layer 0 CẤM 100% reference ngược lên Layer 1-4)
             │
[Layer 1] foundation/ (App Host, Result, ObjectPool, EventBus, Clock, Logger, StorageIO, DataStore, AssetLoader, JsonCoerce, Telemetry)
             ▲
             │
[Layer 2K] domain/kernel/ (Constants, Definitions, ValueObjects, Events, @abstract Contracts)
             ▲
             ├─────────────────────────────────────────────┐
[Layer 2A] domain/systems/:                              │
           attributes/ , locomotion/                     │
             ▲                                             │
           combat/ , navigation/                           │
             ▲                                             │
           world/ (Streamer, OriginShift, LOD, CellState)  │
             ▲                                             │
             └──────────────┬──────────────────────────────┘
                            │
[Layer 2B] domain/systems/: (CẤM TUYỆT ĐỐI import ngang giữa các module 2B!)
           player/ | camera/ | artificial_intelligence/ | cultivation/ | inventory/ |
           economy/ | quest/ | dialogue/ | environment/ | audio/ | visual_effects/ | cinematics/
                            ▲
                            │ (Chỉ kết nối thông qua EventBus + DI + Capabilities)
[Layer 3]  application/ (Session Assembly/Runner/Population/Teardown, Coordinators, Persistence, LiveOps, Capabilities, ViewModels)
                            ▲
                            │ (CHỈ qua Godot Signals & Read-only View Snapshots — UI CẤM chạm Layer 2!)
[Layer 4]  user_interface/ (Screens, HeadsUpDisplay, Panels, Widgets) & bootstrap/ (Entry Scene)

[Cô lập]   tests/ , tools/  ──► Bị loại bỏ 100% khỏi Build Release bằng exclude_filter="tools/*,tests/*"
                                tools/developer_overlay/ chỉ nạp động khi OS.is_debug_build() == true
```

---

## PHẦN E — DANH MỤC 100% THƯ MỤC & ÁNH XẠ FILE CHUẨN XÁC

> Mỗi file trong cây dưới đây được gắn thẻ tài liệu đặc tả chi tiết: **`[B1]`** = Tạo ngay ở Bản 1, **`[B2]`** = Đặc tả code chi tiết ở Bản 2, **`[B3]`** = Đặc tả dữ liệu/scene chi tiết ở Bản 3, **`[B4]`** = Đặc tả shader/CI/pipeline ở Bản 4.

```text
aoiverse/
├── AGENTS.md                                      # [B1/B4] Hiến pháp & Quy trình AI Agent (Đồng bộ từ AOI-X)
├── project.godot                                  # [B1] Cấu hình Godot 4.8-stable (Jolt, Strict Typing, Autoload App)
├── export_presets.cfg                             # [B1] Cấu hình Android (API 36, 16KB ELF), iOS, PC + exclude_filter
├── .gitignore                                     # [B1] Bỏ qua .godot/, build/, *.tmp
├── .gitattributes                                 # [B1] Quy chuẩn Git LFS cho binary assets
│
├── configuration/                                 # [LAYER 0] Cấu hình tĩnh đọc lúc Boot
│   ├── graphics/
│   │   ├── presets.json                           # [B3] Tier đồ họa (Ultra PC, High/Mid/Low Mobile, Legacy Compat)
│   │   └── hardware_rules.json                    # [B3] Whitelist/Blacklist GPU Adreno/Mali/Apple & ngưỡng RAM
│   ├── telemetry/
│   │   └── flags.json                             # [B3] Cờ Crash, Analytics, Thermal warning, Privacy defaults
│   └── runtime/
│       └── app_cfg.json                           # [B3] Giới hạn Pool, Cache LRU, Timeout Save, FPS divisors
│
├── data/                                          # [LAYER 0] Dữ liệu Cân bằng & Nội dung
│   ├── schemas/                                   # [B3] 14 JSON Schemas bắt buộc (100% coverage)
│   │   ├── combat.json
│   │   ├── skills.json
│   │   ├── enemies.json
│   │   ├── items.json
│   │   ├── realms.json
│   │   ├── status_effects.json
│   │   ├── loot_tables.json
│   │   ├── quests.json
│   │   ├── dialogues.json
│   │   ├── cultivation.json
│   │   ├── economy.json
│   │   ├── artificial_intelligence.json
│   │   ├── world.json
│   │   └── registries.json
│   ├── registries/
│   │   ├── global_ids.json                        # [B3] Từ điển ID chuẩn (Items, Skills, Regions, Quests)
│   │   └── err_codes.json                         # [B3] Bảng mã lỗi Result chuẩn hóa
│   ├── catalog/
│   │   ├── archetypes.json                        # [B3] Kiểu thân hình/tốc độ gốc
│   │   ├── realms.json                            # [B3] Hệ thống Cảnh giới Tu Tiên (Luyện Khí → Độ Kiếp)
│   │   ├── skills.json                            # [B3] Công pháp, Chiêu thức, Projectile, Cooldown, Linh lực
│   │   ├── status_effects.json                    # [B3] Buff/Debuff/DoT/Khống chế
│   │   ├── items.json                             # [B3] Pháp bảo, Đan dược, Linh thảo, Nguyên liệu
│   │   ├── enemies.json                           # [B3] Yêu thú, Ma tu, Boss
│   │   ├── loot_tables.json                       # [B3] Bảng rơi đồ có trọng số
│   │   ├── quests.json                            # [B3] Nhiệm vụ Chính tuyến / Kỳ ngộ
│   │   └── dialogues/
│   │       └── elder_intro.json                   # [B3] Cây hội thoại phân nhánh mẫu
│   ├── balance/
│   │   ├── combat.json                            # [B3] Hệ số sát thương, Hộ giáp, Bạo kích, Hitstop
│   │   ├── cultivation.json                       # [B3] Linh khí cần thiết, Tỷ lệ đột phá, Tâm ma
│   │   ├── economy.json                           # [B3] Tỷ giá Linh thạch, Công thức Luyện đan/Rèn khí
│   │   └── artificial_intelligence.json           # [B3] Token slot công kích, Tầm nhìn, Aggro leash
│   ├── world/
│   │   ├── manifest.json                          # [B3] Danh sách Region & Pack ID (Base vs PAD/ODR)
│   │   ├── regions.json                           # [B3] Grid Cell tọa độ, Scene path, Thời tiết vùng
│   │   └── points_of_interest.json                # [B3] Tọa độ Trận pháp truyền tống, Bí cảnh, NPC
│   └── localization/
│       ├── strings_source.csv                     # [B3] Nguồn chuỗi dịch gốc dùng để sinh/sync .po
│       ├── vi.po                                  # [B3] Bản dịch Tiếng Việt chuẩn Unicode
│       └── en.po                                  # [B3] Bản dịch Tiếng Anh
│
├── assets/                                        # [LAYER 0] 0% Gameplay Script trên Scene/Prefab
│   ├── actors/                                    # Tự trị 1 tầng (Rule 6) — Root Scale bắt buộc (1,1,1)
│   │   ├── hero/
│   │   │   ├── prefab.tscn                        # [B3] Node3D + Mesh + Skeleton3D + SpringBoneSimulator3D
│   │   │   ├── model.glb                          # [B4]
│   │   │   ├── albedo.png                         # [B4]
│   │   │   ├── normal.png                         # [B4]
│   │   │   ├── orm.png                            # [B4]
│   │   │   └── mat.tres                           # [B3] Dùng character.gdshader
│   │   ├── wolf_boss/
│   │   │   ├── prefab.tscn                        # [B3]
│   │   │   ├── model.glb                          # [B4]
│   │   │   └── mat.tres                           # [B3]
│   │   └── elder_npc/
│   │       ├── prefab.tscn                        # [B3]
│   │       ├── model.glb                          # [B4]
│   │       └── mat.tres                           # [B3]
│   ├── shared_libraries/
│   │   └── humanoid_animations/
│   │       ├── locomotion.res                     # [B4] AnimationLibrary dùng chung (gắn lúc assembly)
│   │       ├── combat.res                         # [B4]
│   │       └── skeleton_profile.tres              # [B3] SkeletonProfileHumanoid
│   ├── environment/
│   │   ├── pine_tree/
│   │   │   ├── prefab.tscn                        # [B3]
│   │   │   ├── model.glb                          # [B4]
│   │   │   └── mat.tres                           # [B3] Dùng foliage.gdshader
│   │   ├── ancient_shrine/
│   │   │   ├── prefab.tscn                        # [B3]
│   │   │   ├── model.glb                          # [B4]
│   │   │   └── mat.tres                           # [B3] Dùng world.gdshader
│   │   └── cliff_rock/
│   │       ├── prefab.tscn                        # [B3]
│   │       ├── model.glb                          # [B4]
│   │       └── mat.tres                           # [B3] Dùng world.gdshader
│   ├── shaders/                                   # [B4] 1 Tổ hợp Shader hỗ trợ 3 Renderer
│   │   ├── common.gdshaderinc                     # Global uniforms, NDC/sRGB compat helpers
│   │   ├── illusions.gdshaderinc                  # Fake SSR, Fake Rim, Fake Fog, Dual-Mode helpers
│   │   ├── character.gdshader                     # Hair Anisotropic, Skin Rim, HitFlash, Dissolve
│   │   ├── world.gdshader                         # Triplanar, Stochastic Anti-tiling, Wetness, Origin Offset
│   │   ├── water.gdshader                         # Forward+ SSR / Mobile-Compat Planar-Fresnel Illusion
│   │   ├── foliage.gdshader                       # Wind sway GPU + Translucency
│   │   ├── particle_fx.gdshader                   # Soft particles (Depth compat-safe) + Dissolve + Trail3D
│   │   └── screen_overlay.gdshader                # Distortion, Vignette, Hit Chromatic, Raindrops
│   ├── visual_effects/                            # 0% Script (PoolAdapter ở Layer 1 điều khiển)
│   │   ├── combat/
│   │   │   ├── wind_slash_01.tscn                 # [B3] GPUParticles3D + Trail3D
│   │   │   └── sword_spark_01.tscn                # [B3]
│   │   ├── weather/
│   │   │   └── rain_storm_rig.tscn                # [B3]
│   │   └── warmup_rig.tscn                        # [B3] Rig chứa đủ ShaderMaterial để warmup PSO
│   ├── audio/
│   │   ├── bgm/                                   # [B4] .ogg streaming
│   │   ├── sfx/                                   # [B4] .wav / .ogg mono/spatial
│   │   ├── ambient/                               # [B4]
│   │   └── bus_layout.tres                        # [B3] Master (Limiter -1dB) -> BGM / SFX / UI / Ambient
│   ├── fonts/
│   │   ├── main_vi_en.ttf                         # [B4] Hỗ trợ đầy đủ bảng mã Tiếng Việt
│   │   └── ui_icons.ttf                           # [B4]
│   └── user_interface/
│       ├── main_theme.tres                        # [B3] Godot 4.8 Theme (kèm Theme Sound Items)
│       └── icons_atlas.png                        # [B4]
│
├── foundation/                                    # [LAYER 1] Nền tảng Độc lập
│   ├── app.gd                                     # [B2] Autoload duy nhất — Composition Root & Lifecycle Host
│   ├── interfaces/
│   │   ├── crash_reporter.gd                      # [B2] @abstract
│   │   ├── cloud_storage.gd                       # [B2] @abstract
│   │   ├── store_billing.gd                       # [B2] @abstract
│   │   ├── analytics.gd                           # [B2] @abstract
│   │   ├── poolable.gd                            # [B2] @abstract PoolableAdapter (RefCounted/Node)
│   │   └── resettable.gd                          # [B2] @abstract
│   ├── patterns/
│   │   ├── result.gd                              # [B2] Result<T, ErrCode>
│   │   ├── object_pool.gd                         # [B2] Prewarm, STEAL_OLDEST, Per-frame budget
│   │   ├── event_bus.gd                           # [B2] Typed Pub/Sub + Subscriber baseline leak check
│   │   └── state_machine.gd                       # [B2] Hierarchical FSM base
│   ├── services/
│   │   ├── logger.gd                              # [B2] Ring buffer crash dump + console
│   │   ├── storage_io.gd                          # [B2] Atomic Write-Temp-Rename + Quarantine + Emergency Sync
│   │   ├── data_store.gd                          # [B2] Nạp JSON + Schema check + JsonCoerce
│   │   ├── asset_loader.gd                        # [B2] Async ResourceLoader + LRU Cache giới hạn
│   │   ├── pool_adapter.gd                        # [B2] Điều khiển GPUParticles3D/Trail3D/OmniLight Layer 0
│   │   ├── telemetry_svc.gd                       # [B2] Monitor FPS/RAM/Thermal
│   │   └── stub_impls.gd                          # [B2] Stub an toàn cho Dev/Offline
│   └── utilities/
│       ├── clock.gd                               # [B2] Multi-channel (Sim / Local Hitstop / Unscaled UI)
│       ├── rng.gd                                 # [B2] Deterministic RandomNumberGenerator wrapper
│       ├── math_ext.gd                            # [B2] Spring damp, angle wrap, spatial helpers
│       ├── freeze.gd                              # [B2] Deep-freeze read-only helper (làm sâu cả nested Dict/Array)
│       ├── validation.gd                          # [B2] Runtime invariants
│       └── json_coerce.gd                         # [B2] Ép kiểu an toàn JSON float/Variant -> Static Types
│
├── domain/                                        # [LAYER 2] Logic Nghiệp vụ Thuần
│   ├── kernel/                                    # [LAYER 2K]
│   │   ├── constants/
│   │   │   ├── physics_layers.gd                  # [B2] Khóa cứng 32 Physics Bitmasks
│   │   │   ├── capability_keys.gd                 # [B2] Key hằng số cho CapabilityRegistry
│   │   │   ├── group_names.gd                     # [B2]
│   │   │   └── err_codes.gd                       # [B2]
│   │   ├── definitions/                           # Immutable DTOs sau khi nạp DataStore
│   │   │   ├── combat.gd                          # [B2]
│   │   │   ├── realm.gd                           # [B2]
│   │   │   ├── item.gd                            # [B2]
│   │   │   ├── skill.gd                           # [B2]
│   │   │   ├── status.gd                          # [B2]
│   │   │   ├── enemy.gd                           # [B2]
│   │   │   ├── quest.gd                           # [B2]
│   │   │   ├── economy.gd                         # [B2]
│   │   │   └── region.gd                          # [B2]
│   │   ├── events/
│   │   │   ├── base.gd                            # [B2]
│   │   │   ├── ns.gd                              # [B2] Namespace Constants
│   │   │   ├── hit_landed.gd                      # [B2]
│   │   │   ├── entity_died.gd                     # [B2]
│   │   │   ├── realm_brkthr.gd                    # [B2]
│   │   │   ├── quest_prog.gd                      # [B2]
│   │   │   ├── region_chg.gd                      # [B2]
│   │   │   ├── env_exposure.gd                    # [B2]
│   │   │   ├── item_chg.gd                        # [B2]
│   │   │   └── combat_tgt.gd                      # [B2]
│   │   ├── interfaces/                            # @abstract Capability Components (extends Node/RefCounted)
│   │   │   ├── damage_receiver.gd                 # [B2]
│   │   │   ├── interact_target.gd                 # [B2]
│   │   │   ├── stat_src.gd                        # [B2]
│   │   │   ├── persistent_agent.gd                # [B2]
│   │   │   └── targetable.gd                      # [B2]
│   │   └── value_objects/
│   │       ├── dmg_payload.gd                     # [B2]
│   │       ├── stat_mod.gd                        # [B2]
│   │       ├── world_pos.gd                       # [B2] (CellCoord + local_offset) chống lỗi Origin Shift
│   │       └── cast_req.gd                        # [B2]
│   │
│   └── systems/                                   # [LAYER 2A & 2B]
│       ├── attributes/                            # [2A]
│       │   ├── stats.gd                           # [B2]
│       │   └── mod_stack.gd                       # [B2]
│       ├── locomotion/                            # [2A]
│       │   ├── motor.gd                           # [B2]
│       │   ├── air_ctrl.gd                        # [B2]
│       │   └── mantle.gd                          # [B2]
│       ├── combat/                                # [2A]
│       │   ├── dmg_math.gd                        # [B2] Pure math (testable không cần SceneTree)
│       │   ├── pipeline.gd                        # [B2]
│       │   ├── health.gd                          # [B2]
│       │   ├── resource_pool.gd                   # [B2] Linh lực (Qi) & Thể lực (Stamina)
│       │   ├── hitbox.gd                          # [B2] Dùng *_into() zero-alloc
│       │   ├── hurtbox.gd                         # [B2] Triển khai DamageReceiver component
│       │   ├── skill_runner.gd                    # [B2]
│       │   ├── status_runner.gd                   # [B2]
│       │   ├── proj_runner.gd                     # [B2] Đạn phép pooled (Layer 12-16) + *_into sweep
│       │   ├── area_hazard.gd                     # [B2] Trận pháp / AoE DoT pooled
│       │   ├── tgt_lock.gd                        # [B2] Smart Soft-lock & Hard Lock-on
│       │   └── loadout.gd                         # [B2] Skill Deck, Cooldowns, Combo branch
│       ├── navigation/                            # [2A]
│       │   └── baker.gd                           # [B2]
│       ├── world/                                 # [2A]
│       │   ├── streamer.gd                        # [B2] Stream static region & emit RegionChgEvent
│       │   ├── origin_shift.gd                    # [B2] Origin Shift 6 bước + reset_physics_interpolation
│       │   ├── lod_proxy.gd                       # [B2]
│       │   └── cell_state.gd                      # [B2] Dùng WorldPos
│       │
│       ├── player/                                # [2B]
│       │   ├── ctrl.gd                            # [B2]
│       │   └── states/
│       │       ├── idle.gd                        # [B2]
│       │       ├── move.gd                        # [B2]
│       │       ├── dodge.gd                       # [B2]
│       │       ├── attack.gd                      # [B2]
│       │       ├── cast.gd                        # [B2]
│       │       ├── hurt.gd                        # [B2]
│       │       └── dead.gd                        # [B2]
│       ├── camera/                                # [2B]
│       │   ├── rig.tscn                           # [B3] Logic prefab (Pivot / OffsetRig / Camera3D)
│       │   ├── rig.gd                             # [B2]
│       │   ├── offset_rig.gd                      # [B2] Shake & FOV delta tách biệt Orbit
│       │   ├── anti_clip.gd                       # [B2] 5-ray/sphere *_into() không giật
│       │   ├── occl.gd                            # [B2] Thấu thị / làm mờ vật cản
│       │   ├── shake.gd                           # [B2]
│       │   └── modes/
│       │       ├── first.gd                       # [B2]
│       │       ├── third.gd                       # [B2]
│       │       └── free.gd                        # [B2]
│       ├── artificial_intelligence/               # [2B]
│       │   ├── director.gd                        # [B2] Attack Token System
│       │   ├── percept.gd                         # [B2] Vision/Hearing + *_into() LOS
│       │   ├── ctrl.gd                            # [B2]
│       │   └── states/
│       │       ├── idle.gd                        # [B2]
│       │       ├── patrol.gd                      # [B2]
│       │       ├── chase.gd                       # [B2]
│       │       ├── combat.gd                      # [B2]
│       │       ├── stunned.gd                     # [B2]
│       │       └── dead.gd                        # [B2]
│       ├── cultivation/                           # [2B]
│       │   ├── prog.gd                            # [B2] Tích lũy Linh khí
│       │   └── brkthr.gd                          # [B2] Đột phá Cảnh giới & Tâm ma
│       ├── inventory/                             # [2B]
│       │   ├── storage.gd                         # [B2] Túi Càn Khôn
│       │   └── equip.gd                           # [B2] Trang bị & StatSrc component
│       ├── economy/                               # [2B]
│       │   ├── wallet.gd                          # [B2] Linh thạch / Tiền tệ
│       │   ├── shop.gd                            # [B2] Giao dịch Thương nhân
│       │   └── crafting.gd                        # [B2] Luyện đan / Rèn Pháp bảo
│       ├── quest/                                 # [2B]
│       │   └── tracker.gd                         # [B2]
│       ├── dialogue/                              # [2B]
│       │   └── runner.gd                          # [B2]
│       ├── environment/                           # [2B]
│       │   ├── time_cycle.gd                      # [B2] Chu kỳ Ngày / Đêm
│       │   └── weather_director.gd                # [B2] g_world_wetness, g_wind_dir, Mái hiên
│       ├── audio/                                 # [2B]
│       │   ├── bgm_ctrl.gd                        # [B2]
│       │   └── sfx_ctrl.gd                        # [B2] min_retrigger_ms + spatial pooling
│       ├── visual_effects/                        # [2B]
│       │   ├── spawner.gd                         # [B2] Spatial Coalescing + Per-frame Budget + <=2 Dynamic Lights
│       │   ├── camera_overlay.tscn                # [B3] CanvasLayer dưới UI (đổi tên từ screen_fx)
│       │   ├── camera_overlay.gd                  # [B2]
│       │   └── depth_compositor.gd                # [B2] CompositorEffect cho Forward+/Mobile khi cần 3D Depth
│       └── cinematics/                            # [2B]
│           └── director.gd                        # [B2]
│
├── application/                                   # [LAYER 3] Nhạc trưởng Hệ thống
│   ├── flow.gd                                    # [B2] Boot -> Menu -> Loading -> Gameplay -> Pause -> Teardown
│   ├── input_router.gd                            # [B2] KBM / Gamepad / Touch + Auto-swap Icon Glyphs
│   ├── capabilities/
│   │   ├── probe.gd                               # [B2] Probe đa tầng (kể cả GL Compatibility)
│   │   ├── presets.gd                             # [B2] Áp dụng Tier & cảnh báo nếu override
│   │   └── settings.gd                            # [B2] Lưu/đọc User Settings, Swappy mode, Custom Touch Layout
│   ├── session/
│   │   ├── runner.gd                              # [B2] Vòng đời phiên chơi & Warmup PSO
│   │   ├── assembly.gd                            # [B2] Pure DI Composer + CapabilityRegistry + AnimLibrary mount
│   │   ├── population.gd                          # [B2] Nghe streamer (2A) để spawn/despawn Actor/NPC/Loot (2B)
│   │   └── teardown.gd                            # [B2] Dọn sạch Session chống Leak
│   ├── coordinators/
│   │   ├── loot.gd                                # [B2]
│   │   ├── rewards.gd                             # [B2]
│   │   ├── interact.gd                            # [B2]
│   │   ├── travel.gd                              # [B2] Fast Travel đa Cell + Loading transition
│   │   └── death_respawn.gd                       # [B2] Checkpoint, hồi sinh, reset Aggro/Boss
│   ├── persistence/
│   │   ├── coord.gd                               # [B2] Debounced Pause Auto-Save + Sync Emergency Flush
│   │   ├── bundle.gd                              # [B2] Serialize Save dùng WorldPos + Checksum
│   │   ├── migrator.gd                            # [B2] Nâng cấp schema Save v1 -> vN
│   │   └── recovery.gd                            # [B2] Safe rollback & Quarantine file hỏng
│   ├── live_operations/
│   │   ├── flags.gd                               # [B2] Feature flags từ xa
│   │   ├── patcher.gd                             # [B2] Tải patch .pck + Ed25519 Signature + SHA-256
│   │   ├── pack_mgr.gd                            # [B2] Modular .pck (Android PAD Plugin v2 + iOS ODR + Async Load)
│   │   └── privacy_account.gd                     # [B2] Store Privacy Consent & Xóa tài khoản
│   └── view_models/
│       ├── hud.gd                                 # [B2]
│       ├── inventory.gd                           # [B2]
│       ├── cultivation.gd                         # [B2]
│       ├── quest.gd                               # [B2]
│       ├── dialogue.gd                            # [B2]
│       ├── shop_crafting.gd                       # [B2]
│       ├── world_map.gd                           # [B2]
│       └── settings.gd                            # [B2]
│
├── user_interface/                                # [LAYER 4] CHỈ chạm Layer 3 ViewModels & Layer 0/1
│   ├── common/
│   │   ├── safe_area.gd                           # [B2] Xử lý Notch / Tai thỏ / Dynamic Island
│   │   └── panel_stack.gd                         # [B2] Ngăn xếp đóng/mở Modal Panel
│   ├── screens/
│   │   ├── main_menu/
│   │   │   ├── view.tscn                          # [B3]
│   │   │   └── view.gd                            # [B2]
│   │   ├── settings/
│   │   │   ├── view.tscn                          # [B3]
│   │   │   ├── view.gd                            # [B2]
│   │   │   ├── touch_layout.tscn                  # [B3] Trình kéo-thả tùy chỉnh nút cảm ứng Mobile
│   │   │   └── touch_layout.gd                    # [B2]
│   │   ├── loading/
│   │   │   ├── view.tscn                          # [B3]
│   │   │   └── view.gd                            # [B2]
│   │   └── pause/
│   │       ├── view.tscn                          # [B3]
│   │       └── view.gd                            # [B2]
│   ├── heads_up_display/
│   │   ├── overlay.tscn                           # [B3]
│   │   ├── overlay.gd                             # [B2]
│   │   ├── minimap.tscn                           # [B3]
│   │   ├── minimap.gd                             # [B2]
│   │   ├── boss_bar.tscn                          # [B3]
│   │   ├── boss_bar.gd                            # [B2]
│   │   ├── action_bar.tscn                        # [B3]
│   │   └── action_bar.gd                          # [B2]
│   ├── panels/
│   │   ├── inventory/       (view.tscn, view.gd)  # [B3 / B2]
│   │   ├── cultivation/     (view.tscn, view.gd)  # [B3 / B2]
│   │   ├── quest/           (view.tscn, view.gd)  # [B3 / B2]
│   │   ├── dialogue/        (view.tscn, view.gd)  # [B3 / B2]
│   │   ├── shop_crafting/   (view.tscn, view.gd)  # [B3 / B2]
│   │   └── world_map/       (view.tscn, view.gd)  # [B3 / B2]
│   └── widgets/
│       ├── touch_ctrl.tscn                        # [B3] Godot 4.7+ VirtualJoystick + Custom Layout bind
│       ├── touch_ctrl.gd                          # [B2]
│       ├── item_slot.tscn                         # [B3]
│       ├── item_slot.gd                           # [B2]
│       ├── stat_badge.tscn                        # [B3]
│       ├── stat_badge.gd                          # [B2]
│       ├── interact_prompt.tscn                   # [B3]
│       └── interact_prompt.gd                     # [B2]
│
├── bootstrap/                                     # [LAYER 4] Điểm nhập Engine
│   ├── entry.tscn                                 # [B3] Main Scene trong project.godot
│   └── entry.gd                                   # [B2] Mount App -> Flow -> Dynamic DevOverlay (Debug only)
│
├── tests/                                         # [CÔ LẬP] Tự động xóa khỏi bản Release
│   ├── foundation/
│   │   └── pool_stress.gd                         # [B2]
│   ├── data/
│   │   └── xref.gd                                # [B2]
│   ├── combat/
│   │   └── dmg_math.gd                            # [B2]
│   ├── integration/
│   │   └── rpg_loop.gd                            # [B2]
│   └── benchmarks/
│       ├── combat_stress.gd                       # [B2]
│       ├── memory_soak.gd                         # [B2]
│       └── frame_pacing.gd                        # [B2]
│
└── tools/                                         # [CÔ LẬP] Tự động xóa khỏi bản Release
    ├── data_validator/
    │   └── cli.gd                                 # [B2] Kiểm định 14 JSON Schemas, IDs, XRef, .po Unicode
    ├── developer_overlay/
    │   ├── panel.tscn                             # [B3] Nạp động lúc Debug (FPS, RAM, Hitboxes, Thermal)
    │   └── panel.gd                               # [B2]
    └── release_auditor/
        └── cli.gd                                 # [B2] Kiểm tra .pck/.aab đầu ra (0% tools/tests, 16KB align)
```

---

## PHẦN F — CÁC TỆP CẤU HÌNH GỐC (`[B1]` — TẠO NGAY CÙNG FOLDERS)

### 1. `.gitignore`
```gitignore
# Godot 4.x generated
.godot/
*.translation
export/
builds/
*.apk
*.aab
*.ipa
*.pck
*.zip
*.keystore
*.jks

# OS & Editors
.DS_Store
Thumbs.db
*.swp
*.tmp
.vscode/
.idea/

# Local Secrets & Raw Sources
secrets/
raw_sources/
```

### 2. `.gitattributes`
```gitattributes
* text=auto eol=lf

# Godot text files
*.gd text eol=lf
*.tscn text eol=lf
*.tres text eol=lf
*.gdshader text eol=lf
*.gdshaderinc text eol=lf
*.godot text eol=lf
*.cfg text eol=lf
*.json text eol=lf
*.csv text eol=lf
*.po text eol=lf
*.uid text eol=lf

# Git LFS Binary Assets
*.glb filter=lfs diff=lfs merge=lfs -text
*.png filter=lfs diff=lfs merge=lfs -text
*.webp filter=lfs diff=lfs merge=lfs -text
*.ktx2 filter=lfs diff=lfs merge=lfs -text
*.exr filter=lfs diff=lfs merge=lfs -text
*.hdr filter=lfs diff=lfs merge=lfs -text
*.ogg filter=lfs diff=lfs merge=lfs -text
*.wav filter=lfs diff=lfs merge=lfs -text
*.ttf filter=lfs diff=lfs merge=lfs -text
*.otf filter=lfs diff=lfs merge=lfs -text
*.res filter=lfs diff=lfs merge=lfs -text
```

### 3. `project.godot` (Baseline Chuẩn Godot `4.8-stable`)
> **Lưu ý cho AI:** Sau khi đặt `project.godot` vào dự án, chạy `godot --headless --import` để Godot 4.8 tự sinh cache `.godot/` và `.uid` cho các asset/script mới.

```ini
; Engine configuration file.
; Generated baseline for AOIVERSE (Godot 4.8-stable)

config_version=5

[application]

config/name="AOIVERSE"
run/main_scene="res://bootstrap/entry.tscn"
config/features=PackedStringArray("4.8", "Mobile")

[autoload]

App="*res://foundation/app.gd"

[audio]

buses/default_bus_layout="res://assets/audio/bus_layout.tres"

[debug]

gdscript/warnings/untyped_declaration=2
gdscript/warnings/inferred_declaration=0
gdscript/warnings/unsafe_property_access=2
gdscript/warnings/unsafe_method_access=2
gdscript/warnings/unsafe_cast=2
gdscript/warnings/unsafe_call_argument=2
gdscript/warnings/inference_on_variant=2
gdscript/warnings/return_value_discarded=2
gdscript/warnings/integer_division=2
gdscript/warnings/shadowed_variable=2
gdscript/warnings/static_called_on_instance=2
gdscript/warnings/unused_parameter=2

[display]

window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=0

[internationalization]

locale/translations=PackedStringArray("res://data/localization/vi.po", "res://data/localization/en.po")
locale/fallback="en"

[physics]

3d/physics_engine="Jolt Physics"
common/physics_ticks_per_second=60
common/physics_interpolation=true

[rendering]

renderer/rendering_method="forward_plus"
renderer/rendering_method.mobile="mobile"
textures/vram_compression/import_etc2_astc=true
textures/vram_compression/import_s3tc_bptc=true
scaling_3d/mode=0
anti_aliasing/quality/msaa_3d=0
anti_aliasing/quality/screen_space_aa=1
```

### 4. `export_presets.cfg` (Baseline Bảo mật Release & Android API 36 / 16 KB Aligned)
> **Lưu ý:** Chú ý tuyệt đối `exclude_filter="tools/*,tests/*"` **không chứa dấu cách sau dấu phẩy** để không bị lọt `tests/*` vào bản phát hành. `encrypt_pck` / keystore thực tế điền ở CI environment secrets.

```ini
[preset.0]

name="Android"
platform="Android"
runnable=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*,tests/*"
export_path="builds/android/aoiverse.aab"
encryption_include_filters=""
encryption_exclude_filters=""
encrypt_pck=false
encrypt_directory=false
script_export_mode=2

[preset.0.options]

gradle_build/use_gradle_build=true
gradle_build/export_format=1
gradle_build/min_sdk=24
gradle_build/target_sdk=36
architectures/armeabi-v7a=false
architectures/arm64-v8a=true
architectures/x86=false
architectures/x86_64=false
textures/vram_compression/import_etc2_astc=true
textures/vram_compression/import_s3tc_bptc=false
shader_baker/enabled=true

[preset.1]

name="Windows Desktop"
platform="Windows Desktop"
runnable=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*,tests/*"
export_path="builds/windows/aoiverse.exe"
script_export_mode=2

[preset.1.options]

textures/vram_compression/import_s3tc_bptc=true
textures/vram_compression/import_etc2_astc=false
shader_baker/enabled=true

[preset.2]

name="iOS"
platform="iOS"
runnable=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*,tests/*"
export_path="builds/ios/aoiverse.ipa"
script_export_mode=2

[preset.2.options]

textures/vram_compression/import_etc2_astc=true
textures/vram_compression/import_s3tc_bptc=false
shader_baker/enabled=true
```

---

## PHẦN G — SCRIPT KHỞI TẠO TOÀN BỘ THƯ MỤC DỰ ÁN (CHẠY 1 LẦN)

> **Hướng dẫn:** Chạy 1 trong 2 script bên dưới tại thư mục gốc mong muốn (hoặc bên trong repo trống) để tạo chính xác 100% cây thư mục chuẩn **AOIVERSE v3.1**. Tuyệt đối **KHÔNG** tạo `.gdignore` trong các thư mục thuộc `res://` vì Godot sẽ bỏ qua tài nguyên; dùng `.gitkeep` cho các thư mục trống trong Git.

### Cách 1: PowerShell (Windows)
```powershell
$Root = "aoiverse"
$Dirs = @(
    "configuration/graphics", "configuration/telemetry", "configuration/runtime",
    "data/schemas", "data/registries", "data/catalog/dialogues", "data/balance", "data/world", "data/localization",
    "assets/actors/hero", "assets/actors/wolf_boss", "assets/actors/elder_npc",
    "assets/shared_libraries/humanoid_animations",
    "assets/environment/pine_tree", "assets/environment/ancient_shrine", "assets/environment/cliff_rock",
    "assets/shaders", "assets/visual_effects/combat", "assets/visual_effects/weather",
    "assets/audio/bgm", "assets/audio/sfx", "assets/audio/ambient",
    "assets/fonts", "assets/user_interface",
    "foundation/interfaces", "foundation/patterns", "foundation/services", "foundation/utilities",
    "domain/kernel/constants", "domain/kernel/definitions", "domain/kernel/events",
    "domain/kernel/interfaces", "domain/kernel/value_objects",
    "domain/systems/attributes", "domain/systems/locomotion", "domain/systems/combat",
    "domain/systems/navigation", "domain/systems/world",
    "domain/systems/player/states", "domain/systems/camera/modes",
    "domain/systems/artificial_intelligence/states",
    "domain/systems/cultivation", "domain/systems/inventory", "domain/systems/economy",
    "domain/systems/quest", "domain/systems/dialogue", "domain/systems/environment",
    "domain/systems/audio", "domain/systems/visual_effects", "domain/systems/cinematics",
    "application/capabilities", "application/session", "application/coordinators",
    "application/persistence", "application/live_operations", "application/view_models",
    "user_interface/common",
    "user_interface/screens/main_menu", "user_interface/screens/settings",
    "user_interface/screens/loading", "user_interface/screens/pause",
    "user_interface/heads_up_display",
    "user_interface/panels/inventory", "user_interface/panels/cultivation",
    "user_interface/panels/quest", "user_interface/panels/dialogue",
    "user_interface/panels/shop_crafting", "user_interface/panels/world_map",
    "user_interface/widgets",
    "bootstrap",
    "tests/foundation", "tests/data", "tests/combat", "tests/integration", "tests/benchmarks",
    "tools/data_validator", "tools/developer_overlay", "tools/release_auditor",
    "android/plugins", "builds/android", "builds/windows", "builds/ios"
)

New-Item -ItemType Directory -Force -Path $Root | Out-Null
foreach ($d in $Dirs) {
    $full = Join-Path $Root $d
    New-Item -ItemType Directory -Force -Path $full | Out-Null
    $keep = Join-Path $full ".gitkeep"
    if (-not (Test-Path $keep)) { New-Item -ItemType File -Force -Path $keep | Out-Null }
}
Write-Host "AOIVERSE workspace created successfully ($($Dirs.Count) directories)." -ForegroundColor Green
```

### Cách 2: Bash (macOS / Linux / Git Bash)
```bash
#!/usr/bin/env bash
set -euo pipefail

ROOT="aoiverse"
DIRS=(
  "configuration/graphics" "configuration/telemetry" "configuration/runtime"
  "data/schemas" "data/registries" "data/catalog/dialogues" "data/balance" "data/world" "data/localization"
  "assets/actors/hero" "assets/actors/wolf_boss" "assets/actors/elder_npc"
  "assets/shared_libraries/humanoid_animations"
  "assets/environment/pine_tree" "assets/environment/ancient_shrine" "assets/environment/cliff_rock"
  "assets/shaders" "assets/visual_effects/combat" "assets/visual_effects/weather"
  "assets/audio/bgm" "assets/audio/sfx" "assets/audio/ambient"
  "assets/fonts" "assets/user_interface"
  "foundation/interfaces" "foundation/patterns" "foundation/services" "foundation/utilities"
  "domain/kernel/constants" "domain/kernel/definitions" "domain/kernel/events"
  "domain/kernel/interfaces" "domain/kernel/value_objects"
  "domain/systems/attributes" "domain/systems/locomotion" "domain/systems/combat"
  "domain/systems/navigation" "domain/systems/world"
  "domain/systems/player/states" "domain/systems/camera/modes"
  "domain/systems/artificial_intelligence/states"
  "domain/systems/cultivation" "domain/systems/inventory" "domain/systems/economy"
  "domain/systems/quest" "domain/systems/dialogue" "domain/systems/environment"
  "domain/systems/audio" "domain/systems/visual_effects" "domain/systems/cinematics"
  "application/capabilities" "application/session" "application/coordinators"
  "application/persistence" "application/live_operations" "application/view_models"
  "user_interface/common"
  "user_interface/screens/main_menu" "user_interface/screens/settings"
  "user_interface/screens/loading" "user_interface/screens/pause"
  "user_interface/heads_up_display"
  "user_interface/panels/inventory" "user_interface/panels/cultivation"
  "user_interface/panels/quest" "user_interface/panels/dialogue"
  "user_interface/panels/shop_crafting" "user_interface/panels/world_map"
  "user_interface/widgets"
  "bootstrap"
  "tests/foundation" "tests/data" "tests/combat" "tests/integration" "tests/benchmarks"
  "tools/data_validator" "tools/developer_overlay" "tools/release_auditor"
  "android/plugins" "builds/android" "builds/windows" "builds/ios"
)

mkdir -p "$ROOT"
for d in "${DIRS[@]}"; do
  mkdir -p "$ROOT/$d"
  touch "$ROOT/$d/.gitkeep"
done
echo "AOIVERSE workspace created successfully (${#DIRS[@]} directories)."
```
