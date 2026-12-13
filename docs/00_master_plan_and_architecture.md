# 00. Master Plan, Refactoring Blueprint & Modular Documentation Architecture

**Document ID:** `PLAN-00`  
**Target Engine:** Godot Engine v4.8-Stable (GDScript 2.0 + C++ Servers)  
**Target Renderer:** `gl_compatibility` (OpenGL ES 3.0 / ANGLE — Universal Mobile & Cross-Device)  
**Target Platform:** Android & iOS (100% Pure Offline Singleplayer + Fail-Safe Static CDN Patching)

---

## 1. Phân Tích Tài Liệu Cũ & Lý Do Tái Cấu Trúc Toàn Diện

Tài liệu gốc (`AOI_CONTEXT_73251ebe.md`) được sinh từ mô hình gom gọn 9 tệp (`STD-00`, `TDD-01..04`, `GDD-01..04`) nhắm mục tiêu Godot 4.7.2 và `mobile` renderer (Vulkan/Metal). Việc giữ cấu trúc cũ gây ra 6 vấn đề nghiêm trọng trong vận hành thực tế:

| Hạng Mục | Kiến Trúc Cũ (9 Files / 4.7.2) | Kiến Trúc Mới (30 Files / Godot 4.8-Stable) |
| :--- | :--- | :--- |
| **Renderer** | `mobile` (Vulkan) — lỗi tương thích, treo shader trên GPU Mali/Adreno đời trung & cũ | **`gl_compatibility`** (GLES3 / ANGLE) — tương thích 99.8% thiết bị, không vỡ driver, biên dịch tức thì |
| **Tổ Chức Tài Liệu** | Gom 9 file lớn, nhiều hệ thống chồng chéo (ví dụ Pool nằm chung LevelDB, Culling nằm chung Shader) | **30 tài liệu độc lập** (`1` Master Plan + `4` Standards + `13` Engine + `12` Gameplay) — mỗi hệ thống 1 file `.md` chuyên sâu |
| **Quy Tắc Đặt Tên** | Còn lẫn lộn hậu tố (`_fx`, `WorldState` kiêm streaming, thiếu tách module bảo mật) | **Chuẩn DRY AAA** — tên ngắn gọn theo ngữ cảnh thư mục, 1 trách nhiệm duy nhất, PascalCase chuẩn |
| **C++ Server Usage** | Dùng một phần `PhysicsServer3D` & `RenderingServer` | **100% C++ Server First** — chuẩn hóa cả `Crypto`, `AESContext`, `HMACContext`, `WorkerThreadPool`, `AudioServer`, `TranslationServer`, `NavigationServer3D` |
| **Tối Ưu RAM & CPU** | Khoảng 350–450MB RAM, chưa tách luồng nén/mã hóa đồng nhất cho Config & Cache | **Giảm 30–40% RAM/VRAM** nhờ GLES3 texture streaming, `PackedByteArray` ring buffer, `StringName` interning, zero-allocation tick |
| **Bảo Mật Dữ Liệu** | Chỉ có SHA-256 checksum chống hỏng file (không mã hóa, đọc được trực tiếp bằng hex/var_to_bytes) | **Mã hóa toàn bộ dữ liệu người dùng (`AES-256-CBC/CTR + HMAC-SHA256`)** cho Save, World Delta, Config, Cache & Patch integrity |

---

## 2. Tại Sao Bắt Buộc Dùng `gl_compatibility` Thay Cho `mobile` & `forward_plus`

1. **Loại bỏ `forward_plus`:** Chỉ thiết kế cho Desktop/PC (Vulkan Compute + Clustered Forward+ + RD), tiêu tốn quá nhiều băng thông VRAM và điện năng, hoàn toàn không phù hợp di động.
2. **Loại bỏ `mobile` (Vulkan):** Trên Android thực tế, trình điều khiển Vulkan ở hàng loạt GPU (Mali-G52/G57, Adreno 610/619, PowerVR) thường xuyên gặp lỗi biên dịch Pipeline State Object (PSO), rò rỉ VRAM khi chuyển cảnh, đen màn hình với depth buffer, hoặc giật khung hình không thể kiểm soát.
3. **Chọn `gl_compatibility` trên Godot v4.8-Stable:**
   * Chạy trên nền OpenGL ES 3.0 / ANGLE ổn định lâu đời nhất trên Android và iOS.
   * Thời gian biên dịch shader siêu nhỏ, loại bỏ hoàn toàn hiện tượng khựng game (shader compilation stutter) đặc trưng của Vulkan.
   * Bộ nhớ đệm khung hình (Framebuffer) và ngân sách kết cấu (Texture Memory) nhẹ hơn đáng kể, phù hợp mục tiêu máy 3GB–4GB RAM.
   * **Lưu ý kỹ thuật `gl_compatibility`:** Không dùng Compute Shader, không dùng `RenderingDevice` trực tiếp, không dùng `DEPTH_TEXTURE` kèm MSAA 3D trên tile-based GPU, tuân thủ giới hạn tối đa 16 sampler trên mỗi shader và dùng `CURRENT_RENDERER == RENDERER_COMPATIBILITY` trong GLSL.

