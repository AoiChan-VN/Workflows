# MASTER CONTEXT (TDD + GDD)
Generated automatically from docs/engine/ and docs/gameplay/. Do not edit directly.

================================================================================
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


================================================================================
# TDD-01: CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `TDD-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)
**MODULE PATH:** `res://source/engine/kernel/` | **REUSABILITY:** 100% Game-Agnostic Core Framework | **DEPENDENCIES:** `STD-00`

> **CHỈ THỊ BẮT BUỘC CHO AI:** Toàn bộ thư mục `res://source/engine/` là **Hạ tầng Engine lõi tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **TUYỆT ĐỐI KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic, tên biến hay dữ liệu đặc thù nào của trò chơi hiện tại (không tên chiêu thức, không tên quái vật, không logic túi đồ hay hệ thống bay). Khi sao chép `res://source/engine/` sang một dự án game mới, toàn bộ hạ tầng này phải biên dịch và chạy ngay lập tức mà không cần sửa đổi. Mọi giao tiếp giữa `Engine` và `Gameplay` phải đi qua các hợp đồng trong `res://source/engine/contracts/`.

---

## 1. TỆP CẤU HÌNH `project.godot` CHUẨN PRODUCTION MOBILE

AI phải khởi tạo tệp `res://project.godot` với chính xác các tham số tối ưu phần cứng di động và bật sẵn các cờ quan trọng (`physics_interpolation`, `use_occlusion_culling`, `shader_globals`, `enable_gyroscope`, và **duy nhất 1 Autoload `GameEngine`**):

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameEngine="*res://source/engine/kernel/game_engine.gd"

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6

[input_devices]
pointing/emulate_touch_from_mouse=true
sensors/enable_gyroscope=true
sensors/enable_accelerometer=true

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

---

## 2. LUẬT THÉP KỸ THUẬT & CHỐT CHẶN BIÊN DỊCH GODOT 4.7.2

Mọi tệp mã nguồn `.gd` trong toàn bộ dự án (cả `engine/` và `gameplay/`) phải tuân thủ 8 luật thép sau để vượt qua trình biên dịch Godot 4.7.2 với **0 Errors & 0 Warnings**:

1. **100% Pure Offline Singleplayer Mobile:**
   * Cấm tạo `dedicated.tscn`, cấm cấu hình export Windows/Linux/macOS, cấm dùng `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer` hay bất kỳ RPC mạng nào. Game vận hành 100% độc lập kể cả khi bật chế độ máy bay.
2. **Nghiêm Cấm Lạm Dụng Autoload & Cấm `class_name` Trên Autoload:**
   * Duy nhất `GameEngine` được phép nằm trong `[autoload]` của `project.godot`.
   * Trong Godot 4.7.2, tệp `game_engine.gd` **TUYỆT ĐỐI KHÔNG ĐƯỢC KHAI BÁO `class_name GameEngine`** (chỉ viết `extends Node`), nếu không trình biên dịch sẽ báo lỗi xung đột định danh toàn cục (*Class hides a global script class*).
   * Mọi hệ thống con đều kế thừa `SubsystemContract` và đăng ký qua `GameEngine.register_subsystem()`.
3. **Zero-Runtime-Allocation (Cấm cấp phát rác lúc đang chơi):**
   * Tuyệt đối cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` bên trong vòng lặp gameplay (`_process`, `_physics_process`, hệ thống chiến đấu, AI, nhặt đồ, di chuyển). Mọi đối tượng động phải lấy từ 5 bể chuyên biệt (`Pools`).
4. **100% Static Typing (Định kiểu tĩnh tuyệt đối):**
   * Mọi biến cục bộ, biến thành viên, tham số và kiểu trả về phải khai báo tường minh kiểu dữ liệu (`var items: Array[Dictionary] = []`, `var lookup: Dictionary[StringName, Variant] = {}`).
   * Mọi ID tra cứu (kỹ năng, vật phẩm, VFX, âm thanh, loài sinh vật) bắt buộc dùng `StringName` (`&"id_name"`) để so sánh địa chỉ bộ nhớ `O(1)`.
5. **Chống Lỗi Chia Số Nguyên (`INTEGER_DIVISION`):**
   * Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tính tỷ lệ/phần trăm.
6. **Hashing Chuẩn Godot 4.7.2:**
   * Bắt buộc sử dụng `HashingContext` (`HASH_SHA256` hoặc `HASH_MD5`) + `.hex_encode()`, cấm gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
7. **An Toàn Vector3 & `Basis.looking_at()`:**
   * Luôn kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at(dir, Vector3.UP)`.
8. **Chống Trùng Tên Thuộc Tính Node & Chuẩn Mobile Renderer:**
   * Không đặt tên biến cục bộ là `name`, `position`, `rotation`, `scale`, `visible`, `owner` trong lớp kế thừa `Node`.
   * Chỉ sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode=0`) cho thanh trượt Render Scale; cấm dùng MSAA 8x, FSR2 hay MetalFX trên Mobile Renderer.

---

## 3. KIẾN TRÚC `GameEngine` & `SubsystemContract` (`res://source/engine/kernel/`)

### 3.1. Vòng Đời 3 Pha Đồng Bộ Của `SubsystemContract`
Tất cả hệ thống con kế thừa từ `SubsystemContract` (`res://source/engine/contracts/subsystem_contract.gd`) đều tuân thủ vòng đời 3 pha nghiêm ngặt:
1. `on_subsystem_init() -> void`: Khởi tạo cấu trúc nội bộ, mở kết nối ổ đĩa, cấp phát bộ nhớ tĩnh.
2. `on_subsystem_ready() -> void`: Đăng ký lắng nghe tín hiệu từ `SignalSubsystem` sau khi toàn bộ các Subsystem khác đã được khởi tạo xong.
3. `on_subsystem_shutdown() -> void`: Xả dữ liệu lần cuối xuống đĩa và giải phóng bộ nhớ theo thứ tự ngược lại (`LIFO` — hệ thống khởi tạo sau cùng sẽ tắt đầu tiên).

### 3.2. Chuỗi Khởi Động 6 Pha Tại `BootView` (`BOOT-TIME FULL PRE-ALLOCATION`)
Khi `res://source/main.tscn` chạy lên, `GameEngine` điều phối quá trình nạp 100% tài nguyên thường trú vào RAM qua **6 pha tuần tự**, cập nhật thanh tiến trình thực tế trên `BootView`:

* **Pha 1 (`0% -> 15%`) — `ConfigSubsystem` & `SignalSubsystem`:**
  * Nạp `user://config/preferences.cfg` qua `ConfigFile`. Nếu chưa tồn tại, tự động khảo sát phần cứng thiết bị (tần số quét màn hình `DisplayServer.screen_get_refresh_rate()`, số nhân CPU `OS.get_processor_count()`) để thiết lập Preset tối ưu.
* **Pha 2 (`15% -> 35%`) — `LiveOpsSubsystem` (Fail-Safe CDN):**
  * Kiểm tra cờ `hot_update_enabled` trong `res://data/schemas/live_ops.json`. Nếu bật và có kết nối mạng, đối chiếu `version.json` trên Cloudflare Pages / GitHub Pages, tải và mount `user://patches/active_patch.pck`. Nếu Offline hoặc tắt tính năng -> Bỏ qua trong `< 5ms`, tuyệt đối không chặn game.
* **Pha 3 (`35% -> 50%`) — `SaveSubsystem` (LevelDB WAL + ZSTD):**
  * Mở `WalStorage` tại `user://saves/slot_0/`, nạp `profile.sst` & `world_delta.sst`, chạy lại (`Replay`) nhật ký `active.wal` để phục hồi tiến trình đến mili-giây cuối cùng.
* **Pha 4 (`50% -> 65%`) — `CatalogSubsystem` & `LocaleSubsystem`:**
  * Nạp 100% tệp JSON thông số cân bằng (`items`, `skills`, `species`, `actors`, `mounts`, `companions`, `status_effects`) vào bộ nhớ `O(1)`.
  * Nạp tệp chuỗi ngắn (`.po`) của ngôn ngữ đang chọn vào `TranslationServer` C++.
* **Pha 5 (`65% -> 80%`) — `PsoPrewarmer`:**
  * Gắn toàn bộ `Material` chứa `.gdshader` lên các `QuadMesh` ẩn và render qua 2 khung hình để ép GPU Driver biên dịch sẵn 100% mã máy Shader.
* **Pha 6 (`80% -> 100%`) — Cấp Phát Tĩnh 5 Bể Đối Tượng Chuyên Biệt:**
  * Cấp phát theo từng mẻ (batch) mỗi khung hình để UI không bị đứng hình: `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`.
  * Sau khi đạt `100%`, gọi `GameEngine.finalize_subsystem_bindings()` và mở khóa giao diện người chơi.
---

## 4. TÁCH BIỆT TẦN SỐ MÔ PHỎNG & HIỂN THỊ (`DECOUPLED 60Hz PHYSICS / 60-90-120Hz RENDER`)

1. **Nguyên Lý Vận Hành Chống Nóng Máy Mobile (Chuẩn Genshin Impact / ZZZ / PUBG Mobile):**
   * **Vòng Lặp Vật Lý & Chiến Đấu (`Physics & Combat Tick`):** Luôn khóa cố định ở **`60Hz` (`16.67ms/tick`)** thông qua `Engine.physics_ticks_per_second = 60`. Việc giữ cố định 60Hz cho tính toán vật lý giúp kết quả kiểm tra va chạm Hitbox, cửa sổ Phản đòn (`Parry Window 0.15s`) và khung hình bất tử (`I-Frames`) chính xác 100% trên mọi thiết bị, đồng thời ngăn CPU quá nhiệt (Thermal Throttling) khi chơi lâu.
   * **Tần Số Quét Hiển Thị (`Render FPS`):** Tách rời hoàn toàn khỏi Physics Tick. Người chơi có thể tùy chọn **`30 FPS` / `60 FPS` / `90 FPS` / `120 FPS`** trong `SettingsView`. Hệ thống kiểm tra tần số quét tối đa của màn hình (`DisplayServer.screen_get_refresh_rate()`) và tự động ẩn các mức FPS cao hơn giới hạn phần cứng của điện thoại.
   * **Nội Suy Vật Lý (`Physics Interpolation`):** Kích hoạt `common/physics_interpolation=true` trong `project.godot` để bộ kết xuất tự động nội suy vị trí và góc xoay giữa các bước mô phỏng 60Hz lên màn hình 90Hz/120Hz mượt mà tuyệt đối mà không tốn thêm tải CPU.

---

## 5. VÒNG ĐỜI THIẾT BỊ MOBILE (`PlatformSubsystem`)

`PlatformSubsystem` (`res://source/engine/kernel/platform_subsystem.gd`) kiểm soát toàn bộ tín hiệu hệ điều hành Android và iOS (`_notification(what: int)`):

1. **Tình Huống 1 — Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):**
   * **Hành vi thực tế:** Người chơi bấm nút Home, vuốt thanh điều hướng để chuyển sang lướt Web, xem phim, nghe điện thoại hoặc khóa màn hình.
   * **Hành động của Engine:**
     * Đặt `_is_suspended = true`, tạm dừng vòng lặp mô phỏng (`get_tree().paused = true`) và tắt tiếng tổng (`AudioServer.set_bus_mute(0, true)`) để không phát nhạc nền đè lên ứng dụng khác và tiết kiệm pin tối đa.
     * Kích hoạt lưu Checkpoint an toàn xuống ổ đĩa (`SaveSubsystem.checkpoint_flush()`) phòng trường hợp sau đó người chơi vuốt tắt hẳn app từ trình đa nhiệm.
     * **NGHIÊM CẤM giải phóng RAM hay xóa Pool.** Khi người chơi quay lại game (`NOTIFICATION_APPLICATION_RESUMED` / `FOCUS_IN`), mở lại tiếng và bỏ tạm dừng ngay lập tức tại đúng khung hình cũ (`0s` chờ đợi).
2. **Tình Huống 2 — Nút Back Hệ Thống Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):**
   * Không tắt ngang ứng dụng; phát tín hiệu `exit_confirmation_requested` qua `SignalSubsystem` để mở hộp thoại xác nhận *"Bạn có muốn lưu tiến trình và thoát trò chơi không?"*.
3. **Tình Huống 3 — Thoát Hẳn Trò Chơi (`NOTIFICATION_WM_CLOSE_REQUEST` / Xác Nhận Thoát):**
   * Chặn tắt ngang bằng `get_tree().set_auto_accept_quit(false)`.
   * Hiển thị lớp phủ khóa toàn màn hình `ShutdownView` với thông báo: *"Đang lưu tiến trình và đóng trò chơi an toàn, vui lòng không tắt nguồn..."*.
   * Chạy tuần tự 4 bước có thanh tiến trình: Dừng mô phỏng (25%) -> Đồng bộ `WorldState` vào `SaveSubsystem` (50%) -> Nén ZSTD, ghi Atomic Rename & đóng File Handle (85%) -> Gọi `GameEngine.shutdown_all_subsystems()` giải phóng RAM tuần tự (100%) -> Gọi `get_tree().quit()`.

---

## 6. MÃ NGUỒN PRODUCTION ĐẦY ĐỦ (`res://source/engine/kernel/`)

### 6.1. `signal_subsystem.gd` (Kênh Tín Hiệu Trung Tâm — 0 Cấp Phát Rác)
```gdscript
# res://source/engine/kernel/signal_subsystem.gd
class_name SignalSubsystem
extends SubsystemContract

@warning_ignore("unused_signal")
signal sync_state_before_save
@warning_ignore("unused_signal")
signal exit_confirmation_requested
@warning_ignore("unused_signal")
signal render_distance_changed(new_radius_chunks: int)
@warning_ignore("unused_signal")
signal vfx_quality_changed(quality_tier: int)
@warning_ignore("unused_signal")
signal damage_number_requested(world_pos: Vector3, amount: int, is_crit: bool, tag_key: StringName)
@warning_ignore("unused_signal")
signal hit_stop_triggered(duration_sec: float, time_scale: float)
@warning_ignore("unused_signal")
signal speech_bubble_requested(target_node: Node3D, text_key: StringName, duration_sec: float)
```

