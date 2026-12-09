# 00. ARCHITECTURE STANDARDS, CONTRACTS & AAA PROJECT TREE
**DOCUMENT ID:** `STD-00` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)

> **CHỈ THỊ TỐI CAO CHO AI (GHI ĐÈ MỌI QUY TẮC CŨ):** Tài liệu này là chuẩn mực gốc về cấu trúc thư mục, quy tắc đặt tên (DRY Naming Conventions), hệ thống hợp đồng giao tiếp (`Contracts`) và luật biên dịch Godot 4.7.2. Mọi tệp tài liệu và mã nguồn trong dự án bắt buộc tuân thủ 100% các định danh và đường dẫn dưới đây.

---

## 1. LUẬT AUTOLOAD & QUY TẮC ĐẶT TÊN CHUẨN STUDIO AAA (GDSCRIPT 2.0)

### 1.1. Luật Chống Xung Đột Định Danh Autoload (Godot 4.7.2 Compiler Rule)
* **Nghiêm cấm dùng `class_name` cho Script Autoload:** Trong Godot 4.7.2, khi `GameEngine` đã được đăng ký trong `project.godot` dưới mục `[autoload]`, tệp `res://source/engine/kernel/game_engine.gd` **TUYỆT ĐỐI KHÔNG ĐƯỢC KHAI BÁO `class_name GameEngine`** (chỉ dùng `extends Node`), nếu không trình biên dịch sẽ báo lỗi xung đột định danh toàn cục (*Class hides a global script class*).
* **Duy nhất 1 Autoload:** Toàn bộ dự án chỉ có duy nhất `GameEngine` trong `[autoload]`. Mọi hệ thống con kế thừa `SubsystemContract` và đăng ký động thông qua `GameEngine.register_subsystem()`.

### 1.2. Quy Chuẩn Đặt Tên DRY & Hậu Tố Kiến Trúc (No Redundant Naming)
* **Cấm lặp tên thư mục cha:** File nằm trong `movement/` đặt tên là `flight_ability.gd` (`class_name FlightAbility`) và `ground_locomotion.gd` (`class_name GroundLocomotion`), cấm đặt `movement_ground_locomotion_controller.gd`.
* **Cấm từ rác & ghép đôi hậu tố:** Loại bỏ hoàn toàn `Manager`, `Controller`, `Helper`, `Handler`, `Utils`, và cấm ghép đôi như `CapabilityComponent`.
* **Bảng Hậu Tố Chuẩn:**
  * `*Contract` (`SubsystemContract`, `PoolableContract`, `SaveableContract`, `CullableContract`): Lớp giao tiếp trừu tượng đặt tại `source/engine/contracts/`.
  * `*Subsystem` (`SaveSubsystem`, `SpatialCullingSubsystem`, `LiveOpsSubsystem`): Hệ thống dịch vụ lõi thuộc `GameEngine`.
  * `*Pool` (`ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`): Bể cấp phát tĩnh chuyên biệt.
  * `*Ability` / `*Trait` (`FlightAbility`, `BloodlineTrait`): Thành phần năng lực độc lập gắn rời cho thực thể.
  * `*Model` (`PlayerModel`): Cấu trúc dữ liệu thuần túy (Pure Data).
  * `*View` / `*Hud` / `*Modal` (`CombatHud`, `InventoryView`, `SettingsView`, `LoreModal`): Giao diện UI/UX.

---

## 2. HỆ THỐNG HỢP ĐỒNG GIAO TIẾP (`res://source/engine/contracts/`)

Để tầng `source/engine/` tái sử dụng 100% cho bất kỳ game nào mà không phụ thuộc vào `source/gameplay/`, mọi tương tác giữa Engine và Gameplay đều đi qua **4 Lớp Hợp Đồng Trừu Tượng**:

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

func on_pool_acquire(_spawn_context: Dictionary) -> void:
	pass

func on_pool_release() -> void:
	pass
```

```gdscript
# 3. res://source/engine/contracts/saveable_contract.gd
class_name SaveableContract
extends RefCounted

func write_to_storage(_save_sys: SaveSubsystem) -> void:
	pass

func read_from_storage(_save_sys: SaveSubsystem) -> void:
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

## 3. MÃ NGUỒN `game_engine.gd` CHUẨN XÁC (KHÔNG `class_name`)

```gdscript
# res://source/engine/kernel/game_engine.gd
# LƯU Ý: Tệp này là Autoload duy nhất trong project.godot -> CẤM thêm class_name!
extends Node

static var _instance: Node = null
var _subsystems: Dictionary[Script, SubsystemContract] = {}
var _ordered_list: Array[SubsystemContract] =

func _enter_tree() -> void:
	if _instance != null and _instance != self:
		queue_free()
		return
	_instance = self

static func register_subsystem(subsystem_script: Script) -> SubsystemContract:
	if _instance == null:
		return null
	if _instance._subsystems.has(subsystem_script):
		return _instance._subsystems[subsystem_script]
	var instance: SubsystemContract = subsystem_script.new() as SubsystemContract
	instance.name = StringName(subsystem_script.get_global_name())
	_instance.add_child(instance)
	_instance._subsystems[subsystem_script] = instance
	_instance._ordered_list.append(instance)
	instance.on_subsystem_init()
	return instance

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
		_instance._ordered_list[i].on_subsystem_shutdown()
		_instance._ordered_list[i].queue_free()
	_instance._ordered_list.clear()
	_instance._subsystems.clear()
```

