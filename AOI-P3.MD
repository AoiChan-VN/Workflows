Dưới đây là **BẢN 3 (`DOC-03`)** — Tài liệu hoàn chỉnh cuối cùng trong bộ 3 bản thiết kế gốc **AOIVERSE v3.1 (Production-Ready)**, phụ trách toàn bộ tệp cấu hình, dữ liệu `.json`, `.csv`, `.po`, cây cảnh `.tscn`, tài nguyên `.tres`, xuất bản đa nền tảng và quy trình kiểm định CI/CD.

> **LIÊN KẾT ĐỒNG BỘ 3 TÀI LIỆU:**
> * **`DOC-01`**: Khóa cấu trúc **104 thư mục**, Hiến pháp 12 Điều răn, và Quy chuẩn Đặt tên.
> * **`DOC-02`**: Khóa toàn bộ tệp mã nguồn (`.gd`, `.gdshader`, `.gdshaderinc`), `PhysicsLayers`, `g_*` Uniforms, EventBus, Pure DI và ViewModels.
> * **`DOC-03` (Tài liệu này)**: Khóa toàn bộ cấu hình Engine (`project.godot`, `export_presets.cfg`), **14 JSON Schemas**, **JSON Catalogs & Balance**, **Localization (`.csv`, `.po`)**, **Cây Node chi tiết của từng `.tscn`**, **Tài sản Layer 0 (`.tres`)**, và **Quy trình Kiểm định Xuất bản**.

---

# TÀI LIỆU THIẾT KẾ GỐC — BẢN 3 (`DOC-03`)
## DỰ ÁN: AOIVERSE (Godot Engine `4.8-stable` | Jolt Physics)
### Chủ đề: Toàn bộ Dữ liệu (`.json`, `.csv`, `.po`), Scenes (`.tscn`), Resources (`.tres`), Cấu hình & Export Release

---

## MỤC 1 — CẤU HÌNH GỐC DỰ ÁN (ROOT CONFIGURATIONS)

### 1.1. `project.godot` (Các Khóa Bắt buộc phải Cấu hình Đúng)
Khi khởi tạo hoặc kiểm tra `project.godot`, AI **bắt buộc** giữ chính xác các cấu hình sau:

```ini
config_version=5

[application]
config/name="AOIVERSE"
run/main_scene="res://bootstrap/entry.tscn"
config/features=PackedStringArray("4.8", "Forward Plus")

[autoload]
; CHỈ DUY NHẤT 1 AUTOLOAD TOÀN DỰ ÁN (Điều răn 3)
App="*res://foundation/application_host.gd"

[physics]
3d/physics_engine="Jolt Physics"
common/physics_interpolation=true

[layer_names]
3d_physics/layer_1="WORLD_STATIC"
3d_physics/layer_2="WORLD_OCCLUDER"
3d_physics/layer_3="WORLD_INTERACTABLE"
3d_physics/layer_4="WATER_VOLUME"
3d_physics/layer_5="HAZARD_VOLUME"
3d_physics/layer_6="PLAYER_BODY"
3d_physics/layer_7="ENEMY_BODY"
3d_physics/layer_8="NPC_BODY"
3d_physics/layer_9="PLAYER_HURTBOX"
3d_physics/layer_10="ENEMY_HURTBOX"
3d_physics/layer_11="PORTAL_TRIGGER"
3d_physics/layer_12="ENVIRONMENT_SENSOR"
3d_physics/layer_13="PROJECTILE_PLAYER"
3d_physics/layer_14="PROJECTILE_ENEMY"
3d_physics/layer_15="AREA_TRIGGER"
3d_physics/layer_16="RAGDOLL_DEBRIS"

[rendering]
renderer/rendering_method="forward_plus"
renderer/rendering_method.mobile="mobile"
textures/vram_compression/import_etc2_astc=true
textures/streaming/enabled=true
scaling_3d/mode=0
anti_aliasing/quality/screen_space_aa=1

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/vsync/swappy_mode=0

[internationalization]
locale/translations=PackedStringArray("res://data/localization/vi.po", "res://data/localization/en.po")
locale/fallback="vi"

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

[shader_globals]
g_world_origin_offset={ "type": "vec3", "value": Vector3(0, 0, 0) }
g_wind_direction={ "type": "vec3", "value": Vector3(1, 0, 0.3) }
g_wind_strength={ "type": "float", "value": 0.35 }
g_world_wetness={ "type": "float", "value": 0.0 }
g_time_of_day={ "type": "float", "value": 0.35 }
g_shader_quality_tier={ "type": "int", "value": 1 }
g_enable_real_ssr={ "type": "bool", "value": false }
g_enable_volumetric_fog={ "type": "bool", "value": false }
g_player_world_position={ "type": "vec3", "value": Vector3(0, 0, 0) }
```
*(Ghi chú: Khóa `[input]` khai báo các action chuẩn khớp với `InputRouter` ở `DOC-02`: `move_forward`, `move_backward`, `move_left`, `move_right`, `attack_primary`, `dodge`, `interact`, `lock_on`, `skill_slot_1` → `skill_slot_4`, `pause`, `open_inventory`, `open_cultivation`, `open_quest`, `open_map`).*