### 6.2. `config_subsystem.gd` (Quản Lý Cấu Hình Đồ Họa, Điều Khiển, Gyroscope & Âm Thanh)
```gdscript
# res://source/engine/kernel/config_subsystem.gd
class_name ConfigSubsystem
extends SubsystemContract

const CONFIG_DIR: String = "user://config/"
const CONFIG_PATH: String = "user://config/preferences.cfg"

var _cfg: ConfigFile = ConfigFile.new()

# Graphics Settings
var quality_preset: int = 1          # 0: Smooth, 1: Balanced, 2: HD, 3: Ultra, 4: Custom
var target_fps: int = 60             # 30, 60, 90, 120
var render_scale: float = 0.85       # 0.60 -> 1.00
var anti_aliasing: int = 1           # 0: Off, 1: FXAA, 2: MSAA 2x, 3: MSAA 4x
var shadow_quality: int = 2          # 0: Off, 1: Low (1024), 2: Med (2048), 3: High (4096)
var chunk_render_distance: int = 4   # 1 -> Max World Chunks (Hard cap 16)
var vfx_quality: int = 2             # 0: Off, 1: Low, 2: Medium, 3: High
var show_pet_nametag: bool = true
var brightness: float = 1.0
var drs_enabled: bool = true

# Controls & Gyro Settings
var joystick_fixed: bool = false
var camera_sensitivity: float = 1.0
var lock_on_assist_percent: float = 0.65
var camera_assist_speed: float = 0.50
var flight_gyro_enabled: bool = true
var flight_gyro_sensitivity: float = 1.0

# Audio Settings
var master_volume: float = 1.0
var bgm_volume: float = 0.8
var sfx_volume: float = 1.0
var voice_volume: float = 1.0
var ui_sfx_enabled: bool = true

# System
var language_code: String = "vi"

func on_subsystem_init() -> void:
	if not DirAccess.dir_exists_absolute(CONFIG_DIR):
		DirAccess.make_dir_recursive_absolute(CONFIG_DIR)
	load_preferences()
	apply_all_settings()

func load_preferences() -> void:
	if _cfg.load(CONFIG_PATH) != OK:
		save_preferences()
		return
	quality_preset = int(_cfg.get_value("graphics", "quality_preset", 1))
	target_fps = int(_cfg.get_value("graphics", "target_fps", 60))
	render_scale = float(_cfg.get_value("graphics", "render_scale", 0.85))
	anti_aliasing = int(_cfg.get_value("graphics", "anti_aliasing", 1))
	shadow_quality = int(_cfg.get_value("graphics", "shadow_quality", 2))
	chunk_render_distance = clampi(int(_cfg.get_value("graphics", "chunk_render_distance", 4)), 1, 16)
	vfx_quality = int(_cfg.get_value("graphics", "vfx_quality", 2))
	show_pet_nametag = bool(_cfg.get_value("graphics", "show_pet_nametag", true))
	brightness = float(_cfg.get_value("graphics", "brightness", 1.0))
	drs_enabled = bool(_cfg.get_value("graphics", "drs_enabled", true))

	joystick_fixed = bool(_cfg.get_value("controls", "joystick_fixed", false))
	camera_sensitivity = float(_cfg.get_value("controls", "camera_sensitivity", 1.0))
	lock_on_assist_percent = float(_cfg.get_value("controls", "lock_on_assist_percent", 0.65))
	camera_assist_speed = float(_cfg.get_value("controls", "camera_assist_speed", 0.50))
	flight_gyro_enabled = bool(_cfg.get_value("controls", "flight_gyro_enabled", true))
	flight_gyro_sensitivity = float(_cfg.get_value("controls", "flight_gyro_sensitivity", 1.0))

	master_volume = float(_cfg.get_value("audio", "master_volume", 1.0))
	bgm_volume = float(_cfg.get_value("audio", "bgm_volume", 0.8))
	sfx_volume = float(_cfg.get_value("audio", "sfx_volume", 1.0))
	voice_volume = float(_cfg.get_value("audio", "voice_volume", 1.0))
	ui_sfx_enabled = bool(_cfg.get_value("audio", "ui_sfx_enabled", true))

	language_code = str(_cfg.get_value("system", "language_code", "vi"))

func save_preferences() -> void:
	_cfg.set_value("graphics", "quality_preset", quality_preset)
	_cfg.set_value("graphics", "target_fps", target_fps)
	_cfg.set_value("graphics", "render_scale", render_scale)
	_cfg.set_value("graphics", "anti_aliasing", anti_aliasing)
	_cfg.set_value("graphics", "shadow_quality", shadow_quality)
	_cfg.set_value("graphics", "chunk_render_distance", chunk_render_distance)
	_cfg.set_value("graphics", "vfx_quality", vfx_quality)
	_cfg.set_value("graphics", "show_pet_nametag", show_pet_nametag)
	_cfg.set_value("graphics", "brightness", brightness)
	_cfg.set_value("graphics", "drs_enabled", drs_enabled)

	_cfg.set_value("controls", "joystick_fixed", joystick_fixed)
	_cfg.set_value("controls", "camera_sensitivity", camera_sensitivity)
	_cfg.set_value("controls", "lock_on_assist_percent", lock_on_assist_percent)
	_cfg.set_value("controls", "camera_assist_speed", camera_assist_speed)
	_cfg.set_value("controls", "flight_gyro_enabled", flight_gyro_enabled)
	_cfg.set_value("controls", "flight_gyro_sensitivity", flight_gyro_sensitivity)

	_cfg.set_value("audio", "master_volume", master_volume)
	_cfg.set_value("audio", "bgm_volume", bgm_volume)
	_cfg.set_value("audio", "sfx_volume", sfx_volume)
	_cfg.set_value("audio", "voice_volume", voice_volume)
	_cfg.set_value("audio", "ui_sfx_enabled", ui_sfx_enabled)

	_cfg.set_value("system", "language_code", language_code)
	_cfg.save(CONFIG_PATH)

func apply_all_settings() -> void:
	var max_hw_hz: int = int(DisplayServer.screen_get_refresh_rate())
	if max_hw_hz <= 0:
		max_hw_hz = 60
	Engine.max_fps = mini(target_fps, max_hw_hz)

	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = render_scale
		vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA if anti_aliasing == 1 else Viewport.SCREEN_SPACE_AA_DISABLED
		if anti_aliasing == 2:
			vp.msaa_3d = Viewport.MSAA_2X
		elif anti_aliasing == 3:
			vp.msaa_3d = Viewport.MSAA_4X
		else:
			vp.msaa_3d = Viewport.MSAA_DISABLED

	AudioServer.set_bus_volume_db(0, linear_to_db(maxf(0.0001, master_volume)))
	TranslationServer.set_locale(language_code)
```

### 6.3. `platform_subsystem.gd` (Quản Lý Vòng Đời Android / iOS)
```gdscript
# res://source/engine/kernel/platform_subsystem.gd
class_name PlatformSubsystem
extends SubsystemContract

signal app_suspended
signal app_resumed
signal shutdown_started(status_message: String)
signal shutdown_progress(percent: float, status_message: String)
var _is_suspended: bool = false
var _is_shutting_down: bool = false
func on_subsystem_init() -> void:
get_tree().set_auto_accept_quit(false)
func _notification(what: int) -> void:
match what:
NOTIFICATION_APPLICATION_PAUSED, NOTIFICATION_APPLICATION_FOCUS_OUT:
_handle_background_suspend()
NOTIFICATION_APPLICATION_RESUMED, NOTIFICATION_APPLICATION_FOCUS_IN:
_handle_foreground_resume()
NOTIFICATION_WM_GO_BACK_REQUEST:
if not _is_shutting_down:
var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
if sig != null:
sig.exit_confirmation_requested.emit()
NOTIFICATION_WM_CLOSE_REQUEST:
request_graceful_shutdown()
func _handle_background_suspend() -> void:
if _is_suspended or _is_shutting_down:
return
_is_suspended = true
get_tree().paused = true
AudioServer.set_bus_mute(0, true)
app_suspended.emit()
var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
if sig != null:
sig.sync_state_before_save.emit()
var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
if save_sys != null:
save_sys.checkpoint_flush()
func _handle_foreground_resume() -> void:
if not _is_suspended or _is_shutting_down:
return
_is_suspended = false
AudioServer.set_bus_mute(0, false)
get_tree().paused = false
app_resumed.emit()
func request_graceful_shutdown() -> void:
if _is_shutting_down:
return
_is_shutting_down = true
shutdown_started.emit("Đang lưu tiến trình và đóng trò chơi an toàn...")
await get_tree().process_frame
shutdown_progress.emit(25.0, "Đang tạm dừng mô phỏng thế giới...")
get_tree().paused = true
await get_tree().process_frame
shutdown_progress.emit(50.0, "Đang đồng bộ dữ liệu nhân vật và thế giới...")
var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
if sig != null:
sig.sync_state_before_save.emit()
await get_tree().process_frame
shutdown_progress.emit(85.0, "Đang nén ZSTD và ghi an toàn xuống bộ nhớ...")
var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
if save_sys != null:
save_sys.finalize_and_close()
await get_tree().process_frame
shutdown_progress.emit(100.0, "Hoàn tất! Đang thoát ứng dụng...")
GameEngine.shutdown_all_subsystems()
await get_tree().create_timer(0.2, true, false, true).timeout
get_tree().quit()
```



================================================================================
# TDD-01: CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `TDD-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)
**MODULE PATH:** `res://source/engine/kernel/` | **REUSABILITY:** 100% Game-Agnostic Core Framework | **DEPENDENCIES:** `STD-00`

> **CHỈ THỊ BẮT BUỘC CHO AI:** Toàn bộ thư mục `res://source/engine/` là **Hạ tầng Engine lõi tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **TUYỆT ĐỐI KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic, tên biến hay dữ liệu đặc thù nào của trò chơi hiện tại. Mọi lớp dịch vụ trong `engine/` và `gameplay/` đều kế thừa `SubsystemContract` và đăng ký vào `GameEngine`.

---

## 1. TỆP CẤU HÌNH `project.godot` CHUẨN PRODUCTION MOBILE

AI phải khởi tạo tệp `res://project.godot` với cấu hình **Mobile Renderer (`Vulkan` trên Android / `Metal` trên iOS)**, bật sẵn `physics_interpolation`, `use_occlusion_culling`, `shader_globals`, `enable_gyroscope`, `default_bus_layout.tres`, `layer_names` 1–8 và **duy nhất 1 Autoload `GameEngine`**:

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameEngine="*res://source/engine/kernel/game_engine.gd"

[audio]
buses/default_bus_layout="res://default_bus_layout.tres"

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6

[input_devices]
pointing/emulate_touch_from_mouse=true
sensors/enable_gyroscope=true
sensors/enable_accelerometer=true

[layer_names]
3d_physics/layer_1="Terrain"
3d_physics/layer_2="PlayerBody"
3d_physics/layer_3="EnemyBody"
3d_physics/layer_4="PlayerHurtbox"
3d_physics/layer_5="EnemyHurtbox"
3d_physics/layer_6="LootSensor"
3d_physics/layer_7="Interactable"
3d_physics/layer_8="CameraOccluder"

[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
common/physics_interpolation=true

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="mobile"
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

---

## 2. LUẬT THÉP KỸ THUẬT & CHỐT CHẶN BIÊN DỊCH GODOT 4.7.2

Mọi tệp mã nguồn `.gd` trong toàn bộ dự án phải tuân thủ 8 luật thép sau để vượt qua trình biên dịch Godot 4.7.2 với **0 Errors & 0 Warnings**:

1. **100% Pure Offline Singleplayer Mobile:**
   * Cấm tạo `dedicated.tscn`, cấm cấu hình export Windows/Linux/macOS, cấm dùng `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer` hay bất kỳ RPC mạng nào. Game vận hành 100% độc lập kể cả khi bật chế độ máy bay.
2. **Duy Nhất 1 Autoload & Cấm `class_name` Trên Autoload:**
   * Duy nhất `GameEngine` được phép nằm trong `[autoload]` của `project.godot`, và `game_engine.gd` tuyệt đối không có `class_name`.
   * Mọi hệ thống con đều kế thừa `SubsystemContract` và đăng ký qua `GameEngine.register_subsystem()`.
3. **Zero-Runtime-Allocation & C++ Servers First:**
   * Cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` bên trong vòng lặp gameplay (`_process`, `_physics_process`, Combat, AI, Loot).
   * Mọi thực thể động lấy từ 5 Pools; truy vấn va chạm dùng `PhysicsServer3D.space_get_direct_state()`; số lượng lớn đối tượng dùng `RenderingServer` / `MultiMesh`.
4. **100% Static Typing:**
   * Khai báo tường minh kiểu cho mọi biến, tham số và kiểu trả về (`Array[Type]`, `Dictionary[KeyType, ValueType]`). Dùng `StringName` (`&"id_name"`) cho khóa tra cứu `O(1)`.
5. **Chống Lỗi Chia Số Nguyên (`INTEGER_DIVISION`):**
   * Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tính tỷ lệ/phần trăm.
6. **Hashing Chuẩn Godot 4.7.2:**
   * Dùng `HashingContext` (`HASH_SHA256` hoặc `HASH_MD5`) + `.hex_encode()` / `.decode_u32(0)`, cấm gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
7. **An Toàn `Vector3` & `Basis.looking_at()`:**
   * Kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at(dir, Vector3.UP)`.
8. **Chống Trùng Tên Thuộc Tính Node & Chuẩn Mobile Renderer:**
   * Không đặt tên biến cục bộ là `name`, `position`, `rotation`, `scale`, `visible`, `owner`, `ready`, `process`.
   * Chỉ sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode=0`); cấm dùng MSAA 8x; trên Mobile TBDR tắt MSAA khi bật shader đọc `DEPTH_TEXTURE`/`SCREEN_TEXTURE`.

---

## 3. KIẾN TRÚC `GameEngine` & `SubsystemContract` (`res://source/engine/kernel/`)

### 3.1. Vòng Đời 3 Pha Đồng Bộ Của `SubsystemContract`
1. `on_subsystem_init() -> void`: Khởi tạo cấu trúc nội bộ, đọc config/ổ đĩa, cấp phát bộ nhớ tĩnh.
2. `on_subsystem_ready() -> void`: Đăng ký lắng nghe tín hiệu từ `SignalSubsystem` sau khi toàn bộ các Subsystem khác đã được khởi tạo xong.
3. `on_subsystem_shutdown() -> void`: Xả dữ liệu lần cuối xuống đĩa và giải phóng bộ nhớ theo thứ tự ngược lại (`LIFO`).

### 3.2. Chuỗi Khởi Động 6 Pha Tại `BootView` (`res://source/main.gd`)
* **Pha 1 (`0% -> 15%`) — Kernel (`SignalSubsystem`, `ConfigSubsystem`, `PlatformSubsystem`, `MemorySubsystem`):** Nạp `user://config/preferences.cfg` hoặc tự khảo sát phần cứng để lập Preset tối ưu.
* **Pha 2 (`15% -> 35%`) — `LiveOpsSubsystem` (Fail-Safe CDN):** Kiểm tra `res://data/schemas/live_ops.json`, đối chiếu `version.json` (kèm `min_client_version`), tải và mount `user://patches/active_patch.pck`. Offline/lỗi -> bỏ qua `< 5ms`.
* **Pha 3 (`35% -> 50%`) — `SaveSubsystem` (LevelDB WAL + ZSTD):** Mở `WalStorage` tại `user://saves/slot_0/`, nạp `profile.sst` & `world_delta.sst`, chạy replay nhật ký `.wal`.
* **Pha 4 (`50% -> 65%`) — `CatalogSubsystem`, `CatalogValidator` & `LocaleSubsystem`:** Nạp JSON trong `res://data/schemas/` vào bộ nhớ `O(1)`, kiểm tra khóa ngoại lúc debug, nạp `.po` vào `TranslationServer` C++.
* **Pha 5 (`65% -> 80%`) — `ShaderPackSubsystem` & `PsoPrewarmer`:** Kiểm duyệt gói Shader cộng đồng (nếu có) và render `QuadMesh` ẩn qua 2 khung hình ép GPU biên dịch sẵn 100% Shaders.
* **Pha 6 (`80% -> 100%`) — Cấp Phát Tĩnh 5 Pools & Tải Vùng 1 (`WorldState`):** Cấp phát `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`, gọi `GameEngine.finalize_subsystem_bindings()` và mở vùng thế giới đầu tiên.

---

## 4. TÁCH BIỆT TẦN SỐ MÔ PHỎNG & HIỂN THỊ (`DECOUPLED 60Hz PHYSICS / 60-90-120Hz RENDER`)

* **Vòng Lặp Vật Lý & Chiến Đấu (`60Hz` cố định):** Khóa `Engine.physics_ticks_per_second = 60` giúp Hitbox, cửa sổ Parry (`0.15s`) và I-Frames chính xác tuyệt đối trên mọi thiết bị và ngăn quá nhiệt CPU.
* **Tần Số Quét Hiển Thị (`30 / 60 / 90 / 120 FPS`):** Tách rời khỏi Physics Tick, tự động ẩn các mức vượt quá `DisplayServer.screen_get_refresh_rate()`.
* **Nội Suy Vật Lý (`Physics Interpolation`):** Bật `common/physics_interpolation=true` giúp engine C++ tự nội suy khung hình mượt mà lên 90/120Hz.

---

## 5. VÒNG ĐỜI THIẾT BỊ MOBILE (`PlatformSubsystem`)

1. **Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):** Đặt `get_tree().paused = true`, mute Bus 0 qua `AudioServer`, đồng bộ dữ liệu và gọi `SaveSubsystem.checkpoint_flush_async()` (không giải phóng RAM/Pool để quay lại tức thì trong `0s`).
2. **Quay Lại (`NOTIFICATION_APPLICATION_RESUMED` / `FOCUS_IN`):** Khôi phục trạng thái âm thanh theo `ConfigSubsystem`, bỏ pause và phát lại `ui_safe_area_updated`.
3. **Nút Back Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):** Phát `exit_confirmation_requested` qua `SignalSubsystem`.
4. **Thoát Hẳn (`NOTIFICATION_WM_CLOSE_REQUEST`):** Chặn thoát ngang (`set_auto_accept_quit(false)`), hiện `ShutdownView` chạy tuần tự 4 bước (Pause -> Sync -> Nén ZSTD đồng bộ & đóng file -> `GameEngine.shutdown_all_subsystems()` -> `get_tree().quit()`).

---

## 6. MÃ NGUỒN PRODUCTION ĐẦY ĐỦ (`res://source/engine/kernel/` & `res://source/main.gd`)

### 6.1. `signal_subsystem.gd`
```gdscript
# res://source/engine/kernel/signal_subsystem.gd
class_name SignalSubsystem
extends SubsystemContract

@warning_ignore("unused_signal")
signal sync_state_before_save
@warning_ignore("unused_signal")
signal exit_confirmation_requested
@warning_ignore("unused_signal")
signal render_distance_changed(new_radius_chunks: int)
@warning_ignore("unused_signal")
signal vfx_quality_changed(quality_tier: int)
@warning_ignore("unused_signal")
signal drs_config_changed(enabled: bool, base_scale: float)
@warning_ignore("unused_signal")
signal ui_safe_area_updated(safe_rect: Rect2i)
@warning_ignore("unused_signal")
signal region_transition_started(region_id: StringName)
@warning_ignore("unused_signal")
signal region_transition_finished(region_id: StringName)
@warning_ignore("unused_signal")
signal damage_number_requested(world_pos: Vector3, amount: int, is_crit: bool, tag_key: StringName)
@warning_ignore("unused_signal")
signal hit_stop_triggered(duration_sec: float, time_scale: float)
@warning_ignore("unused_signal")
signal speech_bubble_requested(target_node: Node3D, text_key: StringName, duration_sec: float)
```