---

## 3. Bản Đồ Bộ Tài Liệu 30 Hệ Thống (Cấm Gộp Chung)

### Nhóm 0: Master Plan (`docs/`)
* `00_master_plan_and_architecture.md` — Kế hoạch tổng thể, bảng di trú kiến trúc và đồ thị phụ thuộc.

### Nhóm 1: Standards (`docs/standards/`)
1. `01_godot_48_gl_compatibility_config.md` — Cấu hình `project.godot`, giới hạn phần cứng GLES3 và 10 luật biên dịch GDScript 2.0.
2. `02_dry_naming_and_project_tree.md` — Cây thư mục chuẩn AAA (`res://` & `user://`) và quy chuẩn đặt tên DRY.
3. `03_cpp_server_laws.md` — Luật bắt buộc sử dụng Godot C++ Servers (`RenderingServer`, `PhysicsServer3D`, `AudioServer`, `Crypto`, v.v.).
4. `04_abstract_contracts.md` — 5 Hợp đồng giao tiếp trừu tượng (`SubsystemContract`, `PoolableContract`, `SaveableContract`, `CullableContract`, `EncryptableContract`).

### Nhóm 2: Core Engine (`docs/engine/`) — Tái sử dụng 100%
5. `01_kernel_and_boot_orchestrator.md` — `GameEngine` (không `class_name`), Boot 6 pha, tách nhịp 60Hz Physics / 30–120Hz Render.
6. `02_signal_bus_and_event_contracts.md` — `SignalSubsystem` định tuyến sự kiện zero-allocation.
7. `03_config_and_hardware_presets.md` — `ConfigSubsystem` khảo sát thiết bị tự động và lưu cấu hình mã hóa.
8. `04_platform_lifecycle_and_safe_shutdown.md` — `PlatformSubsystem` xử lý Pause/Resume 0ms, nút Back Android và quy trình tắt an toàn 4 bước.
9. `05_memory_budget_and_dynamic_resolution.md` — `MemorySubsystem`, kiến trúc RAM 2 tầng (< 300MB mục tiêu) & Dynamic Resolution Scaling (DRS).
10. `06_object_pooling_architecture.md` — Kiến trúc bể cấp phát tĩnh chống rác bộ nhớ (Zero-Runtime-Allocation).
11. `07_storage_wal_and_compaction.md` — `WalStorage` & `SaveSubsystem` chuẩn LSM-Tree (SSTable + Backup + WAL + ZSTD đa luồng).
12. `08_security_and_data_encryption.md` — `CryptoKeystore` & `EncryptedWalStorage` (`AES-256` + `HMAC-SHA256`, khóa phần cứng, chống sửa file save).
13. `09_spatial_culling_and_lod.md` — `SpatialCullingSubsystem` lưới 32x32m `O(1)`, Culling 3 tầng & Altitude Culling > 25m.
14. `10_rendering_multimesh_and_shaders.md` — `PsoPrewarmer`, `MultiMeshScatter`, `EnvironmentController`, chuẩn GLES3 cho 3 shader lõi.
15. `11_vfx_and_audio_pools.md` — `VfxPool` (Ring-Buffer) & `AudioPool` (Priority Stealing + `AudioServer` Buses + `AudioStreamPolyphonic`).
16. `12_shader_pack_sandbox.md` — `ShaderPackSubsystem` kiểm duyệt ZIPReader, whitelist 7 slots và cách ly mã độc.
17. `13_live_ops_cdn_and_patching.md` — `LiveOpsSubsystem` cập nhật nóng Fail-Safe qua Cloudflare/GitHub Pages + xác thực SHA-256/HMAC.

