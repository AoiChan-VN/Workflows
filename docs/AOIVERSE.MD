# TÀI LIỆU 0: `AGENTS.md` *(Đặt tại thư mục gốc dự án — Bắt buộc mọi AI đọc đầu tiên)*

# AGENTS.md — HIẾN PHÁP KỸ THUẬT & QUY TẮC BẮT BUỘC CỦA DỰ ÁN

## 1. Bối cảnh & Mục tiêu Dự án
- **Thể loại:** 3D Action RPG Thế giới mở (Action Combat + Hệ thống Tu luyện / Cảnh giới + Túi đồ + Nhiệm vụ + Streaming World).
- **Engine:** Godot 4.8-stable (GDScript strict typing), Jolt Physics 3D, Renderer: Mobile (Forward+ trên PC cao, Compatibility fallback cho máy yếu).
- **Nền tảng mục tiêu:** Android (API 36, tối ưu máy RAM 3–4 GB), iOS, Windows/Linux.
- **Triết lý kiến trúc:** Modular Monolith + 100% Data-Driven + Composition over Inheritance + Zero-Spaghetti Dependency Graph.

## 2. Mười Điều Răn Tuyệt Đối (Vi phạm = Từ chối Code / Refactor Ngay)
1. **Duy nhất 1 Autoload:** Chỉ có `App` (`res://core/app.gd`). CẤM tạo thêm Autoload cho Audio, Save, Inventory, Player, UI hay EventBus. Mọi phụ thuộc phải được truyền tường minh qua `setup(...)` (Explicit Dependency Injection).
2. **Phụ thuộc 1 chiều (Strict Layering):**
   - `Layer 0 (configs/, data/, assets/)` ← Không phụ thuộc ai.
   - `Layer 1 (core/)` ← Chỉ đọc `configs/` & `data/`. CẤM tuyệt đối biết tới `modules/`, `application/`, `ui/`.
   - `Layer 2 (modules/)` ← Chỉ phụ thuộc `core/`. **CẤM TUYỆT ĐỐI hai module anh em import hoặc gọi trực tiếp nhau** (ví dụ `combat` CẤM gọi `inventory` hay `quest`).
   - `Layer 3 (application/)` ← Điều phối `modules/` & `core/`. Không biết chi tiết Node UI.
   - `Layer 4 (ui/, bootstrap/)` ← Chỉ hiển thị và gửi lệnh tới `application/`. CẤM giữ logic gameplay hoặc tự ý sửa state domain.
3. **Cấm Magic Numbers & Hardcode Cân bằng:** Mọi thông số gameplay (HP, tốc độ, sát thương, tỉ lệ crit, XP cảnh giới, cooldown, AI aggro, drop rate) PHẢI nằm trong `data/balance/` hoặc `data/definitions/`. Sửa cân bằng game không bao giờ được phép sửa `.gd`.
4. **Cấm Hardcode Đường dẫn Asset trong Logic:** Code gameplay (`modules/`) KHÔNG BAO GIỜ chứa chuỗi `"res://assets/..."` hay `preload()` model/âm thanh/VFX trực tiếp. Dữ liệu chỉ dùng `asset_id` (`vfx_id`, `sfx_id`, `prefab_id`) và phân giải qua `AssetResolver` đọc từ `data/registries/`.
5. **WorldSession không giữ Domain Logic:** `WorldSession` chỉ điều phối vòng đời session và danh sách `PersistentObject`. Từng module tự sở hữu state và validate snapshot của chính mình.
6. **Plain-Data Invariant:** Dữ liệu Save/Data JSON chỉ chứa kiểu nguyên thủy (`Dictionary`, `Array`, `String`, `int`, `float`, `bool`, `null`). CẤM lưu `Object`, `Node`, `Vector3`, `Callable` trực tiếp vào cấu trúc tuần tự hóa.
7. **Component Composition & DRY:** Cấm cây kế thừa sâu quá 2 tầng cho nhân vật/quái. Dùng Component (`StatBlock`, `HealthComponent`, `HitboxComponent`, `HurtboxComponent`) và `StateMachine` / `ObjectPool` dùng chung tại `core/framework/`.
8. **Error Handling chuẩn `Result`:** Mọi thao tác I/O, Parse Data, Save/Load, Permission, Asset Resolve có thể lỗi PHẢI trả về `Result` (`ok`, `error_code`, `message`, `data`) — CẤM nuốt lỗi âm thầm bằng `return null`.
9. **Chữ thường 100% cho File & Thư mục:** Mọi tên folder và file trong repo dùng `snake_case` viết thường (trừ tài liệu Markdown chuẩn như `README.md`, `AGENTS.md`) để chống lỗi case-sensitive trên Android/iOS/Linux.
10. **Tách biệt Runtime & Non-Runtime:** Các thư mục `_raw_art/`, `docs/`, `builds/` BẮT BUỘC có file `.gdignore`. Công cụ QA/Cheat chỉ nằm ở `tools/dev_overlay/` và tự vô hiệu hoàn toàn trong Release build.

## 3. Quy trình Làm việc Bắt buộc cho Mọi AI / Developer
1. Đọc tài liệu liên quan trong `docs/` trước khi thiết kế hoặc tạo file mới.
2. Kiểm tra `docs/02_PROJECT_STRUCTURE.md` xem file định tạo thuộc tầng nào, có vi phạm luật import không.
3. Tạo/cập nhật Schema & Data mẫu trước khi viết code đọc nó.
4. Viết Static Typing (`var x: float`, `-> Result`) cho 100% hàm và biến.
5. Cập nhật hoặc bổ sung bài test trong `tests/` cho mọi tính năng mới và chạy toàn bộ suite đạt PASS trước khi bàn giao.

---

# TÀI LIỆU 1: `docs/01_ARCHITECTURE_AND_RULES.md`

# 01. KIẾN TRÚC TỔNG THỂ & QUY CHUẨN KỸ THUẬT (ARCHITECTURE & CODING STANDARDS)