### 6.2. `config_subsystem.gd`
```gdscript
# res://source/engine/kernel/config_subsystem.gd
class_name ConfigSubsystem
extends SubsystemContract

const CONFIG_DIR: String = "user://config/"
const CONFIG_PATH: String = "user://config/preferences.cfg"

var _cfg: ConfigFile = ConfigFile.new()

# Graphics Settings
var quality_preset: int = 1          # 0: Smooth, 1: Balanced, 2: HD, 3: Ultra, 4: Custom
var target_fps: int = 60             # 30, 60, 90, 120
var render_scale: float = 0.85       # 0.60 -> 1.00
var anti_aliasing: int = 1           # 0: Off, 1: FXAA, 2: MSAA 2x, 3: MSAA 4x
var shadow_quality: int = 2          # 0: Off, 1: Low (1024), 2: Med (2048), 3: High (4096)
var chunk_render_distance: int = 4   # 1 -> Max World Chunks (Hard cap 16)
var vfx_quality: int = 2             # 0: Off, 1: Low, 2: Medium, 3: High
var show_pet_nametag: bool = true
var brightness: float = 1.0
var drs_enabled: bool = true

# Controls & Gyro Settings
var joystick_fixed: bool = false
var camera_sensitivity: float = 1.0
var lock_on_assist_percent: float = 0.65
var camera_assist_speed: float = 0.50
var flight_gyro_enabled: bool = true
var flight_gyro_sensitivity: float = 1.0

# Audio Settings
var master_volume: float = 1.0
var bgm_volume: float = 0.8
var sfx_volume: float = 1.0
var voice_volume: float = 1.0
var ui_sfx_enabled: bool = true

# System
var language_code: String = "vi"

func on_subsystem_init() -> void:
	if not DirAccess.dir_exists_absolute(CONFIG_DIR):
		DirAccess.make_dir_recursive_absolute(CONFIG_DIR)
	load_preferences()

func on_subsystem_ready() -> void:
	apply_all_settings()

func load_preferences() -> void:
	if _cfg.load(CONFIG_PATH) != OK:
		_auto_detect_initial_preset()
		save_preferences()
		return
	quality_preset = int(_cfg.get_value("graphics", "quality_preset", 1))
	target_fps = int(_cfg.get_value("graphics", "target_fps", 60))
	render_scale = clampf(float(_cfg.get_value("graphics", "render_scale", 0.85)), 0.60, 1.0)
	anti_aliasing = clampi(int(_cfg.get_value("graphics", "anti_aliasing", 1)), 0, 3)
	shadow_quality = clampi(int(_cfg.get_value("graphics", "shadow_quality", 2)), 0, 3)
	chunk_render_distance = clampi(int(_cfg.get_value("graphics", "chunk_render_distance", 4)), 1, 16)
	vfx_quality = clampi(int(_cfg.get_value("graphics", "vfx_quality", 2)), 0, 3)
	show_pet_nametag = bool(_cfg.get_value("graphics", "show_pet_nametag", true))
	brightness = clampf(float(_cfg.get_value("graphics", "brightness", 1.0)), 0.7, 1.3)
	drs_enabled = bool(_cfg.get_value("graphics", "drs_enabled", true))

	joystick_fixed = bool(_cfg.get_value("controls", "joystick_fixed", false))
	camera_sensitivity = clampf(float(_cfg.get_value("controls", "camera_sensitivity", 1.0)), 0.2, 2.0)
	lock_on_assist_percent = clampf(float(_cfg.get_value("controls", "lock_on_assist_percent", 0.65)), 0.0, 1.0)
	camera_assist_speed = clampf(float(_cfg.get_value("controls", "camera_assist_speed", 0.50)), 0.0, 1.0)
	flight_gyro_enabled = bool(_cfg.get_value("controls", "flight_gyro_enabled", true))
	flight_gyro_sensitivity = clampf(float(_cfg.get_value("controls", "flight_gyro_sensitivity", 1.0)), 0.2, 2.0)

	master_volume = clampf(float(_cfg.get_value("audio", "master_volume", 1.0)), 0.0, 1.0)
	bgm_volume = clampf(float(_cfg.get_value("audio", "bgm_volume", 0.8)), 0.0, 1.0)
	sfx_volume = clampf(float(_cfg.get_value("audio", "sfx_volume", 1.0)), 0.0, 1.0)
	voice_volume = clampf(float(_cfg.get_value("audio", "voice_volume", 1.0)), 0.0, 1.0)
	ui_sfx_enabled = bool(_cfg.get_value("audio", "ui_sfx_enabled", true))

	language_code = str(_cfg.get_value("system", "language_code", "vi"))

func save_preferences() -> void:
	_cfg.set_value("graphics", "quality_preset", quality_preset)
	_cfg.set_value("graphics", "target_fps", target_fps)
	_cfg.set_value("graphics", "render_scale", render_scale)
	_cfg.set_value("graphics", "anti_aliasing", anti_aliasing)
	_cfg.set_value("graphics", "shadow_quality", shadow_quality)
	_cfg.set_value("graphics", "chunk_render_distance", chunk_render_distance)
	_cfg.set_value("graphics", "vfx_quality", vfx_quality)
	_cfg.set_value("graphics", "show_pet_nametag", show_pet_nametag)
	_cfg.set_value("graphics", "brightness", brightness)
	_cfg.set_value("graphics", "drs_enabled", drs_enabled)

	_cfg.set_value("controls", "joystick_fixed", joystick_fixed)
	_cfg.set_value("controls", "camera_sensitivity", camera_sensitivity)
	_cfg.set_value("controls", "lock_on_assist_percent", lock_on_assist_percent)
	_cfg.set_value("controls", "camera_assist_speed", camera_assist_speed)
	_cfg.set_value("controls", "flight_gyro_enabled", flight_gyro_enabled)
	_cfg.set_value("controls", "flight_gyro_sensitivity", flight_gyro_sensitivity)

	_cfg.set_value("audio", "master_volume", master_volume)
	_cfg.set_value("audio", "bgm_volume", bgm_volume)
	_cfg.set_value("audio", "sfx_volume", sfx_volume)
	_cfg.set_value("audio", "voice_volume", voice_volume)
	_cfg.set_value("audio", "ui_sfx_enabled", ui_sfx_enabled)

	_cfg.set_value("system", "language_code", language_code)
	_cfg.save(CONFIG_PATH)

func apply_all_settings() -> void:
	var max_hw_hz: int = int(DisplayServer.screen_get_refresh_rate())
	if max_hw_hz <= 0:
		max_hw_hz = 60
	Engine.max_fps = mini(target_fps, max_hw_hz)

	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = render_scale
		vp.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA if anti_aliasing == 1 else Viewport.SCREEN_SPACE_AA_DISABLED
		if anti_aliasing == 2:
			vp.msaa_3d = Viewport.MSAA_2X
		elif anti_aliasing == 3:
			vp.msaa_3d = Viewport.MSAA_4X
		else:
			vp.msaa_3d = Viewport.MSAA_DISABLED

	_apply_audio_bus(&"Master", master_volume)
	_apply_audio_bus(&"BGM", bgm_volume)
	_apply_audio_bus(&"SFX", sfx_volume)
	_apply_audio_bus(&"Voice", voice_volume)
	_apply_audio_bus(&"UI", 1.0 if ui_sfx_enabled else 0.0)

	TranslationServer.set_locale(language_code)

	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.drs_config_changed.emit(drs_enabled, render_scale)
		sig.render_distance_changed.emit(chunk_render_distance)
		sig.vfx_quality_changed.emit(vfx_quality)

func _auto_detect_initial_preset() -> void:
	var cpu_cores: int = OS.get_processor_count()
	if cpu_cores <= 4:
		quality_preset = 0
		render_scale = 0.70
		shadow_quality = 1
		vfx_quality = 1
		chunk_render_distance = 3
	elif cpu_cores >= 8:
		quality_preset = 2
		render_scale = 0.90
		shadow_quality = 2
		vfx_quality = 2
		chunk_render_distance = 5
	else:
		quality_preset = 1

func _apply_audio_bus(bus_name: StringName, linear_vol: float) -> void:
	var idx: int = AudioServer.get_bus_index(bus_name)
	if idx < 0:
		return
	AudioServer.set_bus_mute(idx, linear_vol <= 0.001)
	AudioServer.set_bus_volume_db(idx, linear_to_db(maxf(0.0001, linear_vol)))
```

### 6.3. `platform_subsystem.gd`
```gdscript
# res://source/engine/kernel/platform_subsystem.gd
class_name PlatformSubsystem
extends SubsystemContract

signal app_suspended
signal app_resumed
signal shutdown_started(status_message: String)
signal shutdown_progress(percent: float, status_message: String)

var _is_suspended: bool = false
var _is_shutting_down: bool = false

func on_subsystem_init() -> void:
	get_tree().set_auto_accept_quit(false)

func on_subsystem_ready() -> void:
	_emit_safe_area()

func _notification(what: int) -> void:
	match what:
		NOTIFICATION_APPLICATION_PAUSED, NOTIFICATION_APPLICATION_FOCUS_OUT:
			_handle_background_suspend()
		NOTIFICATION_APPLICATION_RESUMED, NOTIFICATION_APPLICATION_FOCUS_IN:
			_handle_foreground_resume()
		NOTIFICATION_WM_SIZE_CHANGED:
			_emit_safe_area()
		NOTIFICATION_WM_GO_BACK_REQUEST:
			if not _is_shutting_down:
				var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
				if sig != null:
					sig.exit_confirmation_requested.emit()
		NOTIFICATION_WM_CLOSE_REQUEST:
			request_graceful_shutdown()

func _emit_safe_area() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.ui_safe_area_updated.emit(DisplayServer.get_display_safe_area())

func _handle_background_suspend() -> void:
	if _is_suspended or _is_shutting_down:
		return
	_is_suspended = true
	get_tree().paused = true
	AudioServer.set_bus_mute(0, true)
	app_suspended.emit()

	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.sync_state_before_save.emit()

	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.checkpoint_flush_async()

func _handle_foreground_resume() -> void:
	if not _is_suspended or _is_shutting_down:
		return
	_is_suspended = false
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var should_mute: bool = (cfg != null and cfg.master_volume <= 0.001)
	AudioServer.set_bus_mute(0, should_mute)
	get_tree().paused = false
	_emit_safe_area()
	app_resumed.emit()

func request_graceful_shutdown() -> void:
	if _is_shutting_down:
		return
	_is_shutting_down = true
	shutdown_started.emit("Đang lưu tiến trình và đóng trò chơi an toàn...")
	await get_tree().process_frame

	shutdown_progress.emit(25.0, "Đang tạm dừng mô phỏng thế giới...")
	get_tree().paused = true
	await get_tree().process_frame

	shutdown_progress.emit(50.0, "Đang đồng bộ dữ liệu nhân vật và thế giới...")
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.sync_state_before_save.emit()
	await get_tree().process_frame

	shutdown_progress.emit(85.0, "Đang nén ZSTD và ghi an toàn xuống bộ nhớ...")
	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.finalize_and_close()
	await get_tree().process_frame

	shutdown_progress.emit(100.0, "Hoàn tất! Đang thoát ứng dụng...")
	GameEngine.shutdown_all_subsystems()
	await get_tree().create_timer(0.15, true, false, true).timeout
	get_tree().quit()
```

### 6.4. `res://source/main.gd` (Boot Orchestrator 6 Pha)
```gdscript
# res://source/main.gd
class_name MainBoot
extends Node

@export var boot_view_scene: PackedScene
@export var first_region_path: String = "res://source/gameplay/world/valley_region.tscn"
@export var resident_materials: Array[Material] = []

var _boot_view: BootView = null

func _ready() -> void:
	_boot_view = boot_view_scene.instantiate() as BootView
	add_child(_boot_view)
	await _run_boot_sequence()

func _run_boot_sequence() -> void:
	_update_boot(5.0, "Đang khởi tạo lõi hệ thống...")
	GameEngine.register_subsystem(SignalSubsystem)
	GameEngine.register_subsystem(ConfigSubsystem)
	GameEngine.register_subsystem(PlatformSubsystem)
	GameEngine.register_subsystem(MemorySubsystem)
	await get_tree().process_frame

	_update_boot(20.0, "Đang kiểm tra bản cập nhật dữ liệu...")
	var live_ops: LiveOpsSubsystem = GameEngine.register_subsystem(LiveOpsSubsystem) as LiveOpsSubsystem
	if live_ops != null:
		await live_ops.execute_boot_patch_check()

	_update_boot(40.0, "Đang khôi phục tiến trình lưu trữ...")
	GameEngine.register_subsystem(SaveSubsystem)
	await get_tree().process_frame

	_update_boot(55.0, "Đang nạp dữ liệu cân bằng và ngôn ngữ...")
	GameEngine.register_subsystem(CatalogSubsystem)
	GameEngine.register_subsystem(LocaleSubsystem)
	if OS.is_debug_build():
		CatalogValidator.validate_all()
	await get_tree().process_frame

	_update_boot(70.0, "Đang biên dịch trước Shader GPU...")
	GameEngine.register_subsystem(ShaderPackSubsystem)
	var prewarmer: PsoPrewarmer = GameEngine.register_subsystem(PsoPrewarmer) as PsoPrewarmer
	if prewarmer != null:
		await prewarmer.prewarm_materials(resident_materials)

	_update_boot(85.0, "Đang cấp phát tĩnh các bể đối tượng...")
	GameEngine.register_subsystem(SpatialCullingSubsystem)
	GameEngine.register_subsystem(VfxPool)
	GameEngine.register_subsystem(AudioPool)
	GameEngine.register_subsystem(ActorPool)
	GameEngine.register_subsystem(CompanionPool)
	GameEngine.register_subsystem(FloatingUiPool)
	await get_tree().process_frame

	GameEngine.finalize_subsystem_bindings()

	_update_boot(95.0, "Đang tải vùng thế giới đầu tiên...")
	var world_state: WorldState = GameEngine.register_subsystem(WorldState) as WorldState
	if world_state != null:
		await world_state.load_region_async(StringName("valley_region"), first_region_path)

	_update_boot(100.0, "Sẵn sàng!")
	await get_tree().process_frame
	if is_instance_valid(_boot_view):
		_boot_view.queue_free()
		_boot_view = null

func _update_boot(percent: float, msg: String) -> void:
	if is_instance_valid(_boot_view):
		_boot_view.set_progress(percent, msg)
```


================================================================================
# TDD-02: TWO-TIER MEMORY ARCHITECTURE, SEGREGATED POOLS & ASYNC WAL STORAGE
**DOCUMENT ID:** `TDD-02` | **MODULE PATHS:** `res://source/engine/memory/`, `source/engine/storage/`, `source/engine/rendering/` | **DEPENDENCIES:** `STD-00`, `TDD-01`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc quản lý bộ nhớ RAM 2 tầng (chống OOM Crash trên máy 4GB RAM), 5 bể đối tượng chuyên biệt kế thừa `PoolableContract` và bộ máy lưu trữ cục bộ chuẩn **LevelDB (`WalStorage` dùng `WorkerThreadPool` nén ZSTD bất đồng bộ + Atomic Rename + `SaveableContract` Schema Migration)**.

---

## 1. KIẾN TRÚC BỘ NHỚ 2 TẦNG (CHỐNG OOM CRASH TRÊN MÁY 4GB RAM)

### 1.1. Tầng 1 — Bộ Nhớ Thường Trú (`Persistent Resident Memory` — Nạp 1 Lần Lúc Boot)
* **Thời điểm nạp:** Thực hiện duy nhất 1 lần tại `BootView`. Giữ cố định trên RAM suốt vòng đời ứng dụng (~350MB–450MB RAM).
* **Thành phần bao gồm:**
  * Toàn bộ `GameEngine` và các `SubsystemContract`.
  * Toàn bộ thông số cân bằng (`CatalogSubsystem` từ `res://data/schemas/*.json`) và chuỗi ngắn (`.po` của 1 ngôn ngữ đang chọn trong `TranslationServer`).
  * Mô hình, Rig, `AnimationTree` và trang bị của **Nhân vật chính (Player)**.
  * Hệ thống UI (`CombatHud`, `InventoryView`, `SettingsView`, `EmoteWheel`, Font chữ).
  * Shaders đã biên dịch sẵn (`PsoPrewarmer`).
  * **5 Bể Đối Tượng Chuyên Biệt** (`ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`).

### 1.2. Tầng 2 — Bộ Nhớ Phân Vùng Thế Giới (`Region / Zone Streaming Memory`)
* **Thời điểm nạp:** Nạp bất đồng bộ qua `ResourceLoader.load_threaded_request()` khi khởi đầu ở Vùng 1 hoặc qua Cổng chuyển vùng (`WorldState`).
* **Quy Trình Chuyển Vùng An Toàn (Zero-Leak Region Transition):**
  1. Thu hồi toàn bộ thực thể động của Vùng cũ về các Pool (`ActorPool`, `CompanionPool`, `VfxPool`, `FloatingUiPool`).
  2. Gọi `SpatialCullingSubsystem.clear_region_buckets()`.
  3. Gỡ bỏ Scene vùng cũ (`queue_free()`) và chờ 2 khung hình cho hệ thống thu hồi VRAM/RAM trước khi nạp vùng mới.

---

## 2. PHÂN LOẠI 5 BỂ ĐỐI TƯỢNG CHUYÊN BIỆT (SEGREGATED TYPED POOLS)

