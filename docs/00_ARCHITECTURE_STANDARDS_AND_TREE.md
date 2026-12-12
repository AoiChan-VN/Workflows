# 00. ARCHITECTURE STANDARDS, CONTRACTS, C++ SERVER LAWS & AAA PROJECT TREE
**DOCUMENT ID:** `STD-00` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)

> **CHỈ THỊ TỐI CAO CHO AI (SINGLE SOURCE OF TRUTH):** Tài liệu này là chuẩn mực gốc duy nhất về kiến trúc, cấu trúc thư mục, quy tắc đặt tên (DRY Naming Conventions), hệ thống hợp đồng giao tiếp (`Contracts`), luật bắt buộc dùng Godot C++ Servers và luật biên dịch Godot 4.7.2. Mọi tệp tài liệu (`TDD-01..04`, `GDD-01..04`) và mã nguồn trong dự án bắt buộc tuân thủ 100% các định danh và đường dẫn dưới đây.

---

## 1. LUẬT AUTOLOAD & QUY TẮC ĐẶT TÊN CHUẨN STUDIO AAA (GDSCRIPT 2.0)

### 1.1. Luật Chống Xung Đột Định Danh Autoload (Godot 4.7.2 Compiler Rule)
* **Nghiêm cấm dùng `class_name` cho Script Autoload:** Trong Godot 4.7.2, khi `GameEngine` đã được đăng ký trong `project.godot` dưới mục `[autoload]`, tệp `res://source/engine/kernel/game_engine.gd` **TUYỆT ĐỐI KHÔNG ĐƯỢC KHAI BÁO `class_name GameEngine`** (chỉ dùng `extends Node`), nếu không trình biên dịch sẽ báo lỗi xung đột định danh toàn cục (*Class hides a global script class*).
* **Duy nhất 1 Autoload:** Toàn bộ dự án chỉ có duy nhất `GameEngine` trong `[autoload]`. Mọi hệ thống con kế thừa `SubsystemContract` và đăng ký động thông qua `GameEngine.register_subsystem()`.

### 1.2. Quy Chuẩn Đặt Tên DRY & Hậu Tố Kiến Trúc (No Redundant Naming)
* **Cấm lặp tên thư mục cha:** File nằm trong `movement/` đặt tên là `flight_ability.gd` (`class_name FlightAbility`) và `ground_locomotion.gd` (`class_name GroundLocomotion`), cấm đặt `movement_ground_locomotion_controller.gd`.
* **Cấm từ rác & ghép đôi hậu tố:** Loại bỏ hoàn toàn `Manager`, `Controller`, `Helper`, `Handler`, `Utils`, và cấm ghép đôi hậu tố như `CapabilityComponent` hay `ProgressionComponent`.
* **Quy chuẩn PascalCase cho viết tắt:** Viết tắt 2–3 chữ cái dùng PascalCase chuẩn GDScript (`PsoPrewarmer`, `VfxPool`, `FloatingUiPool`, `EnemyAi`, `DebugProfilerHud`), cấm viết hoa toàn bộ (`PSOPrewarmer`).
* **Bảng Hậu Tố Chuẩn:**
  * `*Contract` (`SubsystemContract`, `PoolableContract`, `SaveableContract`, `CullableContract`): Lớp giao tiếp trừu tượng đặt tại `res://source/engine/contracts/`.
  * `*Subsystem` (`SignalSubsystem`, `ConfigSubsystem`, `PlatformSubsystem`, `MemorySubsystem`, `SaveSubsystem`, `LiveOpsSubsystem`, `ShaderPackSubsystem`, `SpatialCullingSubsystem`, `CatalogSubsystem`, `LocaleSubsystem`): Hệ thống dịch vụ lõi thuộc `GameEngine`.
  * `*Pool` (`ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`): Bể cấp phát tĩnh chuyên biệt.
  * `*Ability` / `*Trait` (`FlightAbility`, `BloodlineTrait`): Thành phần năng lực độc lập gắn rời cho thực thể.
  * `*Model` / `*State` (`PlayerModel`, `WorldState`): Cấu trúc dữ liệu & trạng thái thuần túy.
  * `*View` / `*Hud` / `*Modal` (`BootView`, `ShutdownView`, `CombatHud`, `DebugProfilerHud`, `EmoteWheel`, `InventoryView`, `LoreModal`, `SettingsView`, `ShaderPackModal`): Giao diện UI/UX.