## 1. Sơ đồ Phân tầng (5-Layer Strict Architecture)

```text
+-----------------------------------------------------------------------------+
| LAYER 4: PRESENTATION & SHELL                                               |
|   bootstrap/ (Khởi động)   |   ui/ (Screens, HUD, Panels, Common Widgets)   |
|   Trách nhiệm: Bắt Input, hiển thị ViewModel, gọi Command tới Application.  |
+--------------------------------------+--------------------------------------+
                                       | (Gọi Command / Subscribe Signal)
                                       v
+-----------------------------------------------------------------------------+
| LAYER 3: APPLICATION ORCHESTRATION                                          |
|   application/game_flow.gd       |   application/world_session/             |
|   application/coordinators/      |   application/persistence/               |
|   application/event_bus/ (GameplayEventBus - Typed Domain Events)           |
|   Trách nhiệm: Điều phối Use-Case, kết nối đa module, Save/Load Pipeline.   |
+--------------------------------------+--------------------------------------+
                                       | (Điều phối qua Contract & Event)
        +------------------------------+------------------------------+
        v                              v                              v
+------------------+         +------------------+         +-------------------+
| LAYER 2: MODULES |         | LAYER 2: MODULES |         | LAYER 2: MODULES  |
| (Simulation)     |         | (Simulation)     |         | (Presentation FX) |
| stats, combat,   |         | cultivation,     |         | audio, vfx,       |
| player, ai, world|         | inventory, quest |         | camera_rig        |
+--------+---------+         +--------+---------+         +---------+---------+
         |                            |                             |
         +----------------------------+-----------------------------+
                                      | (Chỉ dùng Core & Contracts)
                                      v
+-----------------------------------------------------------------------------+
| LAYER 1: CORE ENGINE FOUNDATION                                             |
|   core/app.gd (1 Autoload duy nhất)                                         |
|   core/framework/ (Result, StateMachine, ObjectPool)                        |
|   core/contracts/ (PersistentObject, DomainEvent, DamagePayload, StatsPort) |
|   core/services/  (Logger, DataStore, AssetResolver, SaveIO, Settings, OS)  |
+--------------------------------------+--------------------------------------+
                                       |
                                       v
+-----------------------------------------------------------------------------+
| LAYER 0: PURE DATA & ASSETS (Zero Gameplay Code)                            |
|   configs/ (Kỹ thuật/Platform) | data/ (Balance, Definitions, Registries)   |
|   assets/  (Art, Audio, Shaders đã chuẩn hóa import)                        |
+-----------------------------------------------------------------------------+
```

## 2. Cơ chế Giao tiếp Liên Module (Chống Mạng Nhện)
Khi một hành động cần nhiều hệ thống phối hợp (ví dụ: *Player đánh chết Boss → Trừ máu → Rơi đồ → Cộng tiến độ nhiệm vụ → Phát âm thanh & VFX*):
- **SAI (Cấm):** `Enemy` gọi `QuestManager.update()`, rồi gọi `Inventory.add()`, rồi gọi `Audio.play()`.
- **ĐÚNG (Chuẩn):**
  1. `Combat` xử lý sát thương thông qua `DamagePipeline` & `HurtboxComponent` (chỉ biết contract `HealthComponent`).
  2. Khi máu ≤ 0, `Combat` phát `EntityDefeatedEvent` lên `GameplayEventBus` (thuộc `application/`).
  3. `LootCoordinator` lắng nghe `EntityDefeatedEvent` → đọc `loot_tables.json` → gọi `InventoryModule.grant_items()`.
  4. `QuestModule` lắng nghe `EntityDefeatedEvent` → tự kiểm tra mục tiêu nhiệm vụ.
  5. `AudioModule` & `VfxModule` lắng nghe `HitLandedEvent` / `EntityDefeatedEvent` → tra cứu `sfx_id` / `vfx_id` qua `AssetResolver` và lấy instance từ `ObjectPool` để phát.

## 3. Quy chuẩn Đặt tên (Strict Naming Convention)

| Loại phần tử | Định dạng bắt buộc | Ví dụ hợp lệ | Ví dụ bị từ chối |
|---|---|---|---|
| **Thư mục & File** | `snake_case` chữ thường | `damage_pipeline.gd`, `boss_arena.tscn` | `DamagePipeline.gd`, `BossArena.tscn` |
| **Class (`class_name`)** | `PascalCase` khớp nghĩa tên file | `class_name DamagePipeline` | `class_name damage_pipeline` |
| **Hằng số & Enum Key** | `SCREAMING_SNAKE_CASE` | `const MAX_BACKUP_COUNT := 3` | `const maxBackupCount := 3` |
| **Biến / Hàm Public** | `snake_case` | `func apply_damage(payload: DamagePayload)` | `func ApplyDamage(...)` |
| **Biến / Hàm Private** | `_snake_case` (tiền tố `_`) | `var _cached_stats: Dictionary` | `var cached_stats` (nếu dùng nội bộ) |
| **Signal** | `snake_case` thì quá khứ | `signal health_depleted(source_id: String)` | `signal onDeath` |
| **Data ID (JSON/Save)** | Regex `^[a-z][a-z0-9_]*$` | `"kiem_khi_tram"`, `"luyen_khi_1"` | `"KiemKhi-1"`, `"Kiếm Khí"` |