Mọi bể đều kế thừa `SubsystemContract` và quản lý thực thể kế thừa `PoolableContract`:

1. **`ActorPool` (`res://source/gameplay/combat/actor_pool.gd`):**
   * Quản lý Quái vật chiến đấu (`CombatActor` — tối đa `25` instances) và Vật phẩm rơi (`LootDrop` — tối đa `35` instances). Khi release về pool, thực thể tự gọi `SpatialCullingSubsystem.unregister_visual()` để tránh bug hiển thị ma.
2. **`CompanionPool` (`res://source/gameplay/companions/companion_pool.gd`):**
   * Quản lý Thú cưng, Linh sủng và Pháp khí/Thú cưỡi bay triệu hồi (`MAX_COMPANION_INSTANCES: int = 6`).
3. **`VfxPool` (`res://source/engine/rendering/vfx_pool.gd`):**
   * Quản lý hiệu ứng hạt (`GPUParticles3D`), vệt chém, sóng va chạm với cơ chế **Ring-Buffer** (tự động thu hồi hiệu ứng cũ nhất khi đầy).
   * Ngân sách tự động co giãn theo `vfx_quality`: `OFF = 0` (chỉ giữ vạch cảnh báo đòn đánh đỏ của Boss), `LOW = 15`, `MEDIUM = 30`, `HIGH = 45`.
4. **`AudioPool` (`res://source/engine/kernel/audio_pool.gd`):**
   * Quản lý `20` kênh `AudioStreamPlayer3D` + kênh `AudioStreamPolyphonic` với chính sách **Priority Stealing** (ưu tiên âm thanh Player, ghi đè kênh xa Camera nhất khi đầy) và định tuyến vào `AudioServer` Buses (`BGM`, `SFX`, `Voice`, `UI`).
5. **`FloatingUiPool` (`res://source/gameplay/ui/floating_ui_pool.gd`):**
   * Quản lý nhãn số sát thương 2D (`35` instances), thanh máu quái thường 3s (`20` instances), và bong bóng thoại nổi `SpeechBubble` (`8` instances).

---

## 3. QUY HOẠCH BỘ NHỚ THIẾT BỊ (`user://`)

Mọi tệp tin tạo ra trên máy người chơi bắt buộc nằm gọn trong 6 thư mục chuyên biệt dưới đây:

```text
user://
├── saves/                                       [Tiến trình người chơi - Bảo vệ 3 lớp SST + Backup + WAL]
│   ├── slots_index.bin                          (Tóm tắt các Slot: Cấp độ, Vùng hiện tại, Thời gian chơi)
│   └── slot_0/
│       ├── profile.sst                          (Chỉ số nhân vật, trang bị, túi đồ, Pet nén ZSTD)
│       ├── profile_backup.sst                   (Bản dự phòng an toàn liền trước)
│       ├── world_delta.sst                      (Biến động thế giới: rương đã mở, Boss đã hạ nén ZSTD)
│       ├── world_delta_backup.sst               (Bản dự phòng an toàn của thế giới)
│       ├── active.wal                           (Nhật ký ghi nối tiếp profile + Checksum 32-bit)
│       └── world_active.wal                     (Nhật ký ghi nối tiếp world_delta)
├── patches/                                     [Cập nhật nóng từ CDN - Rolling Single File]
│   ├── manifest.json                            (Lưu patch_version & mã SHA-256 chuẩn)
│   └── active_patch.pck                         (Duy nhất 1 gói vá tích lũy)
├── config/                                      [Cấu hình người dùng]
│   └── preferences.cfg                          (Đồ họa, Culling Radius, Gyroscope, Âm thanh, Bố cục HUD)
├── shader_packs/                                [Gói Shader cộng đồng - Whitelist]
│   └── active_pack.cfg
├── cache/                                       [Bộ nhớ đệm tạm - An toàn để xóa khi dọn rác]
│   └── web_banners/
└── logs/                                        [Nhật ký vận hành]
    └── session_latest.log
```

---

## 4. MÃ NGUỒN PRODUCTION ĐẦY ĐỦ (`MemorySubsystem`, `WalStorage`, `SaveSubsystem`, `VfxPool`)

### 4.1. `res://source/engine/memory/memory_subsystem.gd`
```gdscript
# res://source/engine/memory/memory_subsystem.gd
class_name MemorySubsystem
extends SubsystemContract

const CHECK_INTERVAL_SEC: float = 5.0
const MIN_DYNAMIC_SCALE: float = 0.60

var _elapsed: float = 0.0
var _base_render_scale: float = 0.85
var _current_dynamic_scale: float = 0.85
var _drs_enabled: bool = true

func on_subsystem_ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.drs_config_changed.connect(configure_drs)

func configure_drs(enabled: bool, base_scale: float) -> void:
	_drs_enabled = enabled
	_base_render_scale = clampf(base_scale, MIN_DYNAMIC_SCALE, 1.0)
	_current_dynamic_scale = _base_render_scale
	_apply_viewport_scale(_current_dynamic_scale)

func _process(delta: float) -> void:
	if not _drs_enabled or get_tree().paused:
		return
	_elapsed += delta
	if _elapsed < CHECK_INTERVAL_SEC:
		return
	_elapsed = 0.0
	_evaluate_thermal_and_fps()

func _evaluate_thermal_and_fps() -> void:
	var target_fps: int = Engine.max_fps if Engine.max_fps > 0 else 60
	var actual_fps: float = Engine.get_frames_per_second()
	var threshold_low: float = float(target_fps) * 0.85
	var threshold_high: float = float(target_fps) * 0.96

	if actual_fps < threshold_low and _current_dynamic_scale > MIN_DYNAMIC_SCALE:
		_current_dynamic_scale = maxf(MIN_DYNAMIC_SCALE, _current_dynamic_scale - 0.05)
		_apply_viewport_scale(_current_dynamic_scale)
	elif actual_fps >= threshold_high and _current_dynamic_scale < _base_render_scale:
		_current_dynamic_scale = minf(_base_render_scale, _current_dynamic_scale + 0.05)
		_apply_viewport_scale(_current_dynamic_scale)

func _apply_viewport_scale(scale_val: float) -> void:
	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = scale_val
```

### 4.2. `res://source/engine/storage/wal_storage.gd` (Async `WorkerThreadPool` Compaction + ZSTD Atomic Write)
```gdscript
# res://source/engine/storage/wal_storage.gd
class_name WalStorage
extends RefCounted

const MAGIC_HEADER: int = 0x47444C44 # "GDLD"
const STORAGE_FORMAT_VERSION: int = 1

var _sst_path: String = ""
var _backup_path: String = ""
var _wal_path: String = ""
var _memtable: Dictionary[String, Variant] = {}
var _wal_file: FileAccess = null
var _is_dirty: bool = false
var _io_mutex: Mutex = Mutex.new()
var _compaction_in_flight: bool = false

func configure_paths(sst_file: String, backup_file: String, wal_file: String) -> void:
	_sst_path = sst_file
	_backup_path = backup_file
	_wal_path = wal_file

func open() -> void:
	var base_dir: String = _sst_path.get_base_dir()
	if not DirAccess.dir_exists_absolute(base_dir):
		DirAccess.make_dir_recursive_absolute(base_dir)
	if not _load_sstable(_sst_path):
		_load_sstable(_backup_path)
	_replay_wal()
	_open_wal_append()

func put(key: String, value: Variant, immediate_flush: bool = false) -> void:
	_io_mutex.lock()
	_memtable[key] = value
	_is_dirty = true
	if _wal_file != null:
		var record: Dictionary = {"k": key, "v": value}
		var payload: PackedByteArray = var_to_bytes(record)
		var checksum: int = _compute_checksum(payload)
		_wal_file.store_32(MAGIC_HEADER)
		_wal_file.store_32(payload.size())
		_wal_file.store_32(checksum)
		_wal_file.store_buffer(payload)
		if immediate_flush:
			_wal_file.flush()
	_io_mutex.unlock()

func get_value(key: String, default_value: Variant = null) -> Variant:
	_io_mutex.lock()
	var val: Variant = _memtable.get(key, default_value)
	_io_mutex.unlock()
	return val

func compact_to_sstable_async() -> void:
	_io_mutex.lock()
	if _compaction_in_flight or (not _is_dirty and FileAccess.file_exists(_sst_path)):
		_io_mutex.unlock()
		return
	_compaction_in_flight = true
	var snapshot: Dictionary = _memtable.duplicate(true)
	_io_mutex.unlock()

	WorkerThreadPool.add_task(func() -> void:
		_write_snapshot_to_disk(snapshot)
	)

func compact_to_sstable_sync() -> bool:
	_io_mutex.lock()
	if not _is_dirty and FileAccess.file_exists(_sst_path):
		_io_mutex.unlock()
		return true
	var snapshot: Dictionary = _memtable.duplicate(true)
	_io_mutex.unlock()
	return _write_snapshot_to_disk(snapshot)

func _write_snapshot_to_disk(snapshot: Dictionary) -> bool:
	var envelope: Dictionary = {
		"format_ver": STORAGE_FORMAT_VERSION,
		"data": snapshot
	}
	var raw_bytes: PackedByteArray = var_to_bytes(envelope)
	var compressed: PackedByteArray = raw_bytes.compress(FileAccess.COMPRESSION_ZSTD)
	var temp_path: String = _sst_path + ".tmp"

	var out_file: FileAccess = FileAccess.open(temp_path, FileAccess.WRITE)
	if out_file == null:
		_io_mutex.lock()
		_compaction_in_flight = false
		_io_mutex.unlock()
		return false

	out_file.store_32(MAGIC_HEADER)
	out_file.store_32(raw_bytes.size())
	out_file.store_32(_compute_checksum(compressed))
	out_file.store_buffer(compressed)
	out_file.flush()
	out_file.close()

	_io_mutex.lock()
	if FileAccess.file_exists(_sst_path):
		if FileAccess.file_exists(_backup_path):
			DirAccess.remove_absolute(_backup_path)
		DirAccess.rename_absolute(_sst_path, _backup_path)
	DirAccess.rename_absolute(temp_path, _sst_path)

	if _wal_file != null:
		_wal_file.close()
	var reset_wal: FileAccess = FileAccess.open(_wal_path, FileAccess.WRITE)
	if reset_wal != null:
		reset_wal.close()
	_open_wal_append()
	_is_dirty = false
	_compaction_in_flight = false
	_io_mutex.unlock()
	return true

func close() -> void:
	compact_to_sstable_sync()
	_io_mutex.lock()
	if _wal_file != null:
		_wal_file.flush()
		_wal_file.close()
		_wal_file = null
	_io_mutex.unlock()

func _load_sstable(path: String) -> bool:
	if not FileAccess.file_exists(path):
		return false
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null or file.get_length() < 12:
		return false
	var magic: int = file.get_32()
	var original_size: int = file.get_32()
	var stored_checksum: int = file.get_32()
	var compressed: PackedByteArray = file.get_buffer(file.get_length() - 12)
	file.close()

	if magic != MAGIC_HEADER or _compute_checksum(compressed) != stored_checksum:
		return false

	var decompressed: PackedByteArray = compressed.decompress(original_size, FileAccess.COMPRESSION_ZSTD)
	var parsed: Variant = bytes_to_var(decompressed)
	if parsed is Dictionary:
		if parsed.has("data") and parsed["data"] is Dictionary:
			_memtable.assign(parsed["data"])
		else:
			_memtable.assign(parsed)
		return true
	return false

func _replay_wal() -> void:
	if not FileAccess.file_exists(_wal_path):
		return
	var file: FileAccess = FileAccess.open(_wal_path, FileAccess.READ)
	if file == null:
		return
	while file.get_position() + 12 <= file.get_length():
		var magic: int = file.get_32()
		var payload_size: int = file.get_32()
		var stored_checksum: int = file.get_32()
		if magic != MAGIC_HEADER or file.get_position() + payload_size > file.get_length():
			break
		var payload: PackedByteArray = file.get_buffer(payload_size)
		if _compute_checksum(payload) != stored_checksum:
			break
		var entry: Variant = bytes_to_var(payload)
		if entry is Dictionary and entry.has("k") and entry.has("v"):
			_memtable[str(entry["k"])] = entry["v"]
			_is_dirty = true
	file.close()

func _open_wal_append() -> void:
	if FileAccess.file_exists(_wal_path):
		_wal_file = FileAccess.open(_wal_path, FileAccess.READ_WRITE)
		if _wal_file != null:
			_wal_file.seek_end()
	else:
		_wal_file = FileAccess.open(_wal_path, FileAccess.WRITE)

func _compute_checksum(data: PackedByteArray) -> int:
	var ctx: HashingContext = HashingContext.new()
	ctx.start(HashingContext.HASH_SHA256)
	ctx.update(data)
	var digest: PackedByteArray = ctx.finish()
	return digest.decode_u32(0)
```

### 4.3. `res://source/engine/storage/save_subsystem.gd`
```gdscript
# res://source/engine/storage/save_subsystem.gd
class_name SaveSubsystem
extends SubsystemContract

var _profile_store: WalStorage = WalStorage.new()
var _world_delta_store: WalStorage = WalStorage.new()
var _active_slot: int = 0

func on_subsystem_init() -> void:
	load_slot(0)

func load_slot(slot_index: int) -> void:
	_active_slot = slot_index
	var slot_dir: String = "user://saves/slot_%d/" % slot_index
	_profile_store.configure_paths(
		slot_dir + "profile.sst",
		slot_dir + "profile_backup.sst",
		slot_dir + "active.wal"
	)
	_world_delta_store.configure_paths(
		slot_dir + "world_delta.sst",
		slot_dir + "world_delta_backup.sst",
		slot_dir + "world_active.wal"
	)
	_profile_store.open()
	_world_delta_store.open()

func put_profile(key: String, value: Variant, critical: bool = false) -> void:
	_profile_store.put(key, value, critical)

func get_profile(key: String, default_val: Variant = null) -> Variant:
	return _profile_store.get_value(key, default_val)

func put_world_delta(key: String, value: Variant, critical: bool = false) -> void:
	_world_delta_store.put(key, value, critical)

func get_world_delta(key: String, default_val: Variant = null) -> Variant:
	return _world_delta_store.get_value(key, default_val)

func save_contract_object(saveable: SaveableContract, is_world_state: bool = false) -> void:
	if saveable == null:
		return
	var save_key: String = saveable.get_save_key()
	if save_key.is_empty():
		return
	var payload: Dictionary = saveable.serialize_state()
	if is_world_state:
		put_world_delta(save_key, payload, true)
	else:
		put_profile(save_key, payload, true)

func load_contract_object(saveable: SaveableContract, is_world_state: bool = false) -> void:
	if saveable == null:
		return
	var save_key: String = saveable.get_save_key()
	if save_key.is_empty():
		return
	var raw: Variant = get_world_delta(save_key, null) if is_world_state else get_profile(save_key, null)
	if raw is Dictionary:
		saveable.deserialize_state(raw)

func checkpoint_flush_async() -> void:
	_profile_store.compact_to_sstable_async()
	_world_delta_store.compact_to_sstable_async()

func finalize_and_close() -> void:
	_profile_store.close()
	_world_delta_store.close()

func on_subsystem_shutdown() -> void:
	finalize_and_close()
```

### 4.4. `res://source/engine/rendering/vfx_pool.gd` (Ring-Buffer + `GPUParticles3D`)
```gdscript
# res://source/engine/rendering/vfx_pool.gd
class_name VfxPool
extends SubsystemContract

const MAX_HARD_BUDGET: int = 45

var _prefabs: Dictionary[StringName, PackedScene] = {}
var _pools: Dictionary[StringName, Array] = {}
var _cursors: Dictionary[StringName, int] = {}
var _active_budget: int = 30

func on_subsystem_ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.vfx_quality_changed.connect(_on_vfx_quality_changed)

func register_vfx_prefab(vfx_id: StringName, scene: PackedScene, count: int) -> void:
	if vfx_id.is_empty() or scene == null:
		return
	_prefabs[vfx_id] = scene
	var list: Array[PoolableContract] = []
	var clamped_count: int = clampi(count, 1, MAX_HARD_BUDGET)
	for i: int in range(clamped_count):
		var inst: PoolableContract = scene.instantiate() as PoolableContract
		if inst == null:
			continue
		inst.on_pool_release()
		add_child(inst)
		list.append(inst)
	_pools[vfx_id] = list
	_cursors[vfx_id] = 0

func spawn_vfx(vfx_id: StringName, world_pos: Vector3, context: Dictionary = {}, is_boss_telegraph: bool = false) -> PoolableContract:
	if _active_budget <= 0 and not is_boss_telegraph:
		return null
	if not _pools.has(vfx_id):
		return null
	var list: Array = _pools[vfx_id]
	if list.is_empty():
		return null

	var cursor: int = _cursors[vfx_id]
	var limit: int = mini(list.size(), _active_budget if not is_boss_telegraph else list.size())
	if limit <= 0:
		return null

	var selected: PoolableContract = list[cursor % limit] as PoolableContract
	_cursors[vfx_id] = (cursor + 1) % limit
	if selected.is_pool_active():
		selected.on_pool_release()
	selected.global_position = world_pos
	selected.on_pool_acquire(context)
	return selected

func release_all_vfx() -> void:
	for list: Array in _pools.values():
		for item: Variant in list:
			var p: PoolableContract = item as PoolableContract
			if is_instance_valid(p) and p.is_pool_active():
				p.on_pool_release()

func _on_vfx_quality_changed(quality_tier: int) -> void:
	match quality_tier:
		0: _active_budget = 0
		1: _active_budget = 15
		2: _active_budget = 30
		_: _active_budget = 45
```