### 1.2. `export_presets.cfg` (Chống Rò rỉ Test & Chuẩn Mobile 2026–2027)
* **Bắt buộc cho MỌI Preset Release (Android, iOS, PC, Web):**
  * `export_filter="all_resources"`
  * **`exclude_filter="tools/*,tests/*"`** *(Tuyệt đối KHÔNG có khoảng trắng sau dấu phẩy để khớp chính xác cả 2 thư mục).*
  * `script/export_mode=2` *(Biên dịch thành bytecode/tokens, không xuất mã `.gd` thô).*
  * Cấu hình khóa mã hóa `.pck` (`encrypt_pck=true`) truyền từ biến môi trường CI khi xuất bản chính thức.
* **Android Preset (Google Play AAB):**
  * `package/unique_name="com.aoiverse.game"`
  * `gradle_build/export_format=1` (`.aab`), `gradle_build/use_gradle_build=true`
  * `version/min_sdk=26`, **`version/target_sdk=36`** [3.4.9]
  * `architectures/arm64-v8a=true`, tắt `armeabi-v7a` cho bản Production 64-bit tối ưu dung lượng, bảo đảm toàn bộ `.so` căn lề **16 KB Page Size** (hạn chót bắt buộc 01/02/2027) [3.4.9].
  * Loại bỏ chuẩn nén Desktop (`S3TC/BPTC`) khi xuất Android/iOS, chỉ giữ **ETC2/ASTC**.
  * Giữ Base AAB `<= 150 MB` [7.1.2]; các gói vùng bản đồ nặng tách sang Modular `.pck` dùng Play Asset Delivery (`on-demand` qua Native Plugin v2) [7.2.1].

### 1.3. `.gitattributes` & `.gitignore`
* **`.gitattributes`** (Track qua Git LFS toàn bộ tài sản nhị phân nặng):
  `*.glb`, `*.png`, `*.ogg`, `*.wav`, `*.ttf`, `*.otf`, `*.exr`, `*.hdr`, `*.webp`, `*.ktx2`, `*.pck`, `*.aab`, `*.apk`
* **`.gitignore`**: `.godot/`, `export_builds/`, `*.tmp`, `*.bak*`, `*.keystore`, `*.jks`, `.env`, `user://`.

---

## MỤC 2 — ĐẶC TẢ DỮ LIỆU CẤU HÌNH (`configuration/` — `M-01`)

### 2.1. `configuration/environments/{development.json, staging.json, production.json}`
```json
{
  "schema_version": 1,
  "environment_name": "production",
  "log_level": "warning",
  "enable_cheat_overlay": false,
  "patch_manifest_url": "https://cdn.aoiverse.example/patches/manifest.json",
  "ed25519_public_key_hex": "REPLACE_WITH_64_CHAR_HEX_PUBLIC_KEY",
  "cloud_save_endpoint": "https://api.aoiverse.example/v1/saves"
}
```
*(Ở `development.json`: `"log_level": "debug"`, `"enable_cheat_overlay": true`).*