## 4. Quy tắc Code Sạch & Hiệu năng Mobile (3–4 GB RAM Budget)
1. **Strict GDScript Typing:** Bật cảnh báo `UNTYPED_DECLARATION` & `INFERRED_DECLARATION` mức error trong `project.godot`. Cấm dùng biến `Variant` trừ khi xử lý JSON động có kiểm tra kiểu tường minh.
2. **Zero Per-Frame Allocation:** Trong `_process()` và `_physics_process()`, CẤM khởi tạo `Dictionary`, `Array`, `Node` mới, CẤM gọi `load()` đồng bộ, CẤM nối chuỗi string lớn để log.
3. **Pooling Bắt buộc:** Toàn bộ Projectile, VFX, Floating Damage Text, Sound Player, Enemy lặp lại phải đi qua `ObjectPool` (`core/framework/object_pool.gd`).
4. **Hạn chế kế thừa, ưu tiên Composition:** Không viết class kế thừa sâu quá 2 cấp. Mọi thực thể trong thế giới là `Node3D`/`CharacterBody3D` lắp ghép từ các component độc lập.
5. **Thân thiện với đa luồng & I/O:** Tuyệt đối không thực hiện file I/O trực tiếp trên main thread trong lúc đang chiến đấu; mọi Save phải gom cụm qua `SaveCoordinator` (debounce + single-writer lock).
```

---

# TÀI LIỆU 2: `docs/02_PROJECT_STRUCTURE.md`

# 02. CẤU TRÚC THƯ MỤC CHUẨN PRODUCTION-READY (MASTER TREE & OWNERSHIP)

## 1. Cây Thư Mục Toàn Dự Án

```text
aoiverse/
├── .gitattributes                         # Git LFS cho toàn bộ binary assets
├── .gitignore                             # Loại trừ .godot/, builds/, *.tmp, *.log
├── AGENTS.md                              # Hiến pháp bắt buộc cho mọi AI/Dev
├── project.godot                          # 1 Autoload duy nhất: App; Main: res://bootstrap/boot.tscn
├── export_presets.cfg                     # Android (API 36), iOS, Windows, Linux
│
├── _raw_art/                              # [NON-RUNTIME] .blend, .psd, .kra, file gốc chưa nén
│   └── .gdignore                          # Godot bỏ qua hoàn toàn khi import/export
│
├── docs/                                  # [NON-RUNTIME] Toàn bộ tài liệu kiến trúc & GDD
│   ├── .gdignore
│   ├── 01_ARCHITECTURE_AND_RULES.md
│   ├── 02_PROJECT_STRUCTURE.md
│   ├── 03_DATA_DRIVEN_AND_BALANCING.md
│   ├── 04_ART_AND_ASSET_PIPELINE.md
│   ├── 05_CORE_CONTRACTS_AND_SAVE_SPEC.md
│   ├── 06_ROADMAP_AND_ACCEPTANCE_GATES.md
│   └── balance_sheets/                    # Bảng Excel/CSV gốc của Designer trước khi xuất JSON
│
├── builds/                                # [NON-RUNTIME] Sản phẩm đóng gói (.aab, .ipa, .exe)
│   └── .gdignore
│
├── configs/                               # [LAYER 0] Cấu hình kỹ thuật & nền tảng
│   ├── rendering/
│   │   └── quality_tiers.json             # Low (3-4GB RAM) / Medium / High
│   ├── input/
│   │   └── default_bindings.json
│   └── telemetry/
│       └── feature_flags.json             # Cờ bật/tắt debug/telemetry theo môi trường
│
├── data/                                  # [LAYER 0] 100% Dữ liệu & Cân bằng (ZERO .gd, ZERO .tscn)
│   ├── master_manifest.json               # Mục lục nạp dữ liệu + thứ tự + đường dẫn schema
│   ├── schemas/                           # Luật kiểm tra cấu trúc JSON ngay khi Boot
│   ├── registries/                        # Ánh xạ ID -> đường dẫn Asset/Prefab thật
│   │   ├── prefab_registry.json
│   │   ├── vfx_registry.json
│   │   ├── sfx_registry.json
│   │   └── icon_registry.json
│   ├── balance/                           # [NƠI CÂN BẰNG GAME] Đổi chỉ số không sửa code
│   │   ├── combat_constants.json
│   │   ├── cultivation_curves.json
│   │   ├── economy_tuning.json
│   │   └── ai_director_tuning.json
│   ├── definitions/                       # Từ điển thực thể & nội dung game
│   │   ├── player_archetypes.json
│   │   ├── realms.json
│   │   ├── skills.json
│   │   ├── status_effects.json
│   │   ├── enemies.json
│   │   ├── items.json
│   │   ├── loot_tables.json
│   │   ├── quests.json
│   │   └── dialogues/
│   ├── world/
│   │   ├── world_manifest.json
│   │   ├── regions.json
│   │   └── points_of_interest.json
│   └── localization/
│       └── strings_vi_en.csv
│
├── assets/                                # [LAYER 0] Tài nguyên đã tối ưu cho Godot (ZERO logic gameplay)
│   ├── materials/                         # Base shaders & shared materials (DRY)
│   ├── characters/
│   ├── environment/
│   ├── vfx/
│   ├── audio/
│   │   ├── bgm/
│   │   └── sfx/
│   └── ui/
│
├── core/                                  # [LAYER 1] Engine Foundation
│   ├── app.gd                             # [DUY NHẤT AUTOLOAD]
│   ├── framework/
│   │   ├── result.gd
│   │   ├── state_machine.gd
│   │   └── object_pool.gd
│   ├── contracts/
│   │   ├── persistent_object.gd
│   │   ├── domain_event.gd
│   │   ├── damage_payload.gd
│   │   └── stats_provider.gd
│   ├── services/
│   │   ├── logger.gd
│   │   ├── data_store.gd
│   │   ├── asset_resolver.gd
│   │   ├── settings_store.gd
│   │   ├── save_io.gd
│   │   ├── app_lifecycle.gd
│   │   └── platform_permissions.gd
│   └── utilities/
│       ├── validation.gd
│       ├── safe_area_helper.gd
│       └── deterministic_rng.gd
│
├── modules/                               # [LAYER 2] Các Domain Độc Lập (Cấm import chéo nhau)
│   ├── stats/                             # StatBlock & Modifier stack dùng chung (Player/Quái/Buff)
│   ├── combat/                            # DamagePipeline, Hitbox, Hurtbox, SkillRunner
│   ├── player/                            # Actor, FSM states, Input buffer, Camera rig
│   ├── ai/                                # AI Director (Token limit mobile), Perception, Enemy FSM
│   ├── world/                             # Cell coordinate, Region streaming, LOD/Proxy
│   ├── cultivation/                       # Cảnh giới, tu vi, đột phá
│   ├── inventory/                         # Túi đồ, trang bị, stack
│   ├── quest/                             # Nhiệm vụ dựa trên Domain Event
│   ├── audio/                             # Pool & Mixer controller
│   └── vfx/                               # Pool & Spawn hiệu ứng
│
├── application/                           # [LAYER 3] Điều phối Use-Case & Session
│   ├── game_flow.gd
│   ├── event_bus/
│   │   ├── gameplay_event_bus.gd
│   │   └── events/                        # Các DomainEvent con định nghĩa rõ trường dữ liệu
│   ├── world_session/
│   │   ├── world_session.gd               # Chỉ quản lý lifecycle & PersistentObject registry
│   │   └── module_registry.gd
│   ├── coordinators/
│   │   ├── save_coordinator.gd
│   │   ├── loot_coordinator.gd
│   │   └── interaction_coordinator.gd
│   └── persistence/
│       ├── save_schema.gd                 # Kiểm tra Envelope, Manifest, Hashes, Plain-Data
│       ├── save_migrator.gd
│       └── save_recovery.gd
│
├── ui/                                    # [LAYER 4] Giao diện người dùng
│   ├── theme/                             # Theme, StyleBox dùng chung (DRY)
│   ├── common/                            # ModalDialog, StatBar, ItemSlot, VirtualJoystick
│   ├── screens/                           # main_menu/, settings_menu/, loading_screen/, pause_menu/
│   ├── hud/                               # gameplay_hud/
│   └── panels/                            # inventory_panel/, cultivation_panel/, quest_panel/
│
├── bootstrap/                             # [LAYER 4] Vỏ khởi động tối giản
│   ├── boot.tscn
│   └── boot.gd
│
├── tools/                                 # [STUDIO TOOLS] Tự vô hiệu khi export Release
│   ├── dev_overlay/                       # Cheat spawn, Test hỏng save, FPS/Memory overlay
│   └── data_validator_cli/                # Script CLI kiểm tra 100% JSON & Registry integrity
│
└── tests/                                 # [VERIFICATION] Automated Test Suites theo từng Phase
    ├── test_runner.gd
    ├── p1_core_suite.gd
    ├── p2_persistence_data_suite.gd
    └── ...