================================================================================
# TDD-03: 3-TIER SMART CULLING, MULTIMESH, SHADERS & SHADER PACKS
**DOCUMENT ID:** `TDD-03` | **MODULE PATHS:** `res://source/engine/spatial/`, `source/engine/rendering/`, `assets/shaders/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Mọi thực thể, địa hình, thực vật và hiệu ứng phải vận hành qua **Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng + Culling Độ Cao Khi Bay** kết hợp **C++ RenderingServer (`visibility_range`, `MultiMesh`, `OcclusionCulling`)** và **Biên Dịch Trước Shader (`PsoPrewarmer`)**.

---

## 1. HỆ THỐNG ẨN/HIỆN THÔNG MINH 3 TẦNG + ALTITUDE CULLING

### 1.1. Tầng 1 — Lọc Bán Kính Lưới Tọa Độ (`SpatialCullingSubsystem` — Ô lưới `32.0m x 32.0m`)
* **Cảnh tĩnh:** Ưu tiên gắn **`GeometryInstance3D.visibility_range_begin / end`** để C++ `RenderingServer` tự lọc hiển thị theo khoảng cách mà không tốn vòng lặp GDScript.
* **Cảnh động & Micro-detail (`32.0m x 32.0m`):** Ô lưới ảo chỉ lọc Bật/Tắt hiển thị quanh Player từ **`1` Chunk (`32m`)** đến trần phần cứng **`16` Chunks (`512m` bán kính)**.
* **HLOD Chân Trời (`Distant Landmark Proxy`):** Núi/tháp xa hơn `512m` dùng mô hình `< 300` đa giác luôn hiển thị ở chân trời.
* **Culling Độ Cao Khi Bay (`altitude > 25.0m`):** Khi bay cao hơn `25.0m` so với mặt đất, tự động ẩn các cụm `MultiMesh` cỏ/đá nhỏ dưới đất để giữ vững `60/90/120 FPS`.

### 1.2. Tầng 2 — Tự Động Ẩn Vật Thể Nằm Sau Lưng Camera (`Frustum & Back-Camera Culling`)
* Gắn **`VisibleOnScreenNotifier3D`** khớp AABB lên cụm cảnh động và Quái vật:
  * Khi `screen_exited`: tắt `AnimationTree.active = false`, hạ AI từ `60Hz` xuống **`5Hz`**, tắt hạt phụ trợ.
  * Khi `screen_entered`: khôi phục ngay `AnimationTree.active = true` và AI `60Hz`.

### 1.3. Tầng 3 — Tự Động Ẩn Vật Thể Bị Che Khuất Phía Trước (`Occlusion Culling`)
* Bật `rendering/occlusion_culling/use_occlusion_culling = true` trong `project.godot` và đặt **`OccluderInstance3D`** (`BoxOccluder3D` / `PolygonOccluder3D`) bên trong vách núi, tường thành, tòa nhà lớn.

---

## 2. HỆ THỐNG QUẢN LÝ `MULTIMESH` TỰ ĐỘNG (`GPU INSTANCING`)

1. **`MultiMeshScatter` (`res://source/engine/rendering/multimesh_scatter.gd`):** Gom cây cối, bụi cỏ, đá vụn vào `MultiMeshInstance3D` theo ô `32m x 32m` (`RenderingServer.multimesh_instance_set_transform()`), gắn thẻ micro-detail để hỗ trợ Altitude Culling.
2. **`SwarmMultiMesh` (`res://source/gameplay/actors/swarm_multimesh.gd`):** Quản lý bầy sinh vật 50–200 con bằng `MultiMeshInstance3D` + **Vertex Animation Texture (VAT)** truyền `frame_offset`, `anim_state` qua `instance_custom` (chỉ tốn **1 Draw Call**).

---

## 3. MÃ NGUỒN PRODUCTION: `SpatialCullingSubsystem`, `PsoPrewarmer` & 3 SHADERS MOBILE

### 3.1. `res://source/engine/spatial/spatial_culling_subsystem.gd` ($O(1)$ Set + Pool Safe Unregister)
```gdscript
# res://source/engine/spatial/spatial_culling_subsystem.gd
class_name SpatialCullingSubsystem
extends SubsystemContract

const CHUNK_SIZE: float = 32.0
const HARD_MAX_CHUNKS: int = 16

var _buckets: Dictionary[Vector2i, Array] = {}
var _micro_detail_set: Dictionary[Node3D, bool] = {}
var _visible_cells: Dictionary[Vector2i, bool] = {}
var _last_center_cell: Vector2i = Vector2i(999999, 999999)
var _region_max_chunks: int = 8
var _micro_details_hidden_by_altitude: bool = false

func set_region_world_radius(world_radius_meters: float) -> void:
	var calculated: int = int(ceilf(world_radius_meters / CHUNK_SIZE))
	_region_max_chunks = clampi(calculated, 1, HARD_MAX_CHUNKS)

func get_effective_max_chunks() -> int:
	return _region_max_chunks

func register_visual(visual_node: Node3D, world_pos: Vector3, is_micro_ground_detail: bool = false) -> Vector2i:
	var cell: Vector2i = world_to_cell(world_pos)
	if not _buckets.has(cell):
		var list: Array[Node3D] = []
		_buckets[cell] = list
	_buckets[cell].append(visual_node)
	if is_micro_ground_detail:
		_micro_detail_set[visual_node] = true
	_apply_node_state(visual_node, _visible_cells.has(cell), is_micro_ground_detail)
	return cell

func unregister_visual(visual_node: Node3D, cell: Vector2i) -> void:
	if _buckets.has(cell):
		_buckets[cell].erase(visual_node)
		if _buckets[cell].is_empty():
			_buckets.erase(cell)
	_micro_detail_set.erase(visual_node)

func relocate_dynamic_visual(visual_node: Node3D, old_cell: Vector2i, new_pos: Vector3) -> Vector2i:
	var new_cell: Vector2i = world_to_cell(new_pos)
	if old_cell == new_cell:
		return old_cell
	if _buckets.has(old_cell):
		_buckets[old_cell].erase(visual_node)
	if not _buckets.has(new_cell):
		var list: Array[Node3D] = []
		_buckets[new_cell] = list
	_buckets[new_cell].append(visual_node)
	var is_micro: bool = _micro_detail_set.has(visual_node)
	_apply_node_state(visual_node, _visible_cells.has(new_cell), is_micro)
	return new_cell

func update_culling_window(player_pos: Vector3, requested_chunks: int, altitude_above_ground: float = 0.0, force_refresh: bool = false) -> void:
	var hide_micro: bool = altitude_above_ground > 25.0
	if hide_micro != _micro_details_hidden_by_altitude:
		_micro_details_hidden_by_altitude = hide_micro
		force_refresh = true

	var center: Vector2i = world_to_cell(player_pos)
	if center == _last_center_cell and not force_refresh:
		return
	_last_center_cell = center

	var radius: int = clampi(requested_chunks, 1, _region_max_chunks)
	var radius_sq: int = radius * radius + 1
	var target_cells: Dictionary[Vector2i, bool] = {}

	for dx: int in range(-radius, radius + 1):
		for dz: int in range(-radius, radius + 1):
			if (dx * dx + dz * dz) <= radius_sq:
				target_cells[Vector2i(center.x + dx, center.y + dz)] = true

	for old_cell: Vector2i in _visible_cells.keys():
		if not target_cells.has(old_cell):
			_set_cell_active(old_cell, false)
			_visible_cells.erase(old_cell)

	for new_cell: Vector2i in target_cells.keys():
		if not _visible_cells.has(new_cell) or force_refresh:
			_set_cell_active(new_cell, true)
			_visible_cells[new_cell] = true

func world_to_cell(world_pos: Vector3) -> Vector2i:
	return Vector2i(
		int(floorf(world_pos.x / CHUNK_SIZE)),
		int(floorf(world_pos.z / CHUNK_SIZE))
	)

func _set_cell_active(cell: Vector2i, active: bool) -> void:
	if not _buckets.has(cell):
		return
	var nodes: Array = _buckets[cell]
	for item: Variant in nodes:
		var node: Node3D = item as Node3D
		if is_instance_valid(node):
			var is_micro: bool = _micro_detail_set.has(node)
			_apply_node_state(node, active, is_micro)

func _apply_node_state(node: Node3D, in_range: bool, is_micro: bool) -> void:
	var final_visible: bool = in_range
	if is_micro and _micro_details_hidden_by_altitude:
		final_visible = false
	if node is CullableContract:
		(node as CullableContract).on_culling_visibility_changed(final_visible)
	if node.visible == final_visible:
		return
	node.visible = final_visible
	node.process_mode = Node.PROCESS_MODE_INHERIT if final_visible else Node.PROCESS_MODE_DISABLED

func clear_region_buckets() -> void:
	_buckets.clear()
	_micro_detail_set.clear()
	_visible_cells.clear()
	_last_center_cell = Vector2i(999999, 999999)
```

### 3.2. `res://source/engine/rendering/pso_prewarmer.gd`
```gdscript
# res://source/engine/rendering/pso_prewarmer.gd
class_name PsoPrewarmer
extends SubsystemContract

func prewarm_materials(materials: Array[Material]) -> void:
	if materials.is_empty():
		return
	var staging_root: Node3D = Node3D.new()
	staging_root.name = &"ShaderPrewarmStaging"
	add_child(staging_root)

	var quad: QuadMesh = QuadMesh.new()
	quad.size = Vector2(0.1, 0.1)

	for i: int in range(materials.size()):
		var mat: Material = materials[i]
		if mat == null:
			continue
		var mesh_inst: MeshInstance3D = MeshInstance3D.new()
		mesh_inst.mesh = quad
		mesh_inst.material_override = mat
		mesh_inst.position = Vector3(float(i) * 0.2, -500.0, 0.0)
		staging_root.add_child(mesh_inst)

	await get_tree().process_frame
	await get_tree().process_frame
	staging_root.queue_free()
```

### 3.3. `res://assets/shaders/toon_mobile.gdshader`
```glsl
shader_type spatial;
render_mode cull_back, diffuse_toon, specular_toon;

uniform sampler2D albedo_tex : source_color, filter_linear_mipmap;
uniform vec4 tint_color : source_color = vec4(1.0, 1.0, 1.0, 1.0);
uniform vec4 rim_color : source_color = vec4(0.85, 0.92, 1.0, 1.0);
uniform float rim_power : hint_range(1.0, 8.0) = 3.5;

instance uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;
instance uniform float freeze_amount : hint_range(0.0, 1.0) = 0.0;

void fragment() {
	vec4 tex = texture(albedo_tex, UV) * tint_color;
	vec3 base_col = tex.rgb;

	float ndotv = 1.0 - max(dot(NORMAL, VIEW), 0.0);
	float rim = pow(ndotv, rim_power);
	base_col += rim_color.rgb * rim * 0.35;

	vec3 ice_tint = vec3(0.45, 0.82, 1.0);
	base_col = mix(base_col, mix(base_col, ice_tint, 0.65) + vec3(0.15), freeze_amount);
	base_col = mix(base_col, vec3(1.0, 0.96, 0.9), hit_flash);

	ALBEDO = base_col;
	ROUGHNESS = mix(0.75, 0.2, freeze_amount);
}

void light() {
	float ndotl = dot(NORMAL, LIGHT);
	float toon_step = smoothstep(0.42, 0.52, ndotl);
	DIFFUSE_LIGHT += ALBEDO * LIGHT_COLOR * ATTENUATION * mix(0.45, 1.0, toon_step);
}
```

### 3.4. `res://assets/shaders/vegetation_wind.gdshader`
```glsl
shader_type spatial;
render_mode cull_disabled, diffuse_toon;

uniform sampler2D leaf_tex : source_color, filter_linear_mipmap;
uniform float alpha_cutoff : hint_range(0.0, 1.0) = 0.45;
uniform float sway_speed : hint_range(0.5, 6.0) = 2.4;

global uniform float wind_strength;
global uniform vec2 wind_direction;

void vertex() {
	vec3 world_origin = MODEL_MATRIX[3].xyz;
	float weight = clamp(1.0 - UV.y, 0.0, 1.0);
	float phase = TIME * sway_speed + world_origin.x * 0.45 + world_origin.z * 0.45;
	float wave = sin(phase) * wind_strength * weight * 0.35;
	VERTEX.x += wind_direction.x * wave;
	VERTEX.z += wind_direction.y * wave;
}

void fragment() {
	vec4 tex = texture(leaf_tex, UV);
	if (tex.a < alpha_cutoff) {
		discard;
	}
	ALBEDO = tex.rgb;
	ROUGHNESS = 0.85;
}
```

### 3.5. `res://assets/shaders/stylized_water.gdshader` (Cross-Backend Depth + Fallback Không Depth)
```glsl
shader_type spatial;
render_mode cull_back, blend_mix;

uniform sampler2D DEPTH_TEXTURE : hint_depth_texture, filter_linear_mipmap;
uniform sampler2D normal_map_a : hint_normal, filter_linear_mipmap;
uniform sampler2D normal_map_b : hint_normal, filter_linear_mipmap;

uniform bool use_depth_foam = true;
uniform vec4 shallow_color : source_color = vec4(0.18, 0.68, 0.78, 0.78);
uniform vec4 deep_color : source_color = vec4(0.04, 0.24, 0.42, 0.94);
uniform vec4 foam_color : source_color = vec4(0.95, 0.98, 1.0, 0.92);
uniform float foam_depth_threshold : hint_range(0.1, 3.0) = 0.85;

void fragment() {
	vec2 uv_a = UV * 6.0 + vec2(TIME * 0.025, TIME * 0.018);
	vec2 uv_b = UV * 6.0 + vec2(-TIME * 0.018, TIME * 0.024);
	vec3 n_a = texture(normal_map_a, uv_a).rgb;
	vec3 n_b = texture(normal_map_b, uv_b).rgb;
	NORMAL_MAP = normalize(mix(n_a, n_b, 0.5));

	float water_depth = 2.0;
	if (use_depth_foam) {
		float raw_depth = texture(DEPTH_TEXTURE, SCREEN_UV).r;
#if CURRENT_RENDERER == RENDERER_COMPATIBILITY
		vec3 ndc = vec3(SCREEN_UV * 2.0 - 1.0, raw_depth * 2.0 - 1.0);
#else
		vec3 ndc = vec3(SCREEN_UV * 2.0 - 1.0, raw_depth);
#endif
		vec4 view_pos = INV_PROJECTION_MATRIX * vec4(ndc, 1.0);
		view_pos.xyz /= view_pos.w;
		water_depth = max(0.0, VERTEX.z - view_pos.z);
	} else {
		water_depth = clamp(COLOR.r * 4.0, 0.0, 4.0);
	}

	float depth_factor = clamp(water_depth / 4.0, 0.0, 1.0);
	vec4 water_col = mix(shallow_color, deep_color, depth_factor);
	float foam_mask = 1.0 - smoothstep(0.0, foam_depth_threshold, water_depth);

	ALBEDO = mix(water_col.rgb, foam_color.rgb, foam_mask * foam_color.a);
	ALPHA = clamp(water_col.a + foam_mask * 0.25, 0.0, 1.0);
	ROUGHNESS = 0.12;
	SPECULAR = 0.65;
}
```

---

## 4. HỆ THỐNG GÓI SHADER CỘNG ĐỒNG (`ShaderPackSubsystem`)

* **Vị trí code:** `res://source/engine/rendering/shader_pack_subsystem.gd` & `res://source/gameplay/ui/shader_pack_modal.tscn/.gd`.
* **Thư mục `user://shader_packs/`:** Hỗ trợ song song thư mục giải nén và tệp `.zip` (đọc trực tiếp qua `ZIPReader`).
* **Whitelist 7 Slots được phép ghi đè:** `character_toon.gdshader`, `environment_terrain.gdshader`, `vegetation_wind.gdshader`, `stylized_water.gdshader`, `sky_atmosphere.gdshader`, `vfx_particles.gdshader`, `post_process.gdshader`.
* **Bảo mật:** Từ chối ngay lập tức gói thiếu `pack.json` hoặc chứa `.gd`, `.cs`, `.pck`, `.so`, `.dll`, `.exe`, `.sh`.
* **Trải nghiệm (`ShaderPackModal`):** Chạm để xem thông tin -> Phải bấm **`Kích Hoạt (Apply)`** mới biên dịch. Gói lỗi tô đỏ + biểu tượng `!`, tự giữ nguyên gói mặc định.