### Nhóm 3: Gameplay Systems (`docs/gameplay/`)
18. `01_catalog_and_data_pipeline.md` — `CatalogSubsystem` & `CatalogValidator` (`O(1)` `StringName` table, kiểm tra vòng lặp combo).
19. `02_localization_two_tier.md` — `LocaleSubsystem` 2 tầng (`.po` trong `TranslationServer` C++ & `.bbcode` nạp theo yêu cầu).
20. `03_world_streaming_and_regions.md` — `WorldState` chuyển vùng bất đồng bộ qua `ResourceLoader.load_threaded_request()`.
21. `04_ground_locomotion_and_mobility.md` — `GroundLocomotion` mặt đất không I-frames miễn phí & kỹ năng lướt/lăn cấu hình JSON.
22. `05_modular_gyro_flight.md` — `FlightAbility` gắn rời + Complementary Filter chống trôi con quay hồi chuyển.
23. `06_combat_loop_and_hitbox_queries.md` — `CombatLoop`, `CombatFormulas`, `PhysicsServer3D` direct queries, Input Buffer & Perfect Parry `0.15s`.
24. `07_status_effects_and_species.md` — `StatusEffect` hiển thị kép & bảng quy tắc `SpeciesType` / `LocomotionDomain`.
25. `08_enemy_ai_and_swarm_vat.md` — `EnemyAi` (`NavigationServer3D` 4Hz), `SwarmMultiMesh` (VAT 1 Draw Call), `ActorPool`, `LootDrop`.
26. `09_companions_and_bloodline.md` — `CompanionActor`, `CompanionPool`, `BloodlineTrait` 10 nút & Rubber-Banding Steering (cấm NavMesh).
27. `10_player_progression_and_gear.md` — `PlayerModel` (`SaveableContract`), 8 ô trang bị + Mount slot & bảng chỉ số tổng hợp.
28. `11_mobile_hud_and_touch_controls.md` — `CombatHud`, `TouchPad`, Auto Lock-on định hướng, `FloatingUiPool`, `EmoteWheel`, Safe Area.
29. `12_inventory_lore_and_settings_ui.md` — `InventoryView` 3 tab, `LoreModal`, `SettingsView` 4 tab (GL_Compatibility), `ShaderPackModal`, `DebugProfilerHud`.

---

## 4. Đồ Thị Phụ Thuộc Tầng Kiến Trúc (Dependency Acyclic Graph)

```text
[assets/ + data/schemas/ + data/locales/]
                  │
                  ▼
[source/engine/contracts/]  <── Lớp hợp đồng thuần túy, không phụ thuộc ai
                  │
                  ▼
[source/engine/kernel/]     <── GameEngine, SignalSubsystem, ConfigSubsystem, PlatformSubsystem
     ├── memory/            <── MemorySubsystem (DRS + RAM Monitor)
     ├── security/          <── CryptoKeystore, SecureEnvelope (AES-256 + HMAC-SHA256)
     ├── storage/           <── WalStorage, SaveSubsystem (gọi security/ + WorkerThreadPool)
     ├── spatial/           <── SpatialCullingSubsystem (O(1) Grid + Altitude Culling)
     ├── rendering/         <── PsoPrewarmer, MultiMeshScatter, VfxPool, ShaderPackSubsystem
     └── live_ops/          <── LiveOpsSubsystem (Fail-Safe CDN + Patch Signature)
                  │
                  ▼  (Chỉ giao tiếp qua Contracts & GameEngine.get_subsystem)
[source/gameplay/]
     ├── catalog/           <── CatalogSubsystem, CatalogValidator, LocaleSubsystem
     ├── world/             <── WorldState (Region Streaming)
     ├── movement/          <── GroundLocomotion, FlightAbility
     ├── combat/            <── CombatLoop, CombatFormulas, StatusEffect, ActorPool
     ├── actors/            <── ActionCamera, CombatActor, EnemyAi, SwarmMultiMesh, LootDrop
     ├── companions/        <── CompanionActor, CompanionPool, BloodlineTrait
     ├── progression/       <── PlayerModel
     └── ui/                <── CombatHud, TouchPad, FloatingUiPool, InventoryView, SettingsView...
```