```

## 2. Ma trận Quyền hạn & Luật Phụ thuộc Theo Thư mục

| Thư mục | Loại file được phép | Được phép phụ thuộc | CẤM tuyệt đối |
|---|---|---|---|
| `data/`, `configs/` | `.json`, `.csv`, `.po` | Không | Chứa `.gd`, `.tscn`, `.tres` |
| `assets/` | `.glb`, `.png`, `.ogg`, `.wav`, `.gdshader`, `.tres`, `.tscn` (thuần VFX) | `assets/materials/` | Chứa logic gameplay `.gd` |
| `core/` | `.gd` | `configs/`, `data/` | Tham chiếu `modules/`, `application/`, `ui/`, `bootstrap/` |
| `modules/<tên>/` | `.gd`, `.tscn` (prefab nội bộ module) | `core/`, `data/` (qua `DataStore`) | Import/tham chiếu `modules/<khác>/`, `application/`, `ui/` |
| `application/` | `.gd` | `core/`, `modules/` | Chứa code tạo/render Node UI trực tiếp |
| `ui/` | `.tscn`, `.gd` (View/Presenter) | `core/`, `application/`, `assets/ui/` | Gọi thẳng `SaveIO`, tự tính sát thương, sửa trực tiếp state của `modules/` |
| `tools/` | `.gd`, `.tscn` | Mọi tầng (chỉ dùng dev) | Xuất hiện trong đường dẫn chạy chính thức của người chơi ở bản Release |
```

---

# TÀI LIỆU 3: `docs/03_DATA_DRIVEN_AND_BALANCING.md`

# 03. KIẾN TRÚC 100% DATA-DRIVEN & CÂN BẰNG GAME KHÔNG ĐỤNG CODE

## 1. Nguyên tắc Cốt lõi: Tách 3 Lớp Dữ liệu
Để Game Designer có thể cân bằng hàng trăm chiêu thức, quái vật, trang bị và đường cong tu luyện mà không cần lập trình viên động vào `.gd`, toàn bộ `data/` được chia làm 3 loại rõ ràng:

1. **`data/balance/` (Các hằng số & đường cong cân bằng):** Chứa công thức, hệ số giảm sát thương theo giáp, thời lượng bất tử (i-frame), hitstop, tỉ lệ rớt linh thạch, đường cong XP đột phá cảnh giới.
2. **`data/definitions/` (Từ điển thực thể & hành vi):** Định nghĩa từng `skill_id`, `enemy_id`, `item_id`, `realm_id`, `quest_id`. Tất cả tham chiếu chéo giữa bảng này với bảng khác đều dùng **String ID**.
3. **`data/registries/` (Sổ cái ánh xạ Asset):** Là cầu nối duy nhất giữa ID logic (`"vfx_fire_slash"`) với đường dẫn Godot (`"res://assets/vfx/..."`).

## 2. Hợp đồng JSON Chuẩn (Ví dụ Tham chiếu Bắt buộc)

### A. `data/master_manifest.json`
Liệt kê toàn bộ dataset cần `DataStore` nạp khi Boot. Thêm bảng dữ liệu mới chỉ cần khai báo tại đây.
```json
{
  "manifest_version": 1,
  "datasets": [
    { "key": "combat_constants", "path": "res://data/balance/combat_constants.json", "kind": "singleton", "schema": "res://data/schemas/combat_constants.schema.json" },
    { "key": "skills", "path": "res://data/definitions/skills.json", "kind": "collection", "schema": "res://data/schemas/skill.schema.json" },
    { "key": "enemies", "path": "res://data/definitions/enemies.json", "kind": "collection", "schema": "res://data/schemas/enemy.schema.json" }
  ]
}
```