================================================================================
# TDD-04: FAIL-SAFE LIVEOPS CDN & 2-TIER DATA LOCALIZATION PIPELINE
**DOCUMENT ID:** `TDD-04` | **MODULE PATHS:** `res://source/engine/live_ops/`, `source/gameplay/catalog/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hạ tầng cập nhật nóng (Hot-Update) vận hành trên **Cloudflare Pages + GitHub Pages** tuân thủ 3 nguyên tắc: **Fail-Safe (không treo khi mất mạng/tắt cờ/thiếu file)**, **Zero-Coupling (chỉ sửa 1 file JSON)**, và **Rolling Single File (duy nhất 1 file `.pck` tích lũy)**.

---

## 1. HẠ TẦNG WEB TĨNH & HOT-UPDATE (`res://source/engine/live_ops/`)

### 1.1. Tệp Cấu Hình Cô Lập (`res://data/schemas/live_ops.json`)
```json
{
  "hot_update_enabled": true,
  "request_timeout_sec": 4.0,
  "client_version": 1,
  "primary_manifest_url": "https://pages.dev/version.json",
  "fallback_manifest_url": "https://github.io/version.json",
  "portal_home_url": "https://pages.dev",
  "portal_wiki_url": "https://pages.dev/wiki",
  "portal_guide_url": "https://pages.dev/guide"
}
```

### 1.2. Cấu Trúc Tệp Điều Khiển Trên Web Tĩnh (`version.json`)
```json
{
  "has_active_patch": true,
  "min_client_version": 1,
  "patch_version": 1,
  "patch_url": "https://pages.dev/patches/patch_v1.pck",
  "patch_sha256": "8f434346648f6b96df89dda901c5176b10a6d83961dd3c1ac88b59b2dc327aa4",
  "patch_size_bytes": 3845120
}
```

### 1.3. Quy Trình `LiveOpsSubsystem` (`res://source/engine/live_ops/live_ops_subsystem.gd`)
```gdscript
# res://source/engine/live_ops/live_ops_subsystem.gd
class_name LiveOpsSubsystem
extends SubsystemContract

signal status_changed(status_text: String)

const CONFIG_PATH: String = "res://data/schemas/live_ops.json"
const PATCH_DIR: String = "user://patches/"
const ACTIVE_PCK_PATH: String = "user://patches/active_patch.pck"
const TEMP_PCK_PATH: String = "user://patches/download.tmp"
const LOCAL_MANIFEST_PATH: String = "user://patches/manifest.json"

var _config: Dictionary = {}

func execute_boot_patch_check() -> bool:
	_load_config()
	_verify_and_mount_local_patch()

	var enabled: bool = bool(_config.get("hot_update_enabled", false))
	var primary_url: String = str(_config.get("primary_manifest_url", "")).strip_edges()
	var fallback_url: String = str(_config.get("fallback_manifest_url", "")).strip_edges()

	if not enabled or (primary_url.is_empty() and fallback_url.is_empty()):
		return false

	status_changed.emit("Đang kiểm tra bản cập nhật dữ liệu...")
	var timeout: float = float(_config.get("request_timeout_sec", 4.0))

	var manifest: Dictionary = await _fetch_json(primary_url, timeout)
	if manifest.is_empty() and not fallback_url.is_empty():
		manifest = await _fetch_json(fallback_url, timeout)

	if manifest.is_empty():
		return false

	var min_client: int = int(manifest.get("min_client_version", 1))
	var current_client: int = int(_config.get("client_version", 1))
	if current_client < min_client:
		return false

	var has_patch: bool = bool(manifest.get("has_active_patch", false))
	var remote_ver: int = int(manifest.get("patch_version", 0))
	var patch_url: String = str(manifest.get("patch_url", "")).strip_edges()
	var expected_sha256: String = str(manifest.get("patch_sha256", "")).strip_edges().to_lower()

	if not has_patch or patch_url.is_empty() or expected_sha256.is_empty():
		return false

	if remote_ver <= _get_local_version() and FileAccess.file_exists(ACTIVE_PCK_PATH):
		return false

	status_changed.emit("Đang tải gói cập nhật mới...")
	var ok: bool = await _download_to_disk(patch_url, TEMP_PCK_PATH, timeout * 6.0)
	if not ok:
		_remove_if_exists(TEMP_PCK_PATH)
		return false

	if _compute_sha256(TEMP_PCK_PATH) != expected_sha256:
		_remove_if_exists(TEMP_PCK_PATH)
		return false

	_remove_if_exists(ACTIVE_PCK_PATH)
	DirAccess.rename_absolute(TEMP_PCK_PATH, ACTIVE_PCK_PATH)
	_save_local_manifest(remote_ver, expected_sha256)

	return ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)

func open_portal_page(page_key: String) -> void:
	if _config.is_empty():
		_load_config()
	var target_url: String = str(_config.get(page_key, "")).strip_edges()
	if not target_url.is_empty():
		OS.shell_open(target_url)

func _load_config() -> void:
	if not FileAccess.file_exists(CONFIG_PATH):
		_config = {"hot_update_enabled": false}
		return
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(CONFIG_PATH))
	if parsed is Dictionary:
		_config = parsed

func _verify_and_mount_local_patch() -> void:
	if not DirAccess.dir_exists_absolute(PATCH_DIR):
		DirAccess.make_dir_recursive_absolute(PATCH_DIR)
	if not FileAccess.file_exists(ACTIVE_PCK_PATH):
		return
	var expected: String = _get_local_sha256()
	if expected.is_empty() or _compute_sha256(ACTIVE_PCK_PATH) != expected:
		_remove_if_exists(ACTIVE_PCK_PATH)
		_remove_if_exists(LOCAL_MANIFEST_PATH)
		return
	ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)

func _fetch_json(url: String, timeout: float) -> Dictionary:
	if url.is_empty():
		return {}
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return {}
	var res: Array = await http.request_completed
	http.queue_free()
	if res.size() < 4:
		return {}
	var req_result: int = int(res[0])
	var status_code: int = int(res[1])
	var body: PackedByteArray = res[3] as PackedByteArray
	if req_result != HTTPRequest.RESULT_SUCCESS or status_code != 200 or body.is_empty():
		return {}
	var parsed: Variant = JSON.parse_string(body.get_string_from_utf8())
	return parsed if parsed is Dictionary else {}

func _download_to_disk(url: String, dest: String, timeout: float) -> bool:
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	http.download_file = dest
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return false
	var res: Array = await http.request_completed
	http.queue_free()
	if res.size() < 2:
		return false
	var req_result: int = int(res[0])
	var status_code: int = int(res[1])
	return req_result == HTTPRequest.RESULT_SUCCESS and status_code == 200 and FileAccess.file_exists(dest)

func _compute_sha256(path: String) -> String:
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return ""
	var ctx: HashingContext = HashingContext.new()
	ctx.start(HashingContext.HASH_SHA256)
	while file.get_position() < file.get_length():
		ctx.update(file.get_buffer(65536))
	file.close()
	return ctx.finish().hex_encode().to_lower()

func _get_local_version() -> int:
	if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
		return 0
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(LOCAL_MANIFEST_PATH))
	return int(parsed.get("patch_version", 0)) if parsed is Dictionary else 0

func _get_local_sha256() -> String:
	if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
		return ""
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(LOCAL_MANIFEST_PATH))
	return str(parsed.get("patch_sha256", "")).to_lower() if parsed is Dictionary else ""

func _save_local_manifest(ver: int, sha: String) -> void:
	var f: FileAccess = FileAccess.open(LOCAL_MANIFEST_PATH, FileAccess.WRITE)
	if f != null:
		f.store_string(JSON.stringify({"patch_version": ver, "patch_sha256": sha}))
		f.close()

func _remove_if_exists(path: String) -> void:
	if FileAccess.file_exists(path):
		DirAccess.remove_absolute(path)
```

---

## 2. QUY TRÌNH DỮ LIỆU EXCEL -> JSON, KIỂM ĐỊNH & ĐA NGÔN NGỮ 2 TẦNG

1. **Dữ liệu số học (`res://data/schemas/*.json`):**
   * `CatalogSubsystem` (`res://source/gameplay/catalog/catalog_subsystem.gd`) nạp `items.json`, `skills.json`, `species.json`, `actors.json`, `mounts.json`, `companions.json`, `status_effects.json` vào RAM 1 lần lúc Boot với khóa `StringName` (`O(1)` lookup).
   * `CatalogValidator` (`res://source/gameplay/catalog/catalog_validator.gd`) tự động kiểm tra khóa ngoại và vòng lặp combo lúc Boot (trong bản Debug/CI).
2. **Đa ngôn ngữ 2 tầng (`res://data/locales/<lang>/`):**
   * **Tầng 1 — Chuỗi ngắn (`.po` GNU Gettext):** `strings/ui_hud.po` và `strings/catalog.po` nạp duy nhất ngôn ngữ hiện tại vào **`TranslationServer` C++**.
   * **Tầng 2 — Văn bản dài (`.bbcode`):** `lore/items/*.bbcode` và `lore/quests/*.bbcode` chỉ đọc theo yêu cầu vào `LoreModal` (`RichTextLabel`) và giải phóng ngay khi đóng.

### `res://source/gameplay/catalog/catalog_validator.gd`
```gdscript
# res://source/gameplay/catalog/catalog_validator.gd
class_name CatalogValidator
extends RefCounted

static func validate_all() -> bool:
	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog == null:
		return false
	var ok: bool = true
	var skills: Dictionary = catalog.get_table(&"skills")
	var statuses: Dictionary = catalog.get_table(&"status_effects")

	for skill_id: StringName in skills.keys():
		var data: Dictionary = skills[skill_id]
		var status_id: StringName = StringName(str(data.get("apply_status_id", "")))
		if not status_id.is_empty() and not statuses.has(status_id):
			push_error("CatalogValidator: Skill '%s' references missing status '%s'" % [skill_id, status_id])
			ok = false
		if _has_combo_cycle(skill_id, skills):
			push_error("CatalogValidator: Circular next_combo_id detected at '%s'" % skill_id)
			ok = false
	return ok

static func _has_combo_cycle(start_id: StringName, skills: Dictionary) -> bool:
	var visited: Dictionary[StringName, bool] = {}
	var curr: StringName = start_id
	while not curr.is_empty() and skills.has(curr):
		if visited.has(curr):
			return true
		visited[curr] = true
		curr = StringName(str(skills[curr].get("next_combo_id", "")))
	return false
```


================================================================================
# GDD-01: GROUND LOCOMOTION, MOBILITY SKILLS & MODULAR GYRO FLIGHT
**DOCUMENT ID:** `GDD-01` | **MODULE PATHS:** `res://source/gameplay/movement/`, `source/gameplay/actors/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `TDD-03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Tài liệu này quy định kiến trúc vận động mặt đất và hệ thống bay 3D theo chuẩn **Component-Based Architecture (Tính tái sử dụng tối đa)**. Hệ thống Bay (`FlightAbility`) **KHÔNG ĐƯỢC GẮN CHẾT** vào nhân vật chính hay bất kỳ thực thể cố định nào; nó là một thành phần độc lập (`class_name FlightAbility`) có thể gắn cho Phi kiếm, Phi thuyền, Pháp khí, Thú cưng/Linh sủng hoặc các loài sinh vật hệ Phi hành (`AERIAL`). Đồng thời, di chuyển thông thường (`GroundLocomotion`) **KHÔNG** có khung hình bất tử — người chơi né đòn bằng trình độ điều khiển thực chiến hoặc bằng các Kỹ năng Di chuyển chủ động (Lướt/Lăn/Dịch chuyển).

---

## 1. HỆ THỐNG DI CHUYỂN MẶT ĐẤT & KỸ NĂNG LƯỚT/LĂN (`GROUND LOCOMOTION`)

### 1.1. Tách Biệt Di Chuyển Thuần Túy & Kỹ Năng Di Chuyển (`Mobility Skills`)
1. **Di Chuyển Thông Thường (`GroundLocomotion` — `res://source/gameplay/movement/ground_locomotion.gd`):**
   * Xử lý chạy bộ (`Walk / Run`), chạy nhanh (`Sprint`), nhảy (`Jump`), rơi theo trọng lực và xoay hướng mượt bằng nội suy góc (`lerp_angle`).
   * **Không có khung hình bất tử (No Free I-Frames):** Người chơi né đòn đánh của kẻ địch bằng cách quan sát dấu hiệu cảnh báo đòn đánh (`Telegraphing`), hủy pha thu chiêu (`Recovery Cancel`) và điều khiển nhân vật chạy ra khỏi vùng ảnh hưởng (`Hitbox`).
2. **Kỹ Năng Di Chuyển Chủ Động (`Mobility Skills` trong `res://data/schemas/skills.json`):**
   * Các động tác như **Lướt nhanh (`Dash`)**, **Lăn lộn (`Roll`)**, **Nhảy lùi (`Backstep`)**, hoặc **Dịch chuyển ngắn (`Blink`)** là các kỹ năng thực thụ cấu hình qua dữ liệu chứ không gán cứng một kiểu cho mọi nhân vật:
     * Tiêu hao Thể lực (`stamina_cost`, ví dụ `20.0`) và có thời gian hồi chiêu (`cooldown_sec`, ví dụ `1.2s`).
     * Chỉ cấp khung hình bất tử (`invulnerability_sec`) nếu kỹ năng đó được định nghĩa thuộc tính này trong `skills.json` (ví dụ: *Lăn lộn* có `0.20s` bất tử, trong khi *Lướt nhanh* chỉ tăng tốc độ vượt địa hình).
     * Khi sang tựa game mới hoặc đổi loại vũ khí, chỉ cần đổi `mobility_skill_id` của nhân vật là toàn bộ động tác và thông số lướt/lăn thay đổi theo.

---

## 2. HỆ THỐNG BAY ĐỘC LẬP (`MODULAR FLIGHT ABILITY SYSTEM`)

### 2.1. Kiến Trúc Thành Phần Cắm-Và-Chạy (`FlightAbility`)
* **Nguyên tắc tái sử dụng:** `FlightAbility` (`res://source/gameplay/movement/flight_ability.gd`) là một Node thành phần độc lập có thể gắn vào bất kỳ thực thể 3D nào có năng lực bay trong dữ liệu (`res://data/schemas/mounts.json` hoặc `species.json`):
  * **Phi kiếm (`SWORD_MOUNT`):** Tháo thanh kiếm từ `BackSocket` của nhân vật, phóng to theo tỷ lệ `mount_scale` (ví dụ `1.35x`), gắn vào `FootMountSocket` dưới chân và chuyển nhân vật sang tư thế đứng ngự kiếm.
  * **Pháp khí (`ARTIFACT_MOUNT`):** Triệu hồi đài sen, hồ lô, hoặc quạt thần từ `CompanionPool` đặt dưới chân nhân vật.
  * **Thú cưng / Linh sủng (`BEAST_MOUNT`):** Phóng to mô hình Thú cưng/Linh sủng có thuộc tính `can_fly: true` và gắn nhân vật vào điểm neo `SaddleMountSocket`.
  * **Phi thuyền (`AIRSHIP_MOUNT`):** Triệu hồi thuyền bay và chuyển Camera ra góc nhìn bao quát rộng hơn (`fov = 75.0`).
  * **Sinh vật tự nhiên hệ Phi hành (`AERIAL` Species):** Dùng chung chính `FlightAbility` này để điều khiển quỹ đạo bay của các loài quái vật biết bay (Chim ưng, Rồng, Yêu linh).

### 2.2. Điều Khiển Bay 3D Bằng Cảm Biến Con Quay (`Gyroscope Camera Flight`)
* **Cơ Chế Lái Chân Thực Mọi Góc Nhìn:**
  * Ngay tại khung hình người chơi bấm nút kích hoạt **Bay (`TAKE_OFF`)**, hệ thống ghi nhận vector trọng lực/tư thế cầm điện thoại hiện tại làm **Góc Chuẩn Cân Bằng (`_neutral_gravity`)** (tự động hiệu chỉnh để người chơi dù đang ngồi, đứng hay nằm đều bay thoải mái không mỏi cổ tay).
  * **Nghiêng máy lên / xuống (`Pitch`):** Điều khiển trực tiếp góc ngóc đầu bay lên trời hoặc lao vút xuống đất theo hướng Camera đang nhìn.
  * **Nghiêng máy trái / phải (`Roll / Yaw`):** Lượn vòng bo cua mượt mà trên không trung; Joystick trái giữ vai trò điều tiết tiến/lùi và di chuyển ngang.
  * **Chế độ dự phòng (Fallback):** Nếu thiết bị không có cảm biến Gyroscope hoặc người chơi tắt tùy chọn `flight_gyro_enabled` trong `ConfigSubsystem`, hệ thống tự động chuyển sang điều khiển hướng bay theo góc xoay Camera khi vuốt màn hình.
* **Quản Lý Năng Lượng Bay & Hạ Cánh An Toàn:**
  * Bay bình thường tiêu hao nhẹ Linh Lực / Thể Lực bay (`flight_energy`); bấm nút **Tăng Tốc (`Boost`)** sẽ bứt tốc độ cao kèm hiệu ứng xé gió từ `VfxPool`.
  * Khi cạn năng lượng bay, thực thể không rơi tự do gây chết oan mà tự động chuyển sang trạng thái **Lướt Hạ Cánh An Toàn (`Safe Glide`)** từ từ đáp xuống mặt đất.
  * Khi đạt độ cao `> 25.0m` so với mặt đất, tự động thông báo cho `SpatialCullingSubsystem` (`TDD-03`) ẩn các cụm cỏ nhỏ dưới đất để giữ vững `60/90/120 FPS`.

