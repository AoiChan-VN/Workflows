# Standards 02: DRY Naming Conventions & AAA Project Directory Tree

**Document ID:** `STD-02`  
**Engine:** Godot Engine v4.8-Stable  
**Dependencies:** `PLAN-00`, `STD-01`

---

## 1. Quy Tắc Đặt Tên DRY Chuẩn Engine Hiện Đại

Mọi thư mục, tệp `.gd`, `.tscn`, `.tres`, `.gdshader`, `.json` và `class_name` phải tuân thủ nghiêm ngặt quy tắc **DRY (Don't Repeat Yourself)**:

### 1.1. Cấm Lặp Tên Thư Mục Cha
* ĐÚNG: `source/gameplay/movement/flight_ability.gd` (`class_name FlightAbility`)
* SAI: `source/gameplay/movement/movement_flight_ability_controller.gd`
* ĐÚNG: `source/engine/security/crypto_keystore.gd` (`class_name CryptoKeystore`)
* SAI: `source/engine/security/security_crypto_keystore_manager.gd`

### 1.2. Danh Sách Từ Rác Bị Cấm Hoàn Toàn
Tuyệt đối **KHÔNG** sử dụng các từ sau trong tên file hoặc tên class:
* `Manager`, `Controller`, `Helper`, `Handler`, `Utils`, `Misc`, `Common`, `BaseObject`.
* Cấm ghép đôi hậu tố (`CapabilityComponent`, `ProgressionComponent`, `StorageServiceManager`).

### 1.3. Quy Chuẩn Viết Hoa & Tách Từ
* **Tên tệp & thư mục:** `snake_case` toàn bộ (`wal_storage.gd`, `pso_prewarmer.gd`, `gl_compatibility`).
* **Tên lớp (`class_name`):** `PascalCase` chuẩn GDScript 2.0, viết tắt 2–3 chữ cái chỉ viết hoa chữ cái đầu (`PsoPrewarmer`, `VfxPool`, `FloatingUiPool`, `EnemyAi`, `DebugProfilerHud`, `WalStorage`). Cấm viết hoa toàn bộ (`PSOPrewarmer`, `VFXPool`).
* **Biến riêng tư & Hằng số:** Hằng số dùng `UPPER_SNAKE_CASE`; biến/hàm nội bộ bắt đầu bằng dấu gạch dưới `_camel_snake` (`_active_budget`, `_compute_hmac()`).

### 1.4. Bảng Hậu Tố Kiến Trúc Chuẩn Hóa

| Hậu Tố | Ý Nghĩa Kiến Trúc | Thư Mục Đặt Tệp | Ví Dụ Chuẩn |
| :--- | :--- | :--- | :--- |
| `*Contract` | Lớp trừu tượng giao tiếp giữa Engine & Gameplay | `source/engine/contracts/` | `SubsystemContract`, `PoolableContract`, `EncryptableContract` |
| `*Subsystem` | Dịch vụ lõi đăng ký vào `GameEngine` | `source/engine/*/` & `catalog/` | `SignalSubsystem`, `SaveSubsystem`, `SecuritySubsystem` |
| `*Pool` | Bể cấp phát tĩnh không rác bộ nhớ | `kernel/`, `rendering/`, `combat/`, `companions/`, `ui/` | `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool` |
| `*Ability` / `*Trait` | Thành phần hành vi cắm-và-chạy (Modular) | `movement/`, `companions/` | `FlightAbility`, `BloodlineTrait` |
| `*Model` / `*State` | Trạng thái thuần túy hoặc dữ liệu lưu trữ | `progression/`, `world/` | `PlayerModel`, `WorldState` |
| `*View` / `*Hud` / `*Modal` | Màn hình, HUD hoặc hộp thoại UI | `source/gameplay/ui/` | `BootView`, `CombatHud`, `SettingsView`, `LoreModal` |
| `*Scatter` / `*Prewarmer` | Tác vụ xử lý đồ họa/không gian chuyên biệt | `source/engine/rendering/` | `MultiMeshScatter`, `PsoPrewarmer` |

---

## 2. Cấu Trúc Thư Mục Mã Nguồn Chuẩn (`res://`)

```text
res://
├── project.godot                                [Duy nhất 1 Autoload: GameEngine + gl_compatibility]
├── export_presets.cfg                           [Cấu hình export Android AAB arm64-v8a & iOS]
├── default_bus_layout.tres                      [AudioServer Buses: Master -> BGM, SFX, Voice, UI]
│
├── docs/                                        [34 tài liệu kỹ thuật phân tách theo từng hệ thống]
│   ├── 00_master_plan_and_architecture.md
│   ├── standards/                               [01..06: Config, DRY Tree, C++ Servers, Contracts, Schemas, Assets]
│   ├── engine/                                  [01..15: Kernel, Memory, Storage, Security, Culling, Shaders, LiveOps, Export, QA]
│   └── gameplay/                                [01..12: Catalog, Locale, World, Movement, Combat, AI, Companion, UI]
│
├── tests/                                       [Headless CI unit tests: Security, WAL, Culling & Pools]
│
├── assets/                                      [100% Tài nguyên nghệ thuật - tách rời hoàn toàn mã nguồn]
│   ├── characters/
│   ├── environments/
│   ├── vegetation/
│   ├── items/
│   ├── liquids/
│   ├── vfx/
│   ├── shaders/                                 [toon_mobile.gdshader, vegetation_wind.gdshader, stylized_water.gdshader]
│   ├── audio/
│   └── fonts/
│
├── data/                                        [100% Dữ liệu tĩnh & Bản địa hóa]
│   ├── schemas/                                 [items.json, skills.json, species.json, actors.json, mounts.json, companions.json, status_effects.json, live_ops.json]
│   └── locales/                                 [vi/, en/ -> strings/*.po & lore/**/*.bbcode]
│
└── source/                                      [Mã nguồn phân tách 2 tầng: Engine Core vs Gameplay]
    ├── main.tscn
    ├── main.gd                                  [class_name MainBoot - Điều phối khởi động 6 pha]
    │
    ├── engine/                                  [TẦNG 1: CORE ENGINE TÁI SỬ DỤNG 100%]
    │   ├── contracts/
    │   │   ├── subsystem_contract.gd            (class_name SubsystemContract)
    │   │   ├── poolable_contract.gd             (class_name PoolableContract)
    │   │   ├── saveable_contract.gd             (class_name SaveableContract)
    │   │   ├── cullable_contract.gd             (class_name CullableContract)
    │   │   └── encryptable_contract.gd          (class_name EncryptableContract)
    │   ├── kernel/
    │   │   ├── game_engine.gd                   (Autoload duy nhất - CẤM class_name)
    │   │   ├── signal_subsystem.gd              (class_name SignalSubsystem)
    │   │   ├── config_subsystem.gd              (class_name ConfigSubsystem)
    │   │   ├── platform_subsystem.gd            (class_name PlatformSubsystem)
    │   │   └── audio_pool.gd                    (class_name AudioPool)
    │   ├── memory/
    │   │   └── memory_subsystem.gd              (class_name MemorySubsystem)
    │   ├── security/
    │   │   ├── crypto_keystore.gd               (class_name CryptoKeystore)
    │   │   ├── secure_envelope.gd               (class_name SecureEnvelope)
    │   │   └── security_subsystem.gd            (class_name SecuritySubsystem)
    │   ├── storage/
    │   │   ├── wal_storage.gd                   (class_name WalStorage)
    │   │   └── save_subsystem.gd                (class_name SaveSubsystem)
    │   ├── live_ops/
    │   │   └── live_ops_subsystem.gd            (class_name LiveOpsSubsystem)
    │   ├── rendering/
    │   │   ├── pso_prewarmer.gd                 (class_name PsoPrewarmer)
    │   │   ├── vfx_pool.gd                      (class_name VfxPool)
    │   │   ├── environment_fx.gd                (class_name EnvironmentFx)
    │   │   ├── multimesh_scatter.gd             (class_name MultiMeshScatter)
    │   │   └── shader_pack_subsystem.gd         (class_name ShaderPackSubsystem)
    │   └── spatial/
    │       └── spatial_culling_subsystem.gd     (class_name SpatialCullingSubsystem)
    │
    └── gameplay/                                [TẦNG 2: GAMEPLAY ACTION-RPG]
        ├── catalog/
        │   ├── catalog_subsystem.gd             (class_name CatalogSubsystem)
        │   ├── catalog_validator.gd             (class_name CatalogValidator)
        │   └── locale_subsystem.gd              (class_name LocaleSubsystem)
        ├── world/
        │   ├── world_state.gd                   (class_name WorldState)
        │   └── valley_region.tscn
        ├── movement/
        │   ├── ground_locomotion.gd             (class_name GroundLocomotion)
        │   └── flight_ability.gd                (class_name FlightAbility)
        ├── combat/
        │   ├── combat_loop.gd                   (class_name CombatLoop)
        │   ├── combat_formulas.gd               (class_name CombatFormulas)
        │   ├── status_effect.gd                 (class_name StatusEffect)
        │   └── actor_pool.gd                    (class_name ActorPool)
        ├── actors/
        │   ├── action_camera.gd                 (class_name ActionCamera)
        │   ├── combat_actor.gd                  (class_name CombatActor)
        │   ├── enemy_ai.gd                      (class_name EnemyAi)
        │   ├── swarm_multimesh.gd             (class_name SwarmMultiMesh)
        │   └── loot_drop.gd                     (class_name LootDrop)
        ├── companions/
        │   ├── companion_actor.gd               (class_name CompanionActor)
        │   ├── companion_pool.gd                (class_name CompanionPool)
        │   └── bloodline_trait.gd               (class_name BloodlineTrait)
        ├── progression/
        │   └── player_model.gd                  (class_name PlayerModel)
        └── ui/
            ├── boot_view.tscn/.gd               (class_name BootView)
            ├── shutdown_view.tscn/.gd           (class_name ShutdownView)
            ├── combat_hud.tscn/.gd              (class_name CombatHud)
            ├── touch_pad.gd                     (class_name TouchPad)
            ├── floating_ui_pool.gd              (class_name FloatingUiPool)
            ├── emote_wheel.tscn/.gd             (class_name EmoteWheel)
            ├── inventory_view.tscn/.gd          (class_name InventoryView)
            ├── lore_modal.tscn/.gd              (class_name LoreModal)
            ├── settings_view.tscn/.gd           (class_name SettingsView)
            ├── shader_pack_modal.tscn/.gd       (class_name ShaderPackModal)
            └── debug_profiler_hud.tscn/.gd      (class_name DebugProfilerHud)
```

---

## 3. Quy Hoạch Thư Mục Dữ Liệu Thiết Bị (`user://`)

Mọi tệp ghi xuống bộ nhớ thiết bị bắt buộc được mã hóa (trừ gói `.pck` đã kiểm tra SHA-256) và phân loại vào đúng 6 thư mục:

```text
user://
├── keystore/                                    [Khóa & Salt dẫn xuất theo thiết bị - Quyền OS riêng tư]
│   ├── device_seal.bin                          (Salt ngẫu nhiên 256-bit CSPRNG)
│   └── install_token.bin                        (CSPRNG fallback khi OS.get_unique_id() rỗng)
├── saves/                                       [Tiến trình người chơi - Mã hóa AES-256 + HMAC-SHA256 + ZSTD]
│   ├── slots_index.enc
│   └── slot_0/
│       ├── profile.sst.enc                      (SSTable chính đã nén ZSTD + bọc SecureEnvelope)
│       ├── profile_backup.sst.enc               (Bản dự phòng an toàn liền trước)
│       ├── world_delta.sst.enc                  (Trạng thái rương/Boss/cổng đã mã hóa)
│       ├── world_delta_backup.sst.enc
│       ├── active.wal.enc                       (Mỗi record WAL đều có IV riêng + HMAC-SHA256)
│       └── world_active.wal.enc
├── config/
│   └── preferences.enc                          (Cấu hình người dùng bọc SecureEnvelope chống sửa trái phép)
├── patches/
│   ├── manifest.enc                             (Bọc SecureEnvelope: patch_version + patch_sha256)
│   └── active_patch.pck
├── shader_packs/
│   └── active_pack.enc
└── cache/
    └── web_banners.enc                          (Có thể xóa an toàn từ SettingsView)
```