### B. `data/balance/combat_constants.json`
```json
{
  "schema_version": 1,
  "damage_formula": {
    "armor_k": 100.0,
    "min_damage": 1.0,
    "crit_multiplier_cap": 3.0,
    "element_advantage_mult": 1.25,
    "element_disadvantage_mult": 0.80
  },
  "combat_feel": {
    "dodge_iframe_sec": 0.30,
    "input_buffer_sec": 0.16,
    "hitstop_light_sec": 0.035,
    "hitstop_heavy_sec": 0.075
  }
}
```

### C. `data/definitions/skills.json`
Code `SkillRunner` trong `modules/combat/` chỉ đọc record theo `skill_id` và thực thi timeline tổng quát:
```json
{
  "schema_version": 1,
  "items": [
    {
      "id": "thanh_van_kiem_1",
      "display_key": "SKILL_THANH_VAN_KIEM_1",
      "qi_cost": 10.0,
      "cooldown_sec": 1.2,
      "damage_ratio": 1.35,
      "element": "wind",
      "poise_damage": 20.0,
      "hitbox": { "shape": "sphere", "radius_m": 1.8, "forward_offset_m": 1.1 },
      "windows_sec": { "windup": 0.18, "active_start": 0.18, "active_end": 0.34, "recovery": 0.25 },
      "animation_state": "attack_light_01",
      "vfx_id": "vfx_wind_slash_01",
      "sfx_id": "sfx_sword_wind_01"
    }
  ]
}
```

### D. `data/registries/vfx_registry.json`
```json
{
  "schema_version": 1,
  "entries": {
    "vfx_wind_slash_01": {
      "path": "res://assets/vfx/combat/vfx_wind_slash_01.tscn",
      "pool_prewarm": 4,
      "max_pool_size": 16
    }
  }
}
```