### 2.2. `configuration/quality_presets/{low.json, medium.json, high.json, custom_template.json}`
Ví dụ cấu trúc chuẩn cho `medium.json` (tương thích 100% `UserSettingsService` ở `DOC-02`):
```json
{
  "preset_id": "medium",
  "preferred_renderer": "mobile",
  "render_scale_3d": 0.85,
  "shader_quality_tier": 1,
  "shadow_resolution": 2048,
  "enable_fxaa": true,
  "enable_real_ssr": false,
  "enable_volumetric_fog": false,
  "compatibility_texture_lod_bias": 1.0,
  "default_target_fps": 30,
  "max_dynamic_lights": 2
}
```
* Lưu ý khóa an toàn:
  * `low.json`: `preferred_renderer = "gl_compatibility"`, `render_scale_3d = 0.70`, `shader_quality_tier = 0`, `compatibility_texture_lod_bias = 1.5` (giới hạn kích thước texture nạp thực tế trên máy 3 GB RAM do Compatibility không có Mip Streaming [3.1.8, 4.1.8]).
  * `high.json`: `preferred_renderer = "forward_plus"` (PC / Flagship sau khi khởi động lại), `enable_real_ssr = true`, `enable_volumetric_fog = true` (chỉ có hiệu lực khi đang chạy `Forward+` [4.2.8]).

### 2.3. `configuration/telemetry/flags.json`
```json
{
  "crash_reporting_enabled": true,
  "analytics_enabled": true,
  "thermal_fps_drop_threshold": 24.0,
  "thermal_sustained_seconds": 10.0,
  "working_memory_budget_mb": 1200,
  "privacy_policy_version": "2026.1"
}
```

---

## MỤC 3 — ĐẶC TẢ 14 JSON SCHEMAS & TOÀN BỘ TỆP `data/` (`M-02` → `M-08`)

### 3.1. Quy tắc 14 JSON Schemas (`data/schemas/` — `M-02`)
Mọi file trong `data/catalog/`, `data/balance/`, `data/world/`, `data/dialogues/`, `data/registries/` đều có tệp Schema tương ứng trong `data/schemas/`. Toàn bộ khóa ID bắt buộc khớp biểu thức chính quy `^[a-z0-9_]+$`.

| Tên tệp Schema (`data/schemas/`) | Kiểm định cho Tệp Dữ liệu | Ràng buộc Toàn vẹn & Khóa Ngoại (Cross-Reference Rules) |
| :--- | :--- | :--- |
| `combat.json` | `data/balance/combat.json` | `invulnerability_seconds >= 0.0`, `default_hitstop_seconds <= 0.25`, `crit_multiplier >= 1.0` |
| `skills.json` | `data/catalog/skills.json` | `skill_id` duy nhất; `qi_cost >= 0`; `cooldown_seconds >= 0`; `vfx_registry_id` tồn tại trong `registries/assets.json`; `sfx_registry_id` tồn tại trong `registries/audio.json` |
| `enemies.json` | `data/catalog/enemies.json` | `enemy_id` duy nhất; `actor_registry_id` tồn tại trong `registries/assets.json`; `loot_table_id` tồn tại trong `loot_tables.json`; mọi `skill_ids[]` tồn tại trong `skills.json` |
| `items.json` | `data/catalog/items.json` | `item_id` duy nhất; `max_stack >= 1`; `sell_price <= buy_price`; `icon_registry_id` tồn tại trong `registries/assets.json` |
| `realms.json` | `data/catalog/realms.json` | `order_index` tăng dần liên tục từ `0`; `breakthrough_chance` trong `[0.05, 1.0]`; `next_realm_id` trỏ tới cảnh giới hợp lệ hoặc `""` |
| `status_effects.json` | `data/catalog/status_effects.json` | `effect_id` duy nhất; `stack_policy` thuộc `["refresh", "stack_capped", "ignore"]`; `duration_seconds > 0` |
| `loot_tables.json` | `data/catalog/loot_tables.json` | Mỗi entry có `item_id` tồn tại trong `items.json`, `weight > 0`, `min_quantity <= max_quantity` |
| `quests.json` | `data/catalog/quests.json` | `prerequisite_quest_ids[]` **không tạo vòng lặp** (DAG acyclic); `target_id` phải hợp lệ theo `objective_type` (`kill` -> `enemies`, `collect` -> `items`, `visit` -> `regions`) |
| `dialogues.json` | `data/dialogues/*.json` | `root_node_id` tồn tại; mọi `next_node_id` tồn tại trong cùng file; mọi `action_quest_id` tồn tại trong `quests.json`; chuỗi hiển thị dùng khóa localization `key` tồn tại trong `vi.po` & `en.po` |
| `cultivation.json` | `data/balance/cultivation.json` | `base_qi_per_second > 0`; `spirit_vein_multipliers` nằm trong `[1.0, 10.0]` |
| `economy.json` | `data/balance/economy.json` | Công thức `recipes[]` có mọi `ingredient_item_id` và `output_item_id` tồn tại trong `items.json`; `crafting_cost >= 0` |
| `artificial_intelligence.json` | `data/balance/artificial_intelligence.json` | `max_simultaneous_attack_tokens >= 1`; `far_lod_distance_meters > perception_radius_meters` |
| `world.json` | `data/world/*.json` | `cell_size_meters >= 128`; `origin_shift_radius_meters >= 512.0`; mọi `scene_registry_id` tồn tại trong `registries/scenes.json` |
| `registries.json` | `data/registries/*.json` | Mọi đường dẫn `res://...` đều **tồn tại thật trên ổ đĩa** khi chạy `data_validator` |