---

## 3. MÃ NGUỒN PRODUCTION: `FlightAbility` (`res://source/gameplay/movement/flight_ability.gd`)

```gdscript
class_name FlightAbility
extends Node

signal flight_state_changed(is_flying: bool)
signal flight_energy_updated(current: float, max_val: float)

@export var base_flight_speed: float = 18.0
@export var boost_speed_multiplier: float = 1.85
@export var turn_responsiveness: float = 4.5
@export var max_flight_energy: float = 100.0
@export var energy_drain_per_sec: float = 3.0
@export var boost_drain_per_sec: float = 14.0
@export var energy_regen_per_sec: float = 18.0

var is_flying: bool = false
var is_boosting: bool = false
var current_energy: float = 100.0
var _neutral_gravity: Vector3 = Vector3(0.0, -1.0, 0.0)
var _current_pitch_rad: float = 0.0
var _current_yaw_rad: float = 0.0

func calibrate_neutral_pose() -> void:
	var grav: Vector3 = Input.get_gravity()
	if grav.length_squared() > 0.01:
		_neutral_gravity = grav.normalized()

func toggle_flight(initial_yaw: float) -> bool:
	if not is_flying and current_energy < 15.0:
		return false
	is_flying = not is_flying
	is_boosting = false
	if is_flying:
		_current_yaw_rad = initial_yaw
		_current_pitch_rad = 0.15
		calibrate_neutral_pose()
	flight_state_changed.emit(is_flying)
	return is_flying

func compute_flight_velocity(delta: float, move_input: Vector2, camera_yaw: float) -> Vector3:
	if not is_flying:
		current_energy = minf(max_flight_energy, current_energy + energy_regen_per_sec * delta)
		flight_energy_updated.emit(current_energy, max_flight_energy)
		return Vector3.ZERO

	var drain: float = boost_drain_per_sec if is_boosting else energy_drain_per_sec
	current_energy = maxf(0.0, current_energy - drain * delta)
	flight_energy_updated.emit(current_energy, max_flight_energy)

	if current_energy <= 0.0:
		is_boosting = false
		var glide_forward: Vector3 = Vector3(-sin(_current_yaw_rad), -0.35, -cos(_current_yaw_rad)).normalized()
		return glide_forward * (base_flight_speed * 0.65)

	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var use_gyro: bool = cfg.flight_gyro_enabled if cfg != null else true
	var gyro_sens: float = cfg.flight_gyro_sensitivity if cfg != null else 1.0

	if use_gyro:
		var raw_gyro: Vector3 = Input.get_gyroscope()
		_current_pitch_rad = clampf(_current_pitch_rad + raw_gyro.x * gyro_sens * delta, -1.15, 1.15)
		_current_yaw_rad += raw_gyro.y * gyro_sens * delta
	else:
		_current_yaw_rad = lerp_angle(_current_yaw_rad, camera_yaw, turn_responsiveness * delta)

	var forward_dir: Vector3 = Vector3(
		-sin(_current_yaw_rad) * cos(_current_pitch_rad),
		sin(_current_pitch_rad),
		-cos(_current_yaw_rad) * cos(_current_pitch_rad)
	).normalized()

	var right_dir: Vector3 = Vector3(cos(_current_yaw_rad), 0.0, -sin(_current_yaw_rad))
	var wish_dir: Vector3 = (forward_dir * maxf(0.25, -move_input.y) + right_dir * move_input.x).normalized()
	var final_speed: float = base_flight_speed * (boost_speed_multiplier if is_boosting else 1.0)
	return wish_dir * final_speed
```


================================================================================
# GDD-01: GROUND LOCOMOTION, MOBILITY SKILLS, MODULAR GYRO FLIGHT & REGION STREAMING
**DOCUMENT ID:** `GDD-01` | **MODULE PATHS:** `res://source/gameplay/movement/`, `source/gameplay/world/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `TDD-03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Hệ thống bay (`FlightAbility`) **KHÔNG ĐƯỢC GẮN CHẾT** vào nhân vật chính hay bất kỳ thực thể cố định nào; nó là thành phần độc lập gắn rời cho Phi kiếm, Phi thuyền, Pháp khí, Linh sủng hoặc sinh vật hệ Phi hành (`AERIAL`). Di chuyển mặt đất (`GroundLocomotion`) **KHÔNG** có khung hình bất tử miễn phí; né đòn dựa trên kỹ năng chủ động (`Mobility Skills`) hoặc phản xạ điều khiển thực chiến. Chuyển vùng qua `WorldState` bắt buộc dùng `ResourceLoader.load_threaded_request()`.

---

## 1. HỆ THỐNG DI CHUYỂN MẶT ĐẤT & KỸ NĂNG LƯỚT/LĂN (`GroundLocomotion`)

1. **Di Chuyển Thông Thường (`res://source/gameplay/movement/ground_locomotion.gd`):**
   * Xử lý chạy bộ (`Walk / Run`), chạy nhanh (`Sprint`), nhảy (`Jump`), trọng lực và xoay hướng mượt bằng nội suy góc (`lerp_angle()`).
   * **Không có khung hình bất tử (No Free I-Frames):** Người chơi né đòn bằng quan sát cảnh báo (`AI_TELEGRAPH`), hủy pha thu chiêu (`Recovery Cancel`) và di chuyển ra ngoài tầm Hitbox.
2. **Kỹ Năng Di Chuyển Chủ Động (`Mobility Skills` trong `res://data/schemas/skills.json`):**
   * Các động tác **Lướt nhanh (`Dash`)**, **Lăn lộn (`Roll`)**, **Nhảy lùi (`Backstep`)**, hoặc **Dịch chuyển (`Blink`)** là kỹ năng cấu hình qua JSON (`stamina_cost`, `cooldown_sec`, `invulnerability_sec`).
   * Chỉ cấp khung hình bất tử nếu dữ liệu kỹ năng có khai báo `invulnerability_sec > 0.0`.

---

## 2. HỆ THỐNG BAY ĐỘC LẬP (`FlightAbility` — Sensor Fusion Chống Trôi Gyro)

### 2.1. Kiến Trúc Thành Phần Cắm-Và-Chạy (`res://source/gameplay/movement/flight_ability.gd`)
Gắn được cho bất kỳ thực thể nào hỗ trợ bay trong `res://data/schemas/mounts.json` hoặc `species.json`:
* **Phi kiếm (`SWORD_MOUNT`):** Tháo kiếm từ `BackSocket`, phóng to theo `mount_scale`, gắn vào `FootMountSocket`.
* **Pháp khí (`ARTIFACT_MOUNT`):** Triệu hồi đài sen, hồ lô, quạt thần từ `CompanionPool` đặt dưới chân.
* **Thú cưng / Linh sủng (`BEAST_MOUNT`):** Phóng to mô hình có `can_fly: true` và gắn nhân vật vào `SaddleMountSocket`.
* **Phi thuyền (`AIRSHIP_MOUNT`):** Triệu hồi thuyền bay và mở rộng góc nhìn `ActionCamera` (`fov = 75.0`).
* **Sinh vật tự nhiên hệ Phi hành (`AERIAL` Species):** Dùng chung `FlightAbility` để điều khiển quỹ đạo bay của Chim ưng, Rồng, Yêu linh.

### 2.2. Điều Khiển Bay 3D Bằng Cảm Biến Con Quay (Complementary Filter Chống Trôi)
* Khi bấm **`TAKE_OFF`**, gọi `calibrate_neutral_pose()` ghi nhận tư thế cầm điện thoại hiện tại (`Input.get_gravity()`) làm góc chuẩn `_neutral_pitch_ref` (đứng, ngồi hay nằm đều bay thoải mái).
* **Chống trôi góc (Zero Gyro Drift):** Kết hợp `Input.get_gyroscope()` (phản hồi tức thì) với 4% trọng lực chuẩn hóa `Input.get_gravity()` mỗi bước mô phỏng để trục Pitch không bị trôi sau vài chục giây bay.
* **Fallback:** Nếu tắt `flight_gyro_enabled` trong `ConfigSubsystem` hoặc máy không có cảm biến, tự động chuyển sang điều khiển theo góc xoay `ActionCamera`.
* **Hạ Cánh An Toàn & Altitude Culling:** Cạn năng lượng bay chuyển sang `Safe Glide`. Bay cao `> 25.0m` báo `SpatialCullingSubsystem` (`TDD-03`) ẩn cỏ/đá nhỏ dưới đất.

---

## 3. MÃ NGUỒN PRODUCTION: `FlightAbility` & `WorldState`

### 3.1. `res://source/gameplay/movement/flight_ability.gd`
```gdscript
# res://source/gameplay/movement/flight_ability.gd
class_name FlightAbility
extends Node

signal flight_state_changed(is_flying: bool)
signal flight_energy_updated(current: float, max_val: float)

@export var base_flight_speed: float = 18.0
@export var boost_speed_multiplier: float = 1.85
@export var turn_responsiveness: float = 4.5
@export var max_flight_energy: float = 100.0
@export var energy_drain_per_sec: float = 3.0
@export var boost_drain_per_sec: float = 14.0
@export var energy_regen_per_sec: float = 18.0

var is_flying: bool = false
var is_boosting: bool = false
var current_energy: float = 100.0
var _neutral_pitch_ref: float = 0.0
var _current_pitch_rad: float = 0.0
var _current_yaw_rad: float = 0.0

func calibrate_neutral_pose() -> void:
	var grav: Vector3 = Input.get_gravity()
	if grav.length_squared() > 0.01:
		var norm_g: Vector3 = grav.normalized()
		_neutral_pitch_ref = clampf(asin(clampf(-norm_g.z, -1.0, 1.0)), -1.1, 1.1)

func toggle_flight(initial_yaw: float) -> bool:
	if not is_flying and current_energy < 15.0:
		return false
	is_flying = not is_flying
	is_boosting = false
	if is_flying:
		_current_yaw_rad = initial_yaw
		_current_pitch_rad = 0.15
		calibrate_neutral_pose()
	flight_state_changed.emit(is_flying)
	return is_flying

func compute_flight_velocity(delta: float, move_input: Vector2, camera_yaw: float) -> Vector3:
	if not is_flying:
		current_energy = minf(max_flight_energy, current_energy + energy_regen_per_sec * delta)
		flight_energy_updated.emit(current_energy, max_flight_energy)
		return Vector3.ZERO

	var drain: float = boost_drain_per_sec if is_boosting else energy_drain_per_sec
	current_energy = maxf(0.0, current_energy - drain * delta)
	flight_energy_updated.emit(current_energy, max_flight_energy)

	if current_energy <= 0.0:
		is_boosting = false
		var glide_forward: Vector3 = Vector3(-sin(_current_yaw_rad), -0.35, -cos(_current_yaw_rad)).normalized()
		return glide_forward * (base_flight_speed * 0.65)

	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var use_gyro: bool = cfg.flight_gyro_enabled if cfg != null else true
	var gyro_sens: float = cfg.flight_gyro_sensitivity if cfg != null else 1.0

	if use_gyro:
		var raw_gyro: Vector3 = Input.get_gyroscope()
		var gyro_pitch: float = clampf(_current_pitch_rad + raw_gyro.x * gyro_sens * delta, -1.15, 1.15)
		var grav: Vector3 = Input.get_gravity()
		if grav.length_squared() > 0.01:
			var norm_g: Vector3 = grav.normalized()
			var grav_pitch: float = clampf(asin(clampf(-norm_g.z, -1.0, 1.0)) - _neutral_pitch_ref, -1.15, 1.15)
			_current_pitch_rad = lerpf(gyro_pitch, grav_pitch, 0.04)
		else:
			_current_pitch_rad = gyro_pitch
		_current_yaw_rad += raw_gyro.y * gyro_sens * delta
	else:
		_current_yaw_rad = lerp_angle(_current_yaw_rad, camera_yaw, turn_responsiveness * delta)

	var forward_dir: Vector3 = Vector3(
		-sin(_current_yaw_rad) * cos(_current_pitch_rad),
		sin(_current_pitch_rad),
		-cos(_current_yaw_rad) * cos(_current_pitch_rad)
	).normalized()

	var right_dir: Vector3 = Vector3(cos(_current_yaw_rad), 0.0, -sin(_current_yaw_rad))
	var wish_dir: Vector3 = (forward_dir * maxf(0.25, -move_input.y) + right_dir * move_input.x).normalized()
	var final_speed: float = base_flight_speed * (boost_speed_multiplier if is_boosting else 1.0)
	return wish_dir * final_speed
```

### 3.2. `res://source/gameplay/world/world_state.gd` (Region Streaming Bất Đồng Bộ Zero-Leak)
```gdscript
# res://source/gameplay/world/world_state.gd
class_name WorldState
extends SubsystemContract

var _active_region_id: StringName = &""
var _active_region_node: Node3D = null

func load_region_async(region_id: StringName, scene_path: String) -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.region_transition_started.emit(region_id)

	_unload_current_region()
	await get_tree().process_frame
	await get_tree().process_frame

	var err: Error = ResourceLoader.load_threaded_request(scene_path, "PackedScene")
	if err != OK:
		return

	while ResourceLoader.load_threaded_get_status(scene_path) == ResourceLoader.THREAD_LOAD_IN_PROGRESS:
		await get_tree().process_frame

	if ResourceLoader.load_threaded_get_status(scene_path) != ResourceLoader.THREAD_LOAD_LOADED:
		return

	var packed: PackedScene = ResourceLoader.load_threaded_get(scene_path) as PackedScene
	if packed != null:
		_active_region_node = packed.instantiate() as Node3D
		_active_region_id = region_id
		add_child(_active_region_node)

	if sig != null:
		sig.region_transition_finished.emit(region_id)

func _unload_current_region() -> void:
	var vfx_pool: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
	if vfx_pool != null:
		vfx_pool.release_all_vfx()
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		culling.clear_region_buckets()
	if is_instance_valid(_active_region_node):
		_active_region_node.queue_free()
		_active_region_node = null
	_active_region_id = &""
```


================================================================================
# GDD-02: DATA-DRIVEN COMBAT, PHYSICS SERVER HITBOX, SPECIES & ENEMY AI
**DOCUMENT ID:** `GDD-02` | **MODULE PATHS:** `res://source/gameplay/combat/`, `source/gameplay/actors/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `TDD-03`, `GDD-01`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Toàn bộ chiến đấu và quái vật tuân thủ **Data-Driven & C++ PhysicsServer3D First**. Nghiêm cấm viết cứng chuỗi combo hoặc spawn node `Area3D` tạm thời để kiểm tra đánh trúng. Mọi sinh vật bắt buộc khai báo `SpeciesType` & `LocomotionDomain` trong `res://data/schemas/species.json`.

---

## 1. HỆ THỐNG CHIẾN ĐẤU HƯỚNG DỮ LIỆU (`CombatLoop` + `CombatFormulas`)

### 1.1. Đồ Thị Chuỗi Combo Không Code Chết (`res://data/schemas/skills.json`)
```json
{
  "atk_01": {
    "next_combo_id": "atk_02",
    "startup_sec": 0.12,
    "active_sec": 0.10,
    "recovery_sec": 0.24,
    "damage_mult": 1.0,
    "stamina_cost": 0.0,
    "vfx_id": "vfx_slash_01",
    "sfx_id": "sfx_swing_01",
    "apply_status_id": ""
  },
  "atk_02": {
    "next_combo_id": "",
    "startup_sec": 0.15,
    "active_sec": 0.12,
    "recovery_sec": 0.30,
    "damage_mult": 1.35,
    "stamina_cost": 0.0,
    "vfx_id": "vfx_slash_02",
    "sfx_id": "sfx_swing_02",
    "apply_status_id": "status_armor_break"
  }
}
```

### 1.2. Đỡ Đòn, Phản Đòn (`Block & Perfect Parry`) & Bộ Đệm Lệnh (`Input Buffer`)
1. **Input Buffering (`0.15s`):** Ghi nhận thao tác bấm nút trong `150ms` cuối của đòn đánh để tự động thi triển ngay khi hết pha thu chiêu.
2. **Đỡ Đòn Thường (`STATE_GUARD`):** Giữ nút phòng thủ giảm `70%` sát thương, trừ Thể lực tỷ lệ thuận lực đánh; cạn Thể lực bị `STATE_STAGGER`.
3. **Phản Đòn Chuẩn Thời Điểm (`Perfect Parry — 0.15s`):**
   * Bấm phòng thủ trong `0.15s` trước va chạm -> Vô hiệu hóa **`100%`** sát thương, không mất Thể lực, kích hoạt **Hit-Stop (`0.05s`)**, phát tia lửa từ `VfxPool`, gây choáng `STATE_STAGGER` và mở khóa `counter_skill_id` trong `1.5s`.