---

## 2. LUẬT BẮT BUỘC SỬ DỤNG GODOT C++ LOW-LEVEL SERVERS (NO REINVENTING THE WHEEL)

Trước khi viết bất kỳ module mới nào bằng GDScript, AI **BẮT BUỘC** kiểm tra xem Godot 4.7.2 đã có C++ Server hoặc Node C++ lõi xử lý tác vụ đó chưa. Nếu có, bắt buộc gọi trực tiếp API C++ thay vì tự xây dựng lại từ đầu:

1. **`RenderingServer` (Thay thế hàng trăm `Node3D`/`MeshInstance3D` rời rạc):**
   * Đạn đạo (`Projectiles`), vật phẩm rơi số lượng lớn, thảm thực vật, đá vụn và bầy quái VAT **CẤM** tạo cây `Node3D` riêng lẻ cho từng thực thể khi có thể gom lô. Bắt buộc dùng **`RenderingServer.instance_create2()`**, **`RenderingServer.instance_set_transform()`**, **`MultiMesh`** (`multimesh_instance_set_transform`) và thuộc tính **`GeometryInstance3D.visibility_range_begin / end`** của C++ cho LOD/HLOD cảnh tĩnh.
   * Hiệu ứng hạt bắt buộc dùng **`GPUParticles3D`** (tính toán trên GPU), **CẤM** tự viết hệ thống hạt bằng mảng `Sprite3D`/`MeshInstance3D` cập nhật trong `_process()`.
2. **`PhysicsServer3D` (Thay thế `Area3D` / `RayCast3D` động & lọc va chạm thủ công):**
   * Mọi truy vấn va chạm tức thời (Hitbox quét vũ khí, kiểm tra độ cao mặt đất khi bay, tầm nhìn AI, dò mục tiêu Lock-on, lực hút Loot) bắt buộc dùng **`PhysicsServer3D.space_get_direct_state()`** (`intersect_shape()`, `intersect_ray()`) kết hợp `Shape3D` cấp phát sẵn (pre-allocated). **CẤM** spawn/free `Area3D` hoặc `RayCast3D` node trong lúc đang chơi.
   * Va chạm đạn đạo số lượng lớn ưu tiên **`PhysicsServer3D.area_create()`** trực tiếp không qua SceneTree Node.
   * Bắt buộc lọc va chạm bằng **Collision Layers & Masks Bitmask (Layers 1–8)** ở tầng C++, **CẤM** quét tất cả rồi kiểm tra `if body.is_in_group(...)` trong GDScript.
3. **`NavigationServer3D` (Chỉ dùng khi cần tìm đường vượt vật cản phức tạp):**
   * Giữ nguyên luật cấm `NavigationAgent3D` cho `CompanionActor` (bắt buộc dùng Rubber-Banding `FollowAnchor` + `Distance Warp`).
   * Với Boss/Quái ở địa hình nhiều vật cản cần tìm đường thực sự, bắt buộc gọi **`NavigationServer3D.map_get_path()`** (C++ A* + Funnel) với tần suất giới hạn (`2Hz–5Hz`), **CẤM** tự viết thuật toán A*, Dijkstra hay BFS bằng GDScript.