### 3.2. `data/registries/` (`M-03`)
1. **`data/registries/assets.json`**: Ánh xạ ID logic sang đường dẫn tài nguyên Layer 0 (`assets/actors/hero/prefab.tscn`, `assets/visual_effects/combat/sword_slash_wind.tscn`, `assets/themes/icons/spirit_stone.png`).
2. **`data/registries/audio.json`**: Ánh xạ ID âm thanh sang đường dẫn `.ogg`/`.wav` kèm cấu hình chống vỡ tiếng cho `SoundEffectsPlayer`:
   ```json
   {
     "sfx_sword_hit_light": {
       "path": "res://assets/audio/sound_effects/sword_hit_light.wav",
       "bus": "SoundEffects",
       "min_retrigger_milliseconds": 45,
       "priority": 10
     }
   }
   ```
3. **`data/registries/scenes.json`**: Ánh xạ ID vùng/màn hình sang scene tĩnh (`region_bamboo_valley` → `res://assets/world_regions/bamboo_valley/region.tscn`).

### 3.3. Cấu trúc Mẫu Bắt buộc cho `data/catalog/` & `data/balance/` (`M-04`, `M-05`)
Khớp 1-1 với hàm `from_dictionary()` trong `domain/kernel/definitions/` (`DOC-02`):

* **`data/catalog/skills.json`** *(mẫu 1 bản ghi)*:
  ```json
  {
    "skills": [
      {
        "skill_id": "wind_cleave_slash",
        "name_key": "SKILL_WIND_CLEAVE_NAME",
        "cast_type": "melee_arc",
        "qi_cost": 15.0,
        "cooldown_seconds": 3.5,
        "damage_multiplier": 1.65,
        "poise_damage": 25.0,
        "element": "wind",
        "animation_name": "attack_01",
        "vfx_registry_id": "vfx_wind_cleave",
        "sfx_registry_id": "sfx_sword_hit_light",
        "projectile_id": ""
      }
    ]
  }
  ```
* **`data/catalog/realms.json`**: Danh sách các cảnh giới Tu Tiên chuẩn (`luyen_khi_01`, `truc_co_01`, `kim_dan_01`, `nguyen_anh_01`...) kèm `required_qi`, `breakthrough_chance`, `modifiers[]` (cộng `max_health`, `max_qi`, `attack_power`).
* **`data/catalog/archetypes.json`**: Định nghĩa khung nhân vật (`player_cultivator`, `melee_minion`, `ranged_spirit`, `boss_swordsman`).
* **`data/balance/economy.json`**: Chứa `shop_buy_multiplier`, `shop_sell_multiplier`, và danh sách công thức `crafting_recipes[]` (Luyện đan hồi linh, Rèn phi kiếm) liên kết với UI `panels/shop_and_crafting/`.