## 3. Pipeline Validate Fail-Fast Ngay Lúc Boot
Khi `DataStore` nạp `data/master_manifest.json`, `DataValidator` bắt buộc kiểm tra theo thứ tự 4 bước. **Nếu sai 1 bước → Fail-fast, ghi log chi tiết file + dòng/ID lỗi và từ chối vào game:**
1. **Syntax & Schema Check:** Đúng kiểu dữ liệu (`float`, `int`, `string`), không thiếu field bắt buộc, phạm vi số hợp lệ (`hp > 0`, `active_end > active_start`).
2. **Unique ID Check:** Không trùng `id` trong cùng collection; mọi `id` khớp regex `^[a-z][a-z0-9_]*$`.
3. **Cross-Reference Integrity Check:** Mọi `loot_table_id` trong `enemies.json` phải tồn tại trong `loot_tables.json`; mọi `item_id` trong `loot_tables.json` phải tồn tại trong `items.json`; mọi `vfx_id`, `sfx_id`, `prefab_id` phải có mặt trong `registries/`.
4. **Asset Existence Check:** Trong Debug/CI Tool (`tools/data_validator_cli/`), kiểm tra mọi `path` trong `registries/` tồn tại trên đĩa (`ResourceLoader.exists(path)`).
5. **Read-Only Lock:** Sau khi nạp thành công, `DataStore` đóng băng dữ liệu bằng `make_read_only()` (hoặc chỉ trả bản sao bảo vệ) để ngăn code gameplay vô tình làm biến chất dữ liệu gốc trong runtime.
```

---

# TÀI LIỆU 4: `docs/04_ART_AND_ASSET_PIPELINE.md`

# 04. QUY TRÌNH ART ASSETS, TỐI ƯU MOBILE & CHỐNG TRÙNG LẶP (DRY ASSETS)

## 1. Tách Kho Nguồn (`_raw_art/`) và Kho Runtime (`assets/`)
- **`_raw_art/` (Có `.gdignore`):** Lưu toàn bộ file thiết kế gốc (`.blend`, `.psd`, `.kra`, `.spp`, project file âm thanh). Godot Editor **không quét** thư mục này, không sinh `.import`, không phình gói export.
- **`assets/` (Runtime):** Chỉ chứa tài nguyên đã export tối ưu chuẩn cho game (`glTF 2.0 / .glb`, `.png`, `.ogg`, `.wav`, `.gdshader`, `.tres`). Toàn bộ file nhị phân lớn trong `assets/` bắt buộc quản lý qua **Git LFS** (`.gitattributes`).

## 2. Quy chuẩn Tiền tố Tài nguyên (Bắt buộc)

| Tiền tố | Loại tài nguyên | Định dạng chuẩn | Ghi chú |
|---|---|---|---|
| `chr_` | Model nhân vật / quái / xương | `.glb` | Scale chuẩn `1 unit = 1 mét`, mặt hướng `-Z` (chuẩn Godot 3D), gốc tọa độ tại bàn chân `(0,0,0)` |
| `env_` | Kiến trúc, đá, cây, props | `.glb` | Phải có collision mesh tối giản hoặc convex/box đơn giản |
| `anim_` | File animation tách riêng | `.glb` / `.res` | Dùng chung Skeleton profile để tái sử dụng animation giữa nhiều nhân vật (DRY) |
| `mat_` | Material chia sẻ | `.tres` | Dùng Base Shader chung tại `assets/materials/`, hạn chế tạo shader riêng lẻ cho từng props |
| `tex_` | Texture | `.png` / `.webp` | Hậu tố kênh: `_albedo`, `_normal`, `_orm` (Occlusion-Roughness-Metallic gộp 1 ảnh!) |
| `vfx_` | Hiệu ứng Particle Scene | `.tscn` | Thuần visual (`GPUParticles3D`), không gắn script gameplay; tự reset trạng thái sạch cho `ObjectPool` |
| `sfx_` | Âm thanh hiệu ứng | `.wav` / `.ogg` | Trim sạch khoảng lặng đầu/cuối; chuẩn hóa loudness |
| `bgm_` | Nhạc nền | `.ogg` | Hỗ trợ loop mượt, bật streaming |
| `ico_` | Icon UI (Vật phẩm, Skill) | `.png` | Kích thước chuẩn bội số của 2 (`128x128` hoặc `256x256`) |
| `fnt_` | Font chữ | `.ttf` / `.otf` | Hỗ trợ đầy đủ bảng mã Tiếng Việt & Tiếng Anh |

## 3. Ngân sách Hiệu năng Mobile (Mục tiêu ổn định 60 FPS / Máy RAM 3–4 GB)
1. **Tam giác (Triangle Budget):**
   - Nhân vật chính: `12,000 – 20,000` tris.
   - Quái thường: `4,000 – 10,000` tris; Boss: `15,000 – 25,000` tris.
   - Props môi trường: `300 – 3,000` tris + bắt buộc có LOD1/LOD2 cho vùng xa.
2. **Texture & Compression Budget:**
   - Nhân vật/Boss: tối đa `1024x1024` (hoặc `2048` chỉ cho texture chính trên tier High).
   - Props nhỏ/UI icon: `256x256` – `512x512`.
   - **Bắt buộc nén VRAM:** Dùng `VRAM Compressed` (ASTC cho Android/iOS, BPTC/S3TC cho PC) thay vì để Raw Uncompressed. Bật **Mipmaps** cho mọi texture 3D.
3. **Material & Draw-Call DRY:**
   - Gộp Occlusion + Roughness + Metallic vào 1 texture `_orm` duy nhất để giảm 2/3 số lần lấy mẫu texture trên GPU Mobile.
   - Các chi tiết môi trường lặp lại phải dùng **Texture Atlas** hoặc chung 1 `mat_` để Godot gộp batch hiệu quả.
4. **Ràng buộc Kịch bản Animation & Sockets:**
   - Mọi vũ khí/hiệu ứng gắn tay phải bám vào `BoneAttachment3D` đặt tên chuẩn: `socket_weapon_r`, `socket_weapon_l`, `socket_chest`, `socket_feet`.
   - **Cấm gắn code tính sát thương vào AnimationPlayer Call Method Track.** Thời gian bật/tắt Hitbox được điều khiển dữ liệu từ `windows_sec` trong `skills.json` nhằm cân bằng tốc độ đánh không cần nhờ Artist sửa từng frame animation.

---

# TÀI LIỆU 5: `docs/05_CORE_CONTRACTS_AND_SAVE_SPEC.md`

# 05. ĐẶC TẢ HỢP ĐỒNG CORE & KIẾN TRÚC SAVE/LOAD CHỐNG HỎNG DỮ LIỆU

## 1. Các Hợp đồng Lõi (`core/contracts/`)
Mọi module tương tác với hệ thống chung thông qua các hợp đồng chuẩn sau:

### A. `Result` (`core/framework/result.gd`)
- Mọi API có khả năng thất bại (I/O, Data Lookup, Migration, Purchase, Equip, Teleport) trả về `Result`:
  - `ok: bool`
  - `error_code: String` (ví dụ `"ERR_SAVE_CORRUPTED"`, `"ERR_INSUFFICIENT_QI"`)
  - `message: String`
  - `data: Variant`

### B. `PersistentObject` (`core/contracts/persistent_object.gd`)
Mỗi module có dữ liệu lưu trữ (`player`, `cultivation`, `inventory`, `quest`, `world`) bắt buộc cài đặt contract này và đăng ký với `WorldSession`:
- `get_persistence_id() -> String` *(vd: `"player"`, `"cultivation"`, `"inventory"`)*
- `capture_snapshot() -> Dictionary` *(Trả về Plain-Data 100%, không chứa Object/Node/Vector3)*
- `validate_snapshot(snapshot: Dictionary) -> Result` *(Tự module kiểm tra tính hợp lệ dữ liệu của riêng mình)*
- `apply_snapshot(snapshot: Dictionary) -> Result` *(Khôi phục state cho module)*

### C. `StatBlock` & `DamagePayload` (`modules/stats/` & `core/contracts/`)
- **StatBlock dùng chung (DRY):** Dùng 1 bộ máy tính chỉ số duy nhất cho cả Player, Quái, Trang bị, Đan dược và Cảnh giới:
  `FinalStat = (Base + Sum(FlatModifiers)) * (1.0 + Sum(AdditivePercentModifiers)) * Product(MultiplicativeModifiers)`
- **DamagePayload (Value Object bất biến):** Chứa `source_id`, `skill_id`, `base_damage`, `damage_ratio`, `element`, `poise_damage`, `hit_position_array`, `is_crit`. Không truyền trực tiếp `Node` qua lại giữa attacker và defender nếu không qua `HurtboxContract`.

### D. `DomainEvent` & `GameplayEventBus`
- `GameplayEventBus` chỉ nhận và phát các object kế thừa `DomainEvent` (chứa `event_type`, `timestamp_msec`, `payload_dict`).
- Bắt buộc có danh sách Event chuẩn định nghĩa rõ trong `application/event_bus/events/`:
  - `HitLandedEvent`
  - `EntityDefeatedEvent`
  - `ItemGrantedEvent`
  - `RealmBreakthroughEvent`
  - `QuestObjectiveProgressedEvent`
  - `RegionChangedEvent`

## 2. Đặc tả Hệ thống Save/Load Đạt chuẩn Thương mại
1. **Đường dẫn vật lý:** Lưu tại `user://saves/slot_<id>/` gồm `manifest.json` và các chunk payload (hoặc `save_bundle.json` đóng gói theo `persistence_id`).
2. **Ghi nguyên tử (Atomic Staging Write Pipeline):**
   - Bước 1: `SaveCoordinator` khóa **Single-Writer Lock** (nếu đang ghi mà có lệnh mới → đánh dấu `pending_coalesce` để ghi 1 lần sau khi xong).
   - Bước 2: Chụp snapshot từ tất cả `PersistentObject` đã đăng ký + xác minh `Plain-Data Invariant`.
   - Bước 3: Tính mã băm **SHA-256** cho payload và ghi vào `manifest.json`.
   - Bước 4: Ghi ra file tạm `*.tmp`, gọi `flush()` & `close()` tường minh.
   - Bước 5: Xoay vòng backup (`slot_bak_1`, `slot_bak_2`, `slot_bak_3`) trước khi đổi tên file tạm thành file chính.