4. **`AudioServer` & `AudioStreamPolyphonic` (Thay thế quản lý âm thanh thủ công):**
   * Toàn bộ chỉnh âm lượng nhóm, Mute khi ẩn app, hiệu ứng dưới nước/choáng (`AudioEffectLowPassFilter`, `AudioEffectPitchShift`) phải thực hiện qua **Audio Buses (`Master`, `BGM`, `SFX`, `Voice`, `UI`) & DSP Effects của `AudioServer` C++**, **CẤM** viết vòng lặp `_process()` tự chỉnh volume từng `AudioStreamPlayer` để giả lập fade/filter.
   * Ưu tiên **`AudioStreamPolyphonic` / `AudioStreamPlaybackPolyphonic`** cho SFX lặp nhanh (bước chân, chém liên hoàn, nhặt đồ) để giảm số lượng Node thường trú.
5. **`TranslationServer`, `WorkerThreadPool` & `ResourceLoader`:**
   * **Đa ngôn ngữ ngắn:** Nạp `.po` vào **`TranslationServer`** C++ và dùng `tr()`, **CẤM** tự tạo `Dictionary` dịch chuỗi bằng GDScript cho UI/Catalog.
   * **Đa luồng:** Mọi tác vụ nén ZSTD, tính SHA-256, đóng gói save compaction (`WalStorage`) bắt buộc chạy qua **`WorkerThreadPool.add_task()`**, **CẤM** tự tạo `Thread.new()` rời rạc hoặc nén đồng bộ gây khựng Main Thread.
   * **Nạp vùng bất đồng bộ:** Chuyển vùng bắt buộc dùng **`ResourceLoader.load_threaded_request()`** + **`load_threaded_get_status()`**.
6. **`AnimationTree`, `SceneTreeTween` & `DisplayServer`:**
   * Pha trộn hoạt ảnh dùng **`AnimationTree`** (C++ StateMachine / BlendSpace), **CẤM** xoay xương `Skeleton3D` thủ công bằng GDScript cho chuyển động thông thường.
   * Hiệu ứng chuyển tiếp ngắn (UI popup, rung nhẹ, hit-flash shader) dùng **`create_tween()`** (C++ `Tween`).
   * Đọc tai thỏ/màn hình/cảm biến luôn qua **`DisplayServer`** (`get_display_safe_area()`, `screen_get_refresh_rate()`) và **`Input`** C++.

---

## 3. HỆ THỐNG HỢP ĐỒNG GIAO TIẾP (`res://source/engine/contracts/`)

Để tầng `res://source/engine/` tái sử dụng 100% cho bất kỳ game nào mà không phụ thuộc vào `res://source/gameplay/`, mọi tương tác giữa Engine và Gameplay đều đi qua **4 Lớp Hợp Đồng Trừu Tượng**:

```gdscript
# 1. res://source/engine/contracts/subsystem_contract.gd
class_name SubsystemContract
extends Node

func on_subsystem_init() -> void:
	pass

func on_subsystem_ready() -> void:
	pass

func on_subsystem_shutdown() -> void:
	pass
```

```gdscript
# 2. res://source/engine/contracts/poolable_contract.gd
class_name PoolableContract
extends Node3D

signal pool_return_requested(instance: PoolableContract)

var _pool_active: bool = false

func is_pool_active() -> bool:
	return _pool_active

func on_pool_acquire(_spawn_context: Dictionary) -> void:
	_pool_active = true
	visible = true
	process_mode = Node.PROCESS_MODE_INHERIT

func on_pool_release() -> void:
	_pool_active = false
	visible = false
	process_mode = Node.PROCESS_MODE_DISABLED

func request_return_to_pool() -> void:
	if _pool_active:
		pool_return_requested.emit(self)
```