### 3.4. `data/world/` & `data/dialogues/` (`M-06`, `M-07`)
* **`data/world/regions.json`**:
  ```json
  {
    "cell_size_meters": 256.0,
    "origin_shift_radius_meters": 512.0,
    "regions": [
      {
        "region_id": "bamboo_valley",
        "name_key": "REGION_BAMBOO_VALLEY",
        "cell_coordinates": [0, 0],
        "scene_registry_id": "region_bamboo_valley",
        "weather_profile_id": "spring_mist",
        "bgm_registry_id": "bgm_bamboo_peaceful"
      }
    ]
  }
  ```
* **`data/world/points_of_interest.json`**: Tọa độ các cổng dịch chuyển, lò luyện đan, NPC cho `world_map` và `heads_up_display/minimap`.
* **`data/world/weather_profiles.json`**: Tỷ lệ xuất hiện Nắng / Mưa phùn / Bão, tốc độ gió, cường độ ẩm ướt (`g_world_wetness`).
* **`data/world/manifest.json`**: Danh sách các gói vùng (Asset Pack ID) để `AssetPackDownloader` biết Cell nào nằm trong Base AAB và Cell nào thuộc gói `on-demand` [7.2.1].
* **`data/dialogues/*.json`**: Mỗi file đại diện một cuộc đối thoại (`elder_villager_intro.json`, `sect_merchant.json`), chứa `nodes` dạng từ điển (`speaker_key`, `text_key`, `choices[]` với `condition_flag`, `action`, `next_node_id`).

### 3.5. `data/localization/` (`M-08` — `.csv` & `.po`)
* **`source_strings.csv`**: Bảng nguồn tổng gồm các cột: `key,context,en,vi,max_chars` (lưu UTF-8 có dấu đầy đủ).
* **`vi.po` & `en.po`**: Xuất/đồng bộ từ `source_strings.csv`. Mọi chuỗi có tham số động (`{amount}`, `{realm_name}`) **phải khớp 100% tên biến thay thế giữa bản Tiếng Anh và Tiếng Việt**; mọi ký tự Tiếng Việt có dấu trong `vi.po` đều được `tests/data/localization_glyphs.gd` quét kiểm tra có tồn tại trong `assets/fonts/` hay không.

---

## MỤC 4 — ĐẶC TẢ TÀI NGUYÊN TẦNG 0 (`assets/` — 0% SCRIPT)

### 4.1. `assets/shared_libraries/humanoid_animations/` (`M-09`)
* `profile.tres` (`SkeletonProfileHumanoid`).
* `animations.tres` (`AnimationLibrary` chuẩn gồm tối thiểu: `idle`, `walk`, `run`, `attack_01`, `attack_02`, `dodge`, `hurt`, `dead`, `meditate`).

### 4.2. Cấu trúc Chuẩn trong Mỗi Thư mục Actor (`assets/actors/<tên_thực_thể>/` — `M-10`)
Áp dụng đồng nhất cho `hero/`, `elder_villager/`, `spirit_slime/`, `crimson_sword_boss/`:
* Các tệp bắt buộc bên trong:
  * `mesh.glb` (Export từ Blender với **Scale = `(1.0, 1.0, 1.0)`** đã Apply Transform, hướng mặt `-Z` theo chuẩn Godot).
  * `albedo.png` (Base Color sRGB).
  * `normal.png` (Normal Map).
  * `surface_masks.png` (Đóng gói kênh: `R = Ambient Occlusion`, `G = Roughness`, `B = Metallic` — Linear).
  * `material.tres` (`ShaderMaterial` gắn `res://assets/shaders/actor_master.gdshader`).
  * `prefab.tscn`:
    ```text
    <EntityName>Prefab (Node3D)         [Transform Scale = (1, 1, 1) | 0 Scripts!]
    ├── Armature (Node3D)
    │   └── Skeleton3D                  [Scale = (1, 1, 1) - Bắt buộc cho SpringBoneSimulator3D]
    │       ├── BodyMesh (MeshInstance3D) -> dùng material.tres
    │       ├── WeaponAttachPoint (BoneAttachment3D)
    │       └── ClothSpringBone (SpringBoneSimulator3D) [Tùy chọn cho vạt áo/tóc]
    ├── AnimationPlayer                 [Chứa 1 animation cơ bản nội bộ để tự trị]
    └── AnimationTree                   [Dùng AnimationNodeStateMachine, chưa nối script]
    ```