### 1.3. Truy Vấn Hitbox Chuẩn C++ `PhysicsServer3D` (`res://source/gameplay/combat/combat_loop.gd`)
```gdscript
# res://source/gameplay/combat/combat_loop.gd
class_name CombatLoop
extends SubsystemContract

const HITBOX_MASK_ENEMY: int = 1 << 4 # Layer 5: EnemyHurtbox
const MAX_HIT_RESULTS: int = 16

var _sphere_shape: SphereShape3D = SphereShape3D.new()
var _query: PhysicsShapeQueryParameters3D = PhysicsShapeQueryParameters3D.new()

func on_subsystem_init() -> void:
	_sphere_shape.radius = 2.2
	_query.shape = _sphere_shape
	_query.collide_with_areas = true
	_query.collide_with_bodies = false
	_query.collision_mask = HITBOX_MASK_ENEMY

func query_melee_targets(world_space_rid: RID, origin: Vector3, radius: float, exclude_rids: Array[RID]) -> Array[Dictionary]:
	_sphere_shape.radius = radius
	_query.transform = Transform3D(Basis.IDENTITY, origin)
	_query.exclude = exclude_rids
	var direct_state: PhysicsDirectSpaceState3D = PhysicsServer3D.space_get_direct_state(world_space_rid)
	if direct_state == null:
		return []
	return direct_state.intersect_shape(_query, MAX_HIT_RESULTS)
```

---

## 2. TRẠNG THÁI BẤT LỢI (`StatusEffect`) & PHÂN LOẠI LOÀI (`SpeciesType`)

### 2.1. Hiển Thị Trạng Thái Bất Lợi Kép (`res://source/gameplay/combat/status_effect.gd`)
* **Lớp 1 — Toàn thân (`Shader & Socket VFX`):**
  * `STUN`: Vòng sao từ `VfxPool` gắn `HeadTopSocket` + gục người.
  * `FREEZE`: `set_instance_shader_parameter(&"freeze_amount", 1.0)` + khóa `AnimationTree`.
  * `BURN` / `POISON`: Hạt lửa/khói độc từ `VfxPool` gắn `ChestSocket`.
* **Lớp 2 — Icon 2D:** Chỉ hiện dưới thanh máu Boss/Mục tiêu đang khóa ở mép trên màn hình.

### 2.2. Phân Loại Sinh Vật Theo Loài (`res://data/schemas/species.json`)
| Mã Loài (`SpeciesType`) | Miền Vận Động (`LocomotionDomain`) | Quy Tắc Vật Lý & Năng Lực Bắt Buộc |
| :--- | :--- | :--- |
| **`BEAST` / `HUMANOID` / `CONSTRUCT`** | `TERRESTRIAL` *(Mặt đất)* | Chịu trọng lực mặt đất (`is_on_floor()`), cấm gắn `FlightAbility`, dừng trước vực sâu. |
| **`AVIAN` / `DRAGON` / `SKY_SPIRIT`** | `AERIAL` *(Phi hành)* | Gắn `FlightAbility`, tuần tra ở `preferred_altitude`, hạ cánh khi bị `STUN` hoặc `FREEZE`. |
| **`AQUATIC` / `AMPHIBIAN`** | `AMPHIBIOUS` *(Lưỡng cư)* | Di chuyển bình thường cả trên cạn lẫn dưới vùng mặt nước `stylized_water`. |
| **`WRAITH` / `ELEMENTAL`** | `ETHEREAL` *(Phi vật thể)* | Lơ lửng cố định `0.8m` (`hover_offset`), miễn nhiễm bẫy mặt đất. |

---

## 3. TRÍ TUỆ NHÂN TẠO (`EnemyAi`) & THOẠI NỔI (`SpeechBubble`)

1. **Máy Trạng Thái (`res://source/gameplay/actors/enemy_ai.gd`):**
   * `AI_PATROL` (`8.0m` quanh neo) -> `AI_PURSUIT` (`14.0m`, leash `24.0m`) -> `AI_TELEGRAPH` (cảnh báo đỏ `0.35s`).
   * Khi gặp vật cản phức tạp, dùng **`NavigationServer3D.map_get_path()`** tối đa `4Hz`, cấm tự viết A* bằng GDScript.
   * Khi `VisibleOnScreenNotifier3D` báo ra ngoài màn hình -> hạ AI xuống **`5Hz`**, tắt `AnimationTree`.
2. **Thoại Nổi (`SpeechBubble`):** Lấy từ `FloatingUiPool` hiện trên đầu Boss khi chuyển Phase/tung chiêu tối thượng (`2.5s`).


================================================================================
# GDD-03: UNIFIED COMPANION SYSTEM, BLOODLINE EVOLUTION & GEAR
**DOCUMENT ID:** `GDD-03` | **MODULE PATHS:** `res://source/gameplay/companions/`, `source/gameplay/progression/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `GDD-01`, `GDD-02`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Hệ thống **Thú Cưng (`Pet`)**, **Linh Sủng (`Spirit Beast`)** và **Pháp Khí (`Sacred Artifact`)** dùng chung một lõi phát triển **`BloodlineTrait`**. Tuyệt đối cấm dùng `NavigationAgent3D` cho Thú cưng/Linh sủng đi theo nhân vật; bắt buộc dùng **Rubber-Banding `FollowAnchor` + `Distance Warp`**.

---

## 1. HỆ THỐNG THÚ CƯNG & LINH SỦNG (`CompanionActor` + `CompanionPool`)

### 1.1. Phân Tầng Bậc Tiến Hóa (`CompanionTier`)
Thú cưng và Linh sủng dùng chung cấu trúc `CompanionActor` (`res://source/gameplay/companions/companion_actor.gd`) tái sử dụng từ `CompanionPool`:

1. **Bậc 1 — Thú Cưng (`TIER_PET` — Bạn Đồng Hành Phi Chiến Đấu):**
   * **Vai trò:** Đi theo bên cạnh nhân vật, **không có AI tấn công quái vật**.
   * **Tính năng:** Hào quang cộng chỉ số thụ động (`Passive Aura`) + tự động hút vật phẩm rơi (`LootDrop`) trong bán kính `10.0m`.
2. **Bậc 2 — Linh Sủng (`TIER_SPIRIT_BEAST` — Chiến Hữu Hỗ Trợ Chiến Đấu):**
   * **Điều kiện mở khóa:** Đột phá qua `BloodlineTrait`.
   * **Tính năng:** Đổi ngoại hình trưởng thành, kích hoạt AI hỗ trợ chiến đấu; nếu có `"can_fly": true` trong `res://data/schemas/companions.json` sẽ gắn `FlightAbility` để làm thú cưỡi bay 3D.

### 1.2. Thuật Toán Di Chuyển Rubber-Banding Steering (Cấm NavMesh)
* Bám theo điểm neo vô hình sau vai trái Player (`CompanionFollowAnchor`) bằng nội suy vận tốc mượt (`lerp()`).
* **Distance Warp:** Khoảng cách vượt `12.0m` lập tức phát VFX nhỏ từ `VfxPool` và dịch chuyển ngay về cạnh `CompanionFollowAnchor`.
* **3 Chế Độ Nhanh Trên HUD:** `MODE_COMBAT` / `MODE_SUPPORT` / `MODE_STOWED`.

---

## 2. HỆ THỐNG HUYẾT MẠCH & PHÁP KHÍ (`BloodlineTrait`)

* **`BloodlineTrait` (`res://source/gameplay/companions/bloodline_trait.gd`):** Dùng chung một cấu trúc cho cả Thú cưng/Linh sủng và Pháp khí:
  * **Kích Hoạt Nút Huyết Mạch (`Node 1 -> Node 10`):** Cộng dồn `%ATK`, `%CritRate`, `%ElementalDMG`.
  * **Đột Phá Phẩm Chất (`Ascension`):** Đủ 10 nút thì dùng Đan Dược Đột Phá nâng bậc (*Phàm Thú -> Linh Thú -> Thánh Thú -> Thần Thú*).

---

## 3. HỆ THỐNG TRANG BỊ 8 Ô, CHỈ SỐ & RƠI ĐỒ (`PlayerModel` & `LootDrop`)

### 3.1. `PlayerModel` (`res://source/gameplay/progression/player_model.gd`)
* Kế thừa `SaveableContract` (`CURRENT_SCHEMA_VERSION`, `serialize_state()`, `migrate_save_data()`).
* **8 Ô Trang Bị Chuẩn:** `MAIN_WEAPON`, `SUB_WEAPON`, `HELMET`, `ARMOR`, `GLOVES`, `BOOTS`, `ACCESSORY_1`, `ACCESSORY_2` + `Mount Slot`.
* Mỗi lần mặc/tháo trang bị hoặc nâng `BloodlineTrait`, tính lại tổng chỉ số (`MaxHP`, `MaxStamina`, `ATK`, `DEF`, `CritRate`, `CritMult`, `MoveSpeed`) và gọi `SaveSubsystem.save_contract_object(self)`.

### 3.2. `LootDrop` (`res://source/gameplay/actors/loot_drop.gd`)
* Kế thừa `PoolableContract`, lấy từ `ActorPool`, văng parabol nhẹ kèm cột sáng phân biệt độ hiếm.
* Bật lực hút bay về Player (`3.5m`) hoặc Companion ở `MODE_SUPPORT` (`10.0m`).
* Khi nhặt: cộng túi đồ, ghi `SaveSubsystem`, phát SFX qua `AudioPool`, gọi `SpatialCullingSubsystem.unregister_visual()` và `request_return_to_pool()`.


================================================================================
# GDD-04: MOBILE UI/UX (2026-2027), 3-TAB INVENTORY & FULL SETTINGS
**DOCUMENT ID:** `GDD-04` | **MODULE PATHS:** `res://source/gameplay/ui/` | **DEPENDENCIES:** `STD-00`, `TDD-01..04`, `GDD-01..03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Toàn bộ giao diện đặt tại `res://source/gameplay/ui/`, tự động neo theo vùng an toàn màn hình tai thỏ/nốt ruồi qua `SignalSubsystem.ui_safe_area_updated` (`DisplayServer.get_display_safe_area()`), và tuyệt đối không cấp phát rác khi hiện số sát thương hay bong bóng thoại (`FloatingUiPool`).

---

## 1. GIAO DIỆN CHIẾN ĐẤU (`CombatHud` & `TouchPad`)

### 1.1. Bố Cục HUD Neo Viền Thông Minh (`res://source/gameplay/ui/combat_hud.tscn/.gd`)
* **Góc Trên Bên Trái:** Thanh HP + Stamina (Delayed Damage Bar), hàng `StatusEffectIcons`, nút chuyển nhanh 3 chế độ Pet.
* **Mép Trên Giữa Màn Hình:** Boss/Target Lock-on HUD (Tên, HP nhiều tầng, Stagger Gauge, Status Icons).
* **Góc Trên Bên Phải:** Minimap tròn xoay theo Camera + Dãy nút gọn nhẹ mở `InventoryView`, Bản đồ lớn, `SettingsView`, `EmoteWheel` (`😊`), và Cổng Wiki Web (`LiveOpsSubsystem.open_portal_page()`).

### 1.2. Thẻ Tên (`NameTags`), Thoại Nổi (`SpeechBubble`) & Biểu Cảm (`EmoteWheel`)
1. **Quy Tắc Thẻ Tên (`FloatingUiPool` — `res://source/gameplay/ui/floating_ui_pool.gd`):**
   * Quái thường chỉ hiện thanh máu siêu mảnh trên đầu trong **`3.0s` sau khi bị đánh**.
   * `NameTag` chỉ dùng cho: **(1)** NPC nhiệm vụ (`!` / `?`), **(2)** Thú cưng/Linh sủng (tùy chọn bật/tắt trong `SettingsView`), và **(3)** Cổng dịch chuyển / Điểm tương tác.
2. **Bong Bóng Lời Thoại Nổi (`SpeechBubble`):** Hiện trên đầu Boss (`2.5s`) hoặc NPC khi đi ngang (`6.0m`).
3. **Vòng Tròn Biểu Cảm (`EmoteWheel` — `res://source/gameplay/ui/emote_wheel.tscn/.gd`):** `6–8` ô biểu cảm chạm-vuốt-thả; tự hủy ngay khi nhân vật di chuyển hoặc bị tấn công.

### 1.3. Điều Khiển Cảm Ứng (`TouchPad` — `res://source/gameplay/ui/touch_pad.gd`) & Lock-on
* **Nửa Trái:** Joystick `Floating` / `Fixed` tích hợp **Sprint Lock** (kéo kịch lên trên 1s).
* **Nửa Phải:** Nút Đánh Thường, 3 Nút Kỹ Năng, 1 Lướt/Lăn, 1 Đỡ/Parry và nút Chuyển chế độ Bay (đổi sang `Boost`, `Calibrate`, `Hạ cánh`).
* **Thuật Toán Khóa Mục Tiêu Định Hướng (`Directional Auto Lock-on %`):**
  `Score = (dot(joystick_dir_3d, dir_to_enemy) * 0.7) + ((1.0 - dist / max_range) * 0.3)`
  Ở mức bán tự động (`1%–99%`), chỉ xoay hướng đánh trong hình nón `±45°`; kéo Joystick quay ngược lại sẽ nhả khóa tức thì.

---

## 2. BALO 3-TAB (`InventoryView` — `res://source/gameplay/ui/inventory_view.tscn/.gd`)

1. **Tab 1 — Trang Bị & Nhân Vật:** Sân khấu 3D xoay 360° + 8 Ô Trang Bị + Ô Phương Tiện Bay + Bảng chỉ số tổng hợp.
2. **Tab 2 — Balo / Kho Đồ:** Lọc nhanh, lưới vật phẩm theo màu độ hiếm, nút Trang Bị/Sử Dụng/Cường Hóa/Vứt Bỏ và nút mở **`LoreModal`** (`res://source/gameplay/ui/lore_modal.tscn/.gd`) nạp `.bbcode` theo yêu cầu.
3. **Tab 3 — Linh Sủng, Huyết Mạch & Kỹ Năng:** Khai mở 10 nút `BloodlineTrait`, đột phá tiến hóa, và gán kỹ năng ra HUD.

---

## 3. FULL BỘ CÀI ĐẶT (`SettingsView` — `res://source/gameplay/ui/settings_view.tscn/.gd`)

Lưu toàn bộ qua `ConfigSubsystem` (`user://config/preferences.cfg`) và áp dụng ngay lập tức:

### Tab 1: Đồ Họa (`Graphics`)
1. **Quality Presets:** *Mượt / Cân bằng / HD / Cực đại / Tùy chỉnh*.
2. **Frame Rate:** `30` / `60` / `90` / `120 FPS` (lọc theo `DisplayServer.screen_get_refresh_rate()`).
3. **Render Scale:** `60%` / `75%` / `90%` / `100%` (`Viewport.SCALING_3D_MODE_BILINEAR`).
4. **Anti-Aliasing:** `Off` / `FXAA` / `MSAA 2x` / `MSAA 4x` (cấm MSAA 8x; tự tắt `use_depth_foam` trên nước khi bật MSAA để tránh resolve tile memory).
5. **Shadows:** `Off` / `Low (1024)` / `Med (2048)` / `High (4096)`.
6. **Chunk Render Distance:** `1` -> `Max World Chunks` (trần phần cứng `16` Chunks = `512m`).
7. **VFX Quality:** `Off` / `Low` / `Medium` / `High` (điều chỉnh ngân sách `VfxPool`).
8. **Show Companion NameTag:** `Bật / Tắt`.
9. **Brightness:** `0.7 – 1.3`.
10. **Dynamic Resolution Scaling (DRS):** `Bật / Tắt`.
11. **Gói Shader Cộng Đồng:** Nút mở **`ShaderPackModal`** (`res://source/gameplay/ui/shader_pack_modal.tscn/.gd`).

### Tab 2: Điều Khiển, Chiến Đấu & Cảm Biến (`Controls, Combat & Gyro`)
1. **Chế Độ Joystick:** `Floating` / `Fixed`.
2. **Camera Sensitivity:** `20% – 200%`.
3. **Auto Lock-on Assist:** `0% – 100%` (mặc định `65%`).
4. **Combat Camera Assist Speed:** `0% – 100%`.
5. **Flight Gyroscope:** `Bật / Tắt` + Độ nhạy `20% – 200%`.
6. **Customize HUD Layout:** Kéo thả vị trí, tỷ lệ và độ mờ các nút trên HUD.

### Tab 3: Âm Thanh (`Audio`)
1. **Master Volume**, **BGM Volume**, **SFX Volume**, **Voice Volume** (`0% – 100%`) và **UI Click SFX** (`Bật / Tắt`) — áp dụng trực tiếp vào `AudioServer` Buses.

### Tab 4: Ngôn Ngữ & Hệ Thống (`Language & System`)
1. **Ngôn Ngữ:** Tiếng Việt / English (nạp lại `.po` vào `TranslationServer`).
2. **Cổng Thông Tin Web:** Trang Chủ, Wiki, Hướng Dẫn (`LiveOpsSubsystem`).
3. **Dữ Liệu & Cập Nhật:** Phiên bản Patch, kiểm tra Patch thủ công, dọn `user://cache/`.
4. **Thoát Trò Chơi An Toàn (`Save & Exit Game`):** Gọi `PlatformSubsystem.request_graceful_shutdown()`.