3. **Đọc, Di trú & Phục hồi (Load, Migration & Recovery):**
   - Khi đọc: Kiểm tra JSON hợp lệ → Kiểm tra SHA-256 khớp Manifest → Kiểm tra `schema_version`.
   - Nếu `schema_version < CURRENT_SAVE_VERSION`: `SaveMigrator` chạy chuỗi nâng cấp từng bước `v1 -> v2 -> ... -> vN` (tuyệt đối không nhảy cóc).
   - Nếu file chính hỏng hoặc sai SHA-256: `SaveRecovery` chuyển file hỏng sang `user://saves/quarantine/` (để điều tra bug, **KHÔNG XÓA**), rồi tự động thử phục hồi lần lượt từ `bak_1 -> bak_2 -> bak_3`.
   - Nếu cả chính và toàn bộ backup đều hỏng: Trả về `ERR_SAVE_UNRECOVERABLE` và giữ nguyên trạng thái an toàn ở Menu (**CẤM tự ý tạo save trắng ghi đè mất dấu vết dữ liệu người chơi!**).

## 3. Vòng đời Hệ điều hành (Mobile & PC Lifecycle)
- `AppLifecycle` lắng nghe toàn bộ tín hiệu hệ thống (`NOTIFICATION_APPLICATION_PAUSED`, `NOTIFICATION_APPLICATION_FOCUS_OUT`, `NOTIFICATION_WM_CLOSE_REQUEST`, `NOTIFICATION_OS_MEMORY_WARNING`).
- Khi app bị đẩy xuống nền trên Android/iOS → tự động kích hoạt `SaveCoordinator.request_save("app_paused")` trước khi OS đóng băng tiến trình.
- Khi nhận `MEMORY_WARNING` → phát tín hiệu cho `WorldModule` & `VfxModule` hạ tầm cache / xả object pool dư thừa.
```

---

# TÀI LIỆU 6: `docs/06_ROADMAP_AND_ACCEPTANCE_GATES.md`

# 06. LỘ TRÌNH PHÁT TRIỂN THEO PHASE, NHIỆM VỤ & TIÊU CHÍ NGHIỆM THU (DEFINITION OF DONE)

Mỗi Phase chỉ được coi là hoàn thành khi đạt **100% Tiêu chí Nghiệm thu (Acceptance Gate)** và **Automated Test Suite** của Phase đó PASS hoàn toàn. CẤM nhảy sang Phase sau khi Phase trước còn nợ kỹ thuật.

---

## PHASE 0 — KHỞI TẠO REPO & NỀN TẢNG DỰ ÁN
- **Nhiệm vụ:**
  - Thiết lập cây thư mục chuẩn theo `docs/02_PROJECT_STRUCTURE.md`.
  - Tạo `.gdignore` trong `_raw_art/`, `docs/`, `builds/`.
  - Cấu hình `.gitattributes` (Git LFS cho `.glb`, `.png`, `.ogg`, `.wav`, `.ttf`).
  - Thiết lập `project.godot`: Strict GDScript typing, Physics = Jolt, Renderer = Mobile (+ GL Compatibility fallback), 1 Autoload duy nhất `App`, Main Scene = `bootstrap/boot.tscn`.
- **Nghiệm thu (Gate P0):** Project mở sạch trên Godot 4.8-stable với 0 Warning/0 Error; cấu trúc thư mục khớp 100% bản vẽ.

---

## PHASE 1 — CORE ENGINE FOUNDATION & PLATFORM LAYER
- **Nhiệm vụ:**
  - Xây dựng `core/framework/`: `Result`, `StateMachine` (Generic FSM), `ObjectPool`.
  - Xây dựng `core/services/`: `AppLogger` (thread-safe + log rotation), `SettingsStore` (auto detect RAM tier 3–4GB vs 8GB+), `AppLifecycle`, `PlatformPermissions`, `SafeAreaHelper`.
  - Xây dựng `core/app.gd` khởi tạo các service theo thứ tự chuẩn và gắn `bootstrap/boot.tscn`.
- **Nghiệm thu (Gate P1):**
  - Viết & chạy PASS `tests/p1_core_suite.gd` (Logger rotation, Settings tiering, Result pattern, FSM transitions, ObjectPool rent/return).
  - Kiểm tra trên màn hình dọc/ngang giả lập Notch mobile không bị lẹm SafeArea.

---

## PHASE 2 — DATA PIPELINE, ASSET RESOLVER & PERSISTENCE PIPELINE
- **Nhiệm vụ:**
  - Xây dựng `DataStore` + `DataValidator` đọc `data/master_manifest.json` và freeze dữ liệu read-only.
  - Xây dựng `AssetResolver` tra cứu `data/registries/*.json`.
  - Xây dựng toàn bộ hợp đồng `PersistentObject`, `SaveIO` (Staging + Flush + SHA-256 + Backup Rotation), `SaveCoordinator` (Single-writer lock + Coalescing), `SaveMigrator`, `SaveRecovery`.
  - Xây dựng `WorldSession` (chỉ quản lý `PersistentObject` registry) + `GameFlow` (`BOOT -> MENU -> LOADING -> IN_GAME`) + `ui/screens/main_menu/`.
- **Nghiệm thu (Gate P2):**
  - Viết & chạy PASS `tests/p2_persistence_data_suite.gd`: Fail-fast khi JSON sai schema hoặc thiếu ID tham chiếu; Save/Load vẹn toàn SHA-256; test giả lập hỏng file chính → tự recover từ backup; test hỏng cả chính + backup → báo lỗi an toàn không ghi đè; test migration `v1 -> v2`.

---

## PHASE 3 — STATS, PLAYER & DATA-DRIVEN COMBAT CORE
- **Nhiệm vụ:**
  - Xây dựng `modules/stats/stat_block.gd` (Modifier Stack 3 tầng dùng chung).
  - Xây dựng `modules/combat/`: `DamagePipeline` (đọc `combat_constants.json`), `HealthComponent`, `HitboxComponent`, `HurtboxComponent`, `SkillRunner` (đọc `skills.json`).
  - Xây dựng `modules/player/`: `player_actor.tscn` (composition), `PlayerFSM` (Idle, Move, Dodge i-frame, Attack combo, Hurt, Dead), Input Buffer, Camera Rig bám nhân vật, Virtual Joystick Mobile tại `ui/common/`.
  - Dựng Playground Test Arena nhỏ kết nối `GameplayEventBus` & `PlayerModule` (`PersistentObject`).
- **Nghiệm thu (Gate P3):**
  - Viết & chạy PASS `tests/p3_combat_balance_suite.gd`: Kiểm chứng công thức giáp/crit thay đổi ngay khi sửa JSON mà **0 sửa code**; kiểm chứng i-frame né đòn và Input Buffer hoạt động chuẩn; kiểm chứng không có import chéo giữa `player` và `combat` ngoài contracts.

---

## PHASE 4 — AI DIRECTOR, ENEMIES, AUDIO & VFX POOLING
- **Nhiệm vụ:**
  - Xây dựng `modules/ai/`: `AIDirector` (giới hạn token tấn công đồng thời để tránh nghẽn CPU/giật khung hình trên mobile), `PerceptionComponent`, `EnemyFSM` (Patrol, Chase, Attack, Stagger, Dead) đọc 100% từ `enemies.json`.
  - Xây dựng `modules/audio/` và `modules/vfx/` dùng `ObjectPool` + `AssetResolver`, chỉ nghe `GameplayEventBus` (`HitLandedEvent`, `EntityDefeatedEvent`).
- **Nghiệm thu (Gate P4):**
  - Spawn 20 quái trong scene test trên cấu hình Low/Mobile giữ ổn định FPS mục tiêu, 0 allocation leak từ VFX/SFX pool, AI dùng chung `StatBlock` và `DamagePipeline` với Player (DRY 100%).

---

## PHASE 5 — CULTIVATION, INVENTORY, LOOT & QUEST SYSTEMS
- **Nhiệm vụ:**
  - Xây dựng `modules/cultivation/` (đọc `realms.json` & `cultivation_curves.json`, tích hợp modifier cộng chỉ số vào `StatBlock`).
  - Xây dựng `modules/inventory/` (túi đồ, stack, trang bị) + `LootCoordinator` (đọc `loot_tables.json` dùng `DeterministicRNG`).
  - Xây dựng `modules/quest/` (lắng nghe `GameplayEventBus`, không phụ thuộc chéo vào `combat` hay `inventory`).
  - Xây dựng UI panels tương ứng trong `ui/panels/` kết nối Read-only ViewModel / Command tới `Application`.
- **Nghiệm thu (Gate P5):**
  - Test End-to-End: Đánh quái → rơi vật phẩm vào túi → hoàn thành nhiệm vụ → đủ linh khí đột phá cảnh giới → Save game → thoát hẳn mở lại → 100% trạng thái và chỉ số tái lập chính xác.

---

## PHASE 6 — WORLD PARTITIONING, STREAMING & MOBILE OPTIMIZATION
- **Nhiệm vụ:**
  - Xây dựng `modules/world/`: Grid Partitioning (`CellCoordinate`), Async Streaming vùng bản đồ quanh Player (`world_manifest.json`), LOD/Proxy cho vùng xa.
  - Profile CPU, GPU, Draw Calls, Memory Peak trên thiết bị Android thật (hoặc giả lập cấu hình thấp 3–4 GB RAM).
- **Nghiệm thu (Gate P6):**
  - Di chuyển liên tục qua 4+ region liền kề không bị đứng hình (stutter > 16ms) khi nạp/xả cell; bộ nhớ RAM giữ dưới ngưỡng giới hạn cho máy 3–4 GB.

---

## PHASE 7 — POLISH, SECURITY & RELEASE HARDENING
- **Nhiệm vụ:**
  - Chạy `tools/data_validator_cli/` kiểm tra 100% tính toàn vẹn dữ liệu, localization (`strings_vi_en.csv`), registry assets.
  - Xác nhận Debug Tools (`tools/dev_overlay/`) bị cắt/vô hiệu hoàn toàn khi export Release.
  - Kiểm thử Export & Smoke Test thực tế trên từng nền tảng: Android (`.aab` API 36 + SafeArea), iOS (PrivacyInfo), PC.
- **Nghiệm thu (Gate P7):**
  - Toàn bộ Automated Suites (P1 → P6) PASS 100%, zero memory leak, zero console error trong Release build thực tế.
```

---

## Hướng dẫn Cách Bạn Dùng Bộ Tài Liệu Này Ngay Lập Tức

1. Tạo một thư mục dự án mới sạch hoàn toàn (ví dụ `aoiverse_v2/`).
2. Lưu `AGENTS.md` ở ngoài cùng và lưu 6 file `01_` đến `06_` vào `docs/`.
3. Khi giao việc cho bất kỳ AI nào (ở bất kỳ Phase nào), bạn chỉ cần ra lệnh theo mẫu chuẩn này:
   > *"Đọc kỹ `AGENTS.md` và toàn bộ tài liệu trong `docs/`. Hiện tại dự án đang ở **Phase [X]**. Hãy thiết kế kế hoạch chi tiết và triển khai đúng **Phase [X]** tuân thủ 100% Hiến pháp kiến trúc, không hardcode cân bằng, không import chéo module, viết kèm test suite và chỉ báo hoàn thành khi pass toàn bộ Acceptance Gate của Phase [X]."*