### 4.3. Cấu trúc Chuẩn cho `assets/environment/<tên>/` (`M-11`) & `assets/world_regions/<tên>/` (`M-12`)
* **`assets/environment/*/`:** Chứa `mesh.glb`, `albedo.png`, `normal.png`, `surface_masks.png`, `material.tres`, `prefab.tscn` (`Node3D` -> `MeshInstance3D` + `StaticBody3D` ở Layer 1 `WORLD_STATIC` hoặc Layer 2 `WORLD_OCCLUDER`, **0 scripts**).
* **`assets/world_regions/bamboo_valley/region.tscn` (và `cloud_sect/region.tscn`):**
  ```text
  BambooValleyRegion (Node3D)           [0 Scripts!]
  ├── TerrainGeometry (StaticBody3D)    [CollisionLayer = 1 (WORLD_STATIC)]
  │   ├── TerrainMesh (MeshInstance3D)  -> dùng world_terrain.gdshader
  │   └── TerrainCollider (CollisionShape3D)
  ├── StaticEnvironment (Node3D)        -> chứa các instance từ assets/environment/*
  ├── NavigationRegion3D                -> NavMesh đã bake sẵn cho vùng này
  ├── LightmapGI                        -> Dữ liệu ánh sáng tĩnh đã bake
  ├── WaterVolumes (Node3D)             -> Area3D CollisionLayer = 4 (WATER_VOLUME) + water_plane
  ├── RoofSensors (Node3D)              -> Area3D CollisionLayer = 12 (ENVIRONMENT_SENSOR) che mưa
  └── SpawnAnchors (Node3D)             -> Các Marker3D mang metadata:
        - metadata["spawn_kind"] = "enemy" | "npc" | "chest" | "portal"
        - metadata["catalog_id"] = "<id_trong_catalog>"
  ```
  *(Khi `WorldCellStreamer` nạp xong `region.tscn`, `WorldPopulationCoordinator` ở Layer 3 đọc `SpawnAnchors` để sinh thực thể tương ứng).*

### 4.4. Cấu trúc Chuẩn cho `assets/visual_effects/` (`M-13` — 0% Script!)
Mỗi tệp `.tscn` trong `combat/`, `weather/`, `environmental/`:
```text
VfxRoot (Node3D)                        [0 Scripts! Do PoolVisualAdapter ở Layer 1 điều khiển]
├── Particles (GPUParticles3D)          -> dùng particle_surface.gdshader
├── SlashTrail (Trail3D)                [Tùy chọn, Godot 4.8 Native Trail3D]
├── FlashLight (OmniLight3D)            [Tùy chọn, visible = false mặc định; bật trong giới hạn <= 2 đèn]
└── Playback (AnimationPlayer)          [Animation "play" tự điều khiển kích thước/alpha]
```

### 4.5. `assets/fonts/` & `assets/themes/main_theme.tres`
* Bộ phông `.ttf`/`.otf` hỗ trợ đầy đủ **bảng mã Unicode Tiếng Việt** (khối Latin Extended Additional), bật chế độ **MSDF** khi import để sắc nét trên mọi độ phân giải Mobile.
* `main_theme.tres`: Bật **Automatic Font Sizing** tích hợp của Godot `4.8` [3.1.8] cho `Label`/`RichTextLabel` ở các khung cố định nhằm tự co giãn khi dịch Tiếng Việt/Tiếng Anh không tràn chữ; cấu hình **Theme Sound Items** của Godot `4.8` [3.1.8] cho nút bấm trỏ tới AudioBus `SoundEffects` (không cần viết code gán âm thanh cho từng nút UI).

---

## MỤC 5 — CẤU TRÚC CÂY NODE CÁC SCENES HỆ THỐNG & GIAO DIỆN (`.tscn`)

### 5.1. Scenes Khởi động & Hệ thống (`M-50`, `M-30`, `M-39`, `M-53`)
1. **`bootstrap/entry.tscn`:**
   ```text
   BootEntry (Node)                      -> script: bootstrap/entry.gd
   ├── ActiveSceneSlot (Node)            -> Chứa MainMenu hoặc SessionRunner
   └── UiOverlayLayer (CanvasLayer, layer=10)
   ```