```gdscript
# 3. res://source/engine/contracts/saveable_contract.gd
class_name SaveableContract
extends RefCounted

const CURRENT_SCHEMA_VERSION: int = 1

func get_save_key() -> String:
	return ""

func serialize_state() -> Dictionary:
	return {"schema_version": CURRENT_SCHEMA_VERSION}

func deserialize_state(raw_data: Dictionary) -> void:
	var ver: int = int(raw_data.get("schema_version", 1))
	var migrated: Dictionary = migrate_save_data(raw_data, ver)
	_apply_migrated_state(migrated)

func migrate_save_data(data: Dictionary, _from_version: int) -> Dictionary:
	return data

func _apply_migrated_state(_data: Dictionary) -> void:
	pass
```

```gdscript
# 4. res://source/engine/contracts/cullable_contract.gd
class_name CullableContract
extends Node3D

func on_culling_visibility_changed(_is_visible: bool) -> void:
	pass
```

---

## 4. MÃ NGUỒN `game_engine.gd` CHUẨN XÁC (KHÔNG `class_name`)

```gdscript
# res://source/engine/kernel/game_engine.gd
# LƯU Ý: Tệp này là Autoload duy nhất trong project.godot -> CẤM thêm class_name!
extends Node

static var _instance: Node = null
var _subsystems: Dictionary[Script, SubsystemContract] = {}
var _ordered_list: Array[SubsystemContract] = []

func _enter_tree() -> void:
	if _instance != null and _instance != self:
		queue_free()
		return
	_instance = self

static func register_subsystem(subsystem_script: Script) -> SubsystemContract:
	if _instance == null or subsystem_script == null:
		return null
	if _instance._subsystems.has(subsystem_script):
		return _instance._subsystems[subsystem_script]
	var instance: SubsystemContract = subsystem_script.new() as SubsystemContract
	if instance == null:
		push_error("GameEngine: Script must extend SubsystemContract: %s" % subsystem_script.resource_path)
		return null
	var global_sym: StringName = subsystem_script.get_global_name()
	instance.name = global_sym if not global_sym.is_empty() else StringName(subsystem_script.resource_path.get_file().get_basename())
	_instance.add_child(instance)
	_instance._subsystems[subsystem_script] = instance
	_instance._ordered_list.append(instance)
	instance.on_subsystem_init()
	return instance

static func has_subsystem(subsystem_script: Script) -> bool:
	if _instance == null:
		return false
	return _instance._subsystems.has(subsystem_script)

static func get_subsystem(subsystem_script: Script) -> SubsystemContract:
	if _instance == null:
		return null
	return _instance._subsystems.get(subsystem_script, null)

static func finalize_subsystem_bindings() -> void:
	if _instance == null:
		return
	for sub: SubsystemContract in _instance._ordered_list:
		sub.on_subsystem_ready()

static func shutdown_all_subsystems() -> void:
	if _instance == null:
		return
	for i: int in range(_instance._ordered_list.size() - 1, -1, -1):
		var sub: SubsystemContract = _instance._ordered_list[i]
		if is_instance_valid(sub):
			sub.on_subsystem_shutdown()
			sub.queue_free()
	_instance._ordered_list.clear()
	_instance._subsystems.clear()
```

---

## 5. BẢN ĐỒ CÂY THƯ MỤC CHUẨN STUDIO AAA (`res://`)