---

## 4. BẢN ĐỒ CÂY THƯ MỤC CHUẨN STUDIO AAA (`res://`)

```text
res://
├── llms.txt                                     [Chỉ mục gốc cho AI]
├── project.godot                                [Duy nhất 1 Autoload: GameEngine]
├── .github/workflows/build-ai-context.yml       [Auto-bundle docs -> AI_FULL_CONTEXT.md]
│
├── docs/                                        [Tài liệu TDD (engine/) & GDD (gameplay/)]
│   ├── 00_ARCHITECTURE_STANDARDS_AND_TREE.md    (Chuẩn mực gốc, Contracts & Project Tree)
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
    ├── main.tscn/.gd                            [Điểm khởi chạy duy nhất]
    │
    ├── engine/                                  [TẦNG 1: CORE ENGINE FRAMEWORK TÁI SỬ DỤNG 100%]
    │   ├── contracts/                           [Hợp đồng giao tiếp trừu tượng]
    │   │   ├── subsystem_contract.gd            (class_name SubsystemContract)
    │   │   ├── poolable_contract.gd             (class_name PoolableContract)
    │   │   ├── saveable_contract.gd             (class_name SaveableContract)
    │   │   └── cullable_contract.gd             (class_name CullableContract)
    │   ├── kernel/                              [Điều phối lõi & Vòng đời thiết bị]
    │   │   ├── game_engine.gd                   (Autoload duy nhất - KHÔNG class_name)
    │   │   ├── signal_subsystem.gd              (class_name SignalSubsystem)
    │   │   ├── config_subsystem.gd              (class_name ConfigSubsystem)
    │   │   ├── platform_subsystem.gd            (class_name PlatformSubsystem)
    │   │   └── audio_pool.gd                    (class_name AudioPool)
    │   ├── memory/                              [Quản lý RAM 2 tầng & Dynamic Resolution]
    │   │   └── memory_subsystem.gd              (class_name MemorySubsystem)
    │   ├── storage/                             [Lưu trữ cục bộ LevelDB WAL/ZSTD]
    │   │   ├── wal_storage.gd                   (class_name WalStorage)
    │   │   └── save_subsystem.gd                (class_name SaveSubsystem)
    │   ├── live_ops/                            [Cập nhật nóng Fail-Safe & Web tĩnh]
    │   │   └── live_ops_subsystem.gd            (class_name LiveOpsSubsystem)
    │   ├── rendering/                           [Đồ họa Mobile, PSO Cache, VFX & MultiMesh]
    │   │   ├── pso_prewarmer.gd                 (class_name PsoPrewarmer)
    │   │   ├── vfx_pool.gd                      (class_name VfxPool)
    │   │   ├── environment_fx.gd                (class_name EnvironmentFx)
    │   │   └── multimesh_scatter.gd             (class_name MultiMeshScatter)
    │   └── spatial/                             [Lưới lọc hiển thị không gian 32x32m]
    │       └── spatial_culling_subsystem.gd     (class_name SpatialCullingSubsystem)
    │
    └── gameplay/                                [TẦNG 2: LOGIC GAMEPLAY ACTION-RPG]
        ├── catalog/                             [Kho dữ liệu & Đa ngôn ngữ]
        │   ├── catalog_subsystem.gd             (class_name CatalogSubsystem)
        │   └── locale_subsystem.gd              (class_name LocaleSubsystem)
        ├── world/                               [Thế giới thống nhất & Vùng bản đồ]
        │   ├── world_state.gd                   (class_name WorldState)
        │   └── valley_region.tscn
        ├── movement/                            [Vận động mặt đất & Năng lực Bay độc lập]
        │   ├── ground_locomotion.gd             (class_name GroundLocomotion)
        │   └── flight_ability.gd                (class_name FlightAbility)
        ├── combat/                              [Chiến đấu hướng dữ liệu 60Hz]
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
        ├── progression/                         [Chỉ số & Túi đồ nhân vật]
        │   └── player_model.gd                  (class_name PlayerModel)
        └── ui/                                  [Giao diện Mobile 2026-2027]
        ├── boot_view.tscn/.gd               (class_name BootView)
        ├── shutdown_view.tscn/.gd           (class_name ShutdownView)
        ├── combat_hud.tscn/.gd              (class_name CombatHud)
        ├── touch_pad.gd                     (class_name TouchPad)
        ├── floating_ui_pool.gd              (class_name FloatingUiPool)
        ├── emote_wheel.tscn/.gd             (class_name EmoteWheel)
        ├── inventory_view.tscn/.gd          (class_name InventoryView)
        ├── lore_modal.tscn/.gd              (class_name LoreModal)
        └── settings_view.tscn/.gd           (class_name SettingsView)
```