2. **`domain/systems/camera/rig.tscn`:**
   ```text
   CameraRig (Node3D)                    -> script: domain/systems/camera/rig.gd
   └── PitchPivot (Node3D)
       └── OffsetRig (Node3D)            -> script: domain/systems/camera/offset_rig.gd
           └── MainCamera (Camera3D)
   ```
3. **`domain/systems/visual_effects/camera_overlay.tscn`:**
   ```text
   CameraOverlay (CanvasLayer, layer=5)  -> script: domain/systems/visual_effects/camera_overlay.gd
   └── ScreenRect (ColorRect)            -> full_rect, mouse_filter=IGNORE, dùng screen_overlay.gdshader
   ```
4. **`tools/developer_overlay/debug_panel.tscn`:** *(Chỉ nạp động ở bản Debug)*
   ```text
   DeveloperOverlay (CanvasLayer, layer=100) -> script: tools/developer_overlay/debug_panel.gd
   └── PanelContainer (Top-Left, ẩn/hiện bằng phím F3 hoặc vuốt 3 ngón)
   ```

### 5.2. Scenes Giao diện Người dùng (`user_interface/` — `M-46` → `M-49`)
Mọi UI đều phải đặt trong **`MarginContainer` có cấu hình `SafeAreaInsets`** để tránh tai thỏ/đục lỗ trên Android và iOS.

1. **`user_interface/screens/main_menu/view.tscn`**: Logo, Nút Tiếp tục, Chơi mới, Tải khe lưu (hiển thị trạng thái slot & nút khôi phục Quarantine nếu có), Cài đặt, Quyền riêng tư / Xóa tài khoản (`privacy_account`), Thoát.
2. **`user_interface/screens/settings/view.tscn` & `touch_layout_editor.tscn`**:
   * Tab Đồ họa (Preset Low/Med/High/Custom, Target FPS khóa theo ước số màn hình, Cảnh báo cần khởi động lại nếu đổi Renderer `Forward+`/`Mobile`).
   * Tab Âm thanh (Master, Music, SoundEffects, Ambience).
   * Tab Điều khiển (Thanh trượt Độ rung Camera `0–100%`, Nút mở `touch_layout_editor.tscn`).
   * Tab Ngôn ngữ (`Tiếng Việt` / `English`).
3. **`user_interface/screens/loading/view.tscn`**: Thanh tiến trình (`ProgressBar` gắn với `AssetLoader.poll_threaded_status` + `ShaderPipelineWarmup`), mẹo tu luyện ngẫu nhiên.
4. **`user_interface/screens/pause/view.tscn`**: Tiếp tục, Lưu ngay, Mở Cài đặt, Về Màn hình chính (kích hoạt Clean Teardown Gate).
5. **`user_interface/heads_up_display/view.tscn`:**
   ```text
   HeadsUpDisplay (Control, FullRect)    -> script: user_interface/heads_up_display/view.gd
   └── SafeAreaMargin (MarginContainer)
       ├── TopLeftGroup (Thanh Máu, Thanh Linh lực Qi, Thanh Thể lực, Huy hiệu Cảnh giới)
       ├── TopRightGroup (MinimapContainer + Nút mở Túi đồ, Tu luyện, Nhiệm vụ, Bản đồ, Pause)
       ├── CenterPrompt (Khung gợi ý Tương tác [F / Nút chạm])
       ├── BottomCenterGroup (ActionBar: 4 ô Kỹ năng + Hồi chiêu + Đan dược nhanh)
       └── TouchControls (Instance của widgets/touch_controls.tscn, tự ẩn khi dùng Chuột/Gamepad)
   ```
6. **`user_interface/panels/`**: Mỗi thư mục (`inventory`, `cultivation`, `quest`, `dialogue`, `shop_and_crafting`, `world_map`) đều chứa `view.tscn` + `view.gd`, bind dữ liệu một chiều từ `ViewModel` tương ứng ở Layer 3.
7. **`user_interface/widgets/touch_controls.tscn`**: Sử dụng `VirtualJoystick` (hoặc control chạm đa điểm chuẩn) + các nút Đánh, Né, Khóa mục tiêu, Nhảy, 4 nút Kỹ năng có tên node cố định để `touch_layout_editor.gd` lưu/nạp tọa độ & tỷ lệ kích thước tùy chỉnh.