```text
res://
├── llms.txt                                     [Chỉ mục gốc cho AI]
├── project.godot                                [Duy nhất 1 Autoload: GameEngine + Physics Layers]
├── default_bus_layout.tres                      [Audio Buses: Master -> BGM, SFX, Voice, UI]
├── .github/workflows/auto-context.yml           [Auto-bundle docs -> AOI_CONTEXT.md]
│
├── docs/                                        [Tài liệu TDD (engine/) & GDD (gameplay/)]
│   ├── 00_ARCHITECTURE_STANDARDS_AND_TREE.md    (Chuẩn mực gốc, Contracts, C++ Server Laws & Project Tree)
│   ├── AI_FULL_CONTEXT.md                       (Bản gộp tự động toàn bộ tài liệu)
│   ├── engine/
│   │   ├── 01_KERNEL_AND_SUBSYSTEMS.md
│   │   ├── 02_MEMORY_POOLS_AND_LEVELDB.md
│   │   ├── 03_CULLING_MULTIMESH_AND_SHADERS.md
│   │   └── 04_LIVEOPS_AND_DATA_PIPELINE.md
│   └── gameplay/
│       ├── 01_LOCOMOTION_AND_MODULAR_FLIGHT.md
│       ├── 02_DATA_DRIVEN_COMBAT_AND_AI.md
│       ├── 03_COMPANION_BLOODLINE_AND_GEAR.md
│       └── 04_MOBILE_UI_HUD_AND_FULL_SETTINGS.md
│
├── assets/                                      [100% TÀI NGUYÊN NGHỆ THUẬT - TÁCH RỜI CODE]
│   ├── characters/
│   ├── environments/
│   ├── vegetation/
│   ├── items/
│   ├── liquids/
│   ├── vfx/
│   ├── shaders/                                 (toon_mobile.gdshader, vegetation_wind.gdshader, stylized_water.gdshader)
│   ├── audio/
│   └── fonts/
│
├── data/                                        [100% DỮ LIỆU TĨNH & BẢN ĐỊA HÓA]
│   ├── schemas/                                 (items.json, skills.json, species.json, actors.json, mounts.json, companions.json, status_effects.json, live_ops.json)
│   └── locales/                                 (vi/, en/ -> strings/*.po & lore/**/*.bbcode)
│
└── source/                                      [MÃ NGUỒN PHÂN TÁCH ENGINE VS GAMEPLAY]
    ├── main.tscn/.gd                            [Điểm khởi chạy duy nhất + Boot Orchestrator]
    │
    ├── engine/                                  [TẦNG 1: CORE ENGINE FRAMEWORK TÁI SỬ DỤNG 100%]
    │   ├── contracts/                           [Hợp đồng giao tiếp trừu tượng]
    │   │   ├── subsystem_contract.gd            (class_name SubsystemContract)
    │   │   ├── poolable_contract.gd             (class_name PoolableContract)
    │   │   ├── saveable_contract.gd             (class_name SaveableContract)
    │   │   └── cullable_contract.gd             (class_name CullableContract)
    │   ├── kernel/                              [Điều phối lõi, Vòng đời & Âm thanh]
    │   │   ├── game_engine.gd                   (Autoload duy nhất - KHÔNG class_name)
    │   │   ├── signal_subsystem.gd              (class_name SignalSubsystem)
    │   │   ├── config_subsystem.gd              (class_name ConfigSubsystem)
    │   │   ├── platform_subsystem.gd            (class_name PlatformSubsystem)
    │   │   └── audio_pool.gd                    (class_name AudioPool)
    │   ├── memory/                              [Quản lý RAM 2 tầng & Dynamic Resolution]
    │   │   └── memory_subsystem.gd              (class_name MemorySubsystem)
    │   ├── storage/                             [Lưu trữ cục bộ LevelDB WAL/ZSTD Async]
    │   │   ├── wal_storage.gd                   (class_name WalStorage)
    │   │   └── save_subsystem.gd                (class_name SaveSubsystem)
    │   ├── live_ops/                            [Cập nhật nóng Fail-Safe & Web tĩnh]
    │   │   └── live_ops_subsystem.gd            (class_name LiveOpsSubsystem)
    │   ├── rendering/                           [Đồ họa Mobile, PSO Cache, VFX, ShaderPack & MultiMesh]
    │   │   ├── pso_prewarmer.gd                 (class_name PsoPrewarmer)
    │   │   ├── vfx_pool.gd                      (class_name VfxPool)
    │   │   ├── environment_fx.gd                (class_name EnvironmentFx)
    │   │   ├── multimesh_scatter.gd             (class_name MultiMeshScatter)
    │   │   └── shader_pack_subsystem.gd         (class_name ShaderPackSubsystem)
    │   └── spatial/                             [Lưới lọc hiển thị không gian 32x32m O(1)]
    │       └── spatial_culling_subsystem.gd     (class_name SpatialCullingSubsystem)
    │
    └── gameplay/                                [TẦNG 2: LOGIC GAMEPLAY ACTION-RPG]
        ├── catalog/                             [Kho dữ liệu, Kiểm định & Đa ngôn ngữ]
        │   ├── catalog_subsystem.gd             (class_name CatalogSubsystem)
        │   ├── catalog_validator.gd             (class_name CatalogValidator)
        │   └── locale_subsystem.gd              (class_name LocaleSubsystem)
        ├── world/                               [Thế giới thống nhất & Region Streaming]
        │   ├── world_state.gd                   (class_name WorldState)
        │   └── valley_region.tscn
        ├── movement/                            [Vận động mặt đất & Năng lực Bay độc lập]
        │   ├── ground_locomotion.gd             (class_name GroundLocomotion)
        │   └── flight_ability.gd                (class_name FlightAbility)
        ├── combat/                              [Chiến đấu hướng dữ liệu 60Hz + PhysicsServer3D]
        │   ├── combat_loop.gd                   (class_name CombatLoop)
        │   ├── combat_formulas.gd               (class_name CombatFormulas)
        │   ├── status_effect.gd                 (class_name StatusEffect)
        │   └── actor_pool.gd                    (class_name ActorPool)
        ├── actors/                              [Thực thể 3D, Camera & Trí tuệ nhân tạo]
        │   ├── action_camera.gd                 (class_name ActionCamera)
        │   ├── combat_actor.gd                  (class_name CombatActor)
        │   ├── enemy_ai.gd                      (class_name EnemyAi)
        │   ├── swarm_multimesh.gd               (class_name SwarmMultiMesh)
        │   └── loot_drop.gd                     (class_name LootDrop)
        ├── companions/                          [Thú cưng, Linh sủng & Huyết mạch]
        │   ├── companion_actor.gd               (class_name CompanionActor)
        │   ├── companion_pool.gd                (class_name CompanionPool)
        │   └── bloodline_trait.gd               (class_name BloodlineTrait)
        ├── progression/                         [Chỉ số, Trang bị 8 ô & Túi đồ]
        │   └── player_model.gd                  (class_name PlayerModel)
        └── ui/                                  [Giao diện Mobile 2026-2027 & Safe Area]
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

## 6. MA TRẬN COLLISION LAYERS CHUẨN (LAYERS 1–8)

| Layer Bit | Tên Layer | Mục đích & Tương tác |
| :--- | :--- | :--- |
| `1` (`1 << 0`) | `Terrain` | Địa hình tĩnh, vách núi, tường thành, sàn đứng (`GroundLocomotion` & `ActionCamera`). |
| `2` (`1 << 1`) | `PlayerBody` | Thân nhân vật chính (`CharacterBody3D`), va chạm với `Terrain` (Layer 1). |
| `3` (`1 << 2`) | `EnemyBody` | Thân quái vật / Boss (`CombatActor`), va chạm `Terrain` (1) + đẩy nhẹ nhau. |
| `4` (`1 << 3`) | `PlayerHurtbox` | Vùng nhận sát thương của Player (lọc bởi `EnemyHitbox`). |
| `5` (`1 << 4`) | `EnemyHurtbox` | Vùng nhận sát thương của Quái/Boss (lọc bởi `CombatLoop` query). |
| `6` (`1 << 5`) | `LootSensor` | Cảm biến hút vật phẩm rơi (chỉ tương tác với Player/Companion). |
| `7` (`1 << 6`) | `Interactable` | NPC thoại, Cổng chuyển vùng, Rương kho báu. |
| `8` (`1 << 7`) | `CameraOccluder` | Vật cản làm Camera thu gần (`ActionCamera`). |