---

## MỤC 6 — QUY TRÌNH ĐÓNG GÓI, BUILD & CỔNG KIỂM ĐỊNH CI/CD (`tools/build_scripts/`)

Mọi nhánh code trước khi gộp (Merge) hoặc xuất bản bắt buộc đi qua **5 Cổng Tự động** trong `tools/build_scripts/ci_verify.gd` (chạy trên máy build/CI):

### Bước 1 — Đồng bộ UID (Bắt buộc sau khi AI sinh file)
```bash
godot --headless --path . --import
```
* Đảm bảo toàn bộ file `.gd`, `.tscn`, `.tres`, `.png`, `.glb` mới tạo đều có tệp `.uid` đồng bộ hợp lệ, 0 cảnh báo thiếu `uid://`.

### Bước 2 — Kiểm định Cú pháp & Strict Static Typing
* Chạy trình phân tích của Godot với dự án: toàn bộ 11 cờ cảnh báo ở mức `Error` (`RETURN_VALUE_DISCARDED`, `UNTYPED_DECLARATION`...) phải đạt **0 Errors**.

### Bước 3 — Kiểm định Dữ liệu & Tiếng Việt (`M-52`)
```bash
godot --headless --path . -s res://tools/data_validator/command_line.gd
```
* Kiểm tra đủ 14 JSON Schemas, 100% đường dẫn trong `registries/`, không có vòng lặp trong Quest/Dialogue, khớp placeholder `{...}` giữa `vi.po` và `en.po`, và 100% ký tự Tiếng Việt đều tồn tại trong Font.

### Bước 4 — Chạy Bộ Kiểm thử Tự động Headless (`M-51`)
```bash
godot --headless --path . -s res://tests/foundation/pool_stress.gd
godot --headless --path . -s res://tests/combat/damage_math.gd
godot --headless --path . -s res://tests/combat/pipeline_zero_alloc.gd
godot --headless --path . -s res://tests/integration/gameplay_loop.gd
godot --headless --path . -s res://tests/integration/persistence_atomic.gd
godot --headless --path . -s res://tests/benchmarks/memory_soak.gd
```
* Yêu cầu bắt buộc: **0 Leaks / 0 Orphan Nodes**, `pipeline_zero_alloc` = 0 cấp phát thừa trong vòng lặp 1000 đòn đánh, `Trail3D.clear_points()` sạch sẽ khi thu hồi Pool.

### Bước 5 — Xuất bản & Kiểm toán Hậu Build (`M-54`)
* **Lưu ý Xuất bản Shader Baker:** Không dùng cờ `--headless` khi xuất bản chính thức nếu bật Shader Baker (vì Shader Baker bỏ qua lúc chạy headless [5.4.6]); chạy qua môi trường có màn hình ảo (như `xvfb-run` trên Linux hoặc máy build Windows/macOS).
* Sau khi xuất ra `.pck` / `.aab`, chạy ngay công cụ kiểm toán:
  ```bash
  godot --headless --path . -s res://tools/release_auditor/package_inspector.gd -- --package=export_builds/android/aoiverse.aab
  ```
* **Tiêu chí Pass Release Tuyệt đối:**
  1. **0 tệp** thuộc `tools/*` hoặc `tests/*` tồn tại bên trong `.pck` / `.aab`.
  2. Dung lượng Base AAB `<= 150 MB` [7.1.2].
  3. Toàn bộ thư viện `.so` bên trong AAB căn lề **16 KB Page Size** đạt chuẩn Google Play (hạn chót 01/02/2027) và Target API 36 [3.4.9].
  4. Kiểm thử thực tế trên thiết bị Android RAM 3–4 GB chạy tối thiểu 30 phút ở cả chế độ `Mobile` và `GL Compatibility` (đạt `<= 33.3ms`, `<= 150 Draw Calls`, RAM `< 1.2 GB`, không treo khi Pause/Resume).
