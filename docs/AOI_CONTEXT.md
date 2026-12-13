# MASTER CONTEXT (TDD + GDD)
Generated automatically from docs/engine/ and docs/gameplay/. Do not edit directly.

================================================================================
# 00. Master Plan, Refactoring Blueprint & Modular Documentation Architecture

**Document ID:** `PLAN-00`  
**Target Engine:** Godot Engine v4.8-Stable (GDScript 2.0 + C++ Servers)  
**Target Renderer:** `gl_compatibility` (OpenGL ES 3.0 / ANGLE — Universal Mobile & Cross-Device)  
**Target Platform:** Android & iOS (100% Pure Offline Singleplayer + Fail-Safe Static CDN Patching)

---

## 1. Phân Tích Tài Liệu Cũ & Lý Do Tái Cấu Trúc Toàn Diện

Tài liệu gốc (`AOI_CONTEXT_73251ebe.md`) được sinh từ mô hình gom gọn 9 tệp (`STD-00`, `TDD-01..04`, `GDD-01..04`) nhắm mục tiêu Godot 4.7.2 và `mobile` renderer (Vulkan/Metal). Việc giữ cấu trúc cũ gây ra 6 vấn đề nghiêm trọng trong vận hành thực tế:

| Hạng Mục | Kiến Trúc Cũ (9 Files / 4.7.2) | Kiến Trúc Mới (34 Files / Godot 4.8-Stable) |
| :--- | :--- | :--- |
| **Renderer** | `mobile` (Vulkan) — lỗi tương thích, treo shader trên GPU Mali/Adreno đời trung & cũ | **`gl_compatibility`** (GLES3 / ANGLE) — tương thích 99.8% thiết bị, không vỡ driver, biên dịch tức thì |
| **Tổ Chức Tài Liệu** | Gom 9 file lớn, nhiều hệ thống chồng chéo (ví dụ Pool nằm chung LevelDB, Culling nằm chung Shader) | **34 tài liệu độc lập** (`1` Master Plan + `6` Standards + `15` Engine + `12` Gameplay) — mỗi hệ thống 1 file `.md` chuyên sâu |
| **Quy Tắc Đặt Tên** | Còn lẫn lộn hậu tố (`_fx`, `WorldState` kiêm streaming, thiếu tách module bảo mật) | **Chuẩn DRY AAA** — tên ngắn gọn theo ngữ cảnh thư mục, 1 trách nhiệm duy nhất, PascalCase chuẩn |
| **C++ Server Usage** | Dùng một phần `PhysicsServer3D` & `RenderingServer` | **100% C++ Server First** — chuẩn hóa cả `Crypto`, `AESContext`, `HMACContext`, `WorkerThreadPool`, `AudioServer`, `TranslationServer`, `NavigationServer3D` |
| **Tối Ưu RAM & CPU** | Khoảng 350–450MB RAM, chưa tách luồng nén/mã hóa đồng nhất cho Config & Cache | **Giảm 30–40% RAM/VRAM** nhờ GLES3 texture streaming, `PackedByteArray` ring buffer, `StringName` interning, zero-allocation tick |
| **Bảo Mật Dữ Liệu** | Chỉ có SHA-256 checksum chống hỏng file (không mã hóa, đọc được trực tiếp bằng hex/var_to_bytes) | **Mã hóa toàn bộ dữ liệu người dùng (`AES-256-CBC` + `HMAC-SHA256`)** cho Save, World Delta, Config, ShaderPack & Patch integrity |

---

## 2. Tại Sao Bắt Buộc Dùng `gl_compatibility` Thay Cho `mobile` & `forward_plus`

1. **Loại bỏ `forward_plus`:** Chỉ thiết kế cho Desktop/PC (Vulkan Compute + Clustered Forward+ + RD), tiêu tốn quá nhiều băng thông VRAM và điện năng, hoàn toàn không phù hợp di động.
2. **Loại bỏ `mobile` (Vulkan):** Trên Android thực tế, trình điều khiển Vulkan ở hàng loạt GPU (Mali-G52/G57, Adreno 610/619, PowerVR) thường xuyên gặp lỗi biên dịch Pipeline State Object (PSO), rò rỉ VRAM khi chuyển cảnh, đen màn hình với depth buffer, hoặc giật khung hình không thể kiểm soát.
3. **Chọn `gl_compatibility` trên Godot v4.8-Stable:**
   * Chạy trên nền OpenGL ES 3.0 / ANGLE ổn định lâu đời nhất trên Android và iOS.
   * Thời gian biên dịch shader siêu nhỏ, loại bỏ hoàn toàn hiện tượng khựng game (shader compilation stutter) đặc trưng của Vulkan.
   * Bộ nhớ đệm khung hình (Framebuffer) và ngân sách kết cấu (Texture Memory) nhẹ hơn đáng kể, phù hợp mục tiêu máy 3GB–4GB RAM.
   * **Lưu ý kỹ thuật `gl_compatibility`:** Không dùng Compute Shader, không dùng `RenderingDevice` trực tiếp, không dùng `DEPTH_TEXTURE` kèm MSAA 3D trên tile-based GPU, tuân thủ giới hạn tối đa 16 sampler / 16 instance uniform trên mỗi shader và dùng `CURRENT_RENDERER == RENDERER_COMPATIBILITY` trong GLSL.

---

## 3. Bản Đồ Bộ Tài Liệu 34 Hệ Thống (Cấm Gộp Chung)

### Nhóm 0: Master Plan (`docs/`)
* `00_master_plan_and_architecture.md` — Kế hoạch tổng thể, bảng di trú kiến trúc và đồ thị phụ thuộc.

### Nhóm 1: Standards (`docs/standards/`)
1. `01_godot_48_gl_compatibility_config.md` — Cấu hình `project.godot`, giới hạn phần cứng GLES3 và 10 luật biên dịch GDScript 2.0.
2. `02_dry_naming_and_project_tree.md` — Cây thư mục chuẩn AAA (`res://` & `user://`) và quy chuẩn đặt tên DRY.
3. `03_cpp_server_laws.md` — Luật bắt buộc sử dụng Godot C++ Servers (`RenderingServer`, `PhysicsServer3D`, `AudioServer`, `Crypto`, v.v.).
4. `04_abstract_contracts.md` — 5 Hợp đồng giao tiếp trừu tượng (`SubsystemContract`, `PoolableContract`, `SaveableContract`, `CullableContract`, `EncryptableContract`).
5. `05_data_schemas_specification.md` — Đặc tả đầy đủ 8 file JSON Schema và mẫu `.po`/`.bbcode`.
6. `06_asset_pipeline_and_import_budgets.md` — Ngân sách đa giác/xương, nén ETC2/ASTC, ORM packing, Audio và hợp đồng Socket Skeleton3D.

### Nhóm 2: Core Engine (`docs/engine/`) — Tái sử dụng 100%
7. `01_kernel_and_boot_orchestrator.md` — `GameEngine` (không `class_name`), Boot 6 pha, tách nhịp 60Hz Physics / 30–120Hz Render.
8. `02_signal_bus_and_event_contracts.md` — `SignalSubsystem` định tuyến sự kiện zero-allocation.
9. `03_config_and_hardware_presets.md` — `ConfigSubsystem` khảo sát thiết bị tự động và lưu cấu hình mã hóa.
10. `04_platform_lifecycle_and_safe_shutdown.md` — `PlatformSubsystem` xử lý Pause/Resume 0ms, nút Back Android và quy trình tắt an toàn 4 bước.
11. `05_memory_budget_and_dynamic_resolution.md` — `MemorySubsystem`, kiến trúc RAM 2 tầng (< 320MB mục tiêu) & Dynamic Resolution Scaling (DRS).
12. `06_object_pooling_architecture.md` — Kiến trúc bể cấp phát tĩnh chống rác bộ nhớ (Zero-Runtime-Allocation).
13. `07_storage_wal_and_compaction.md` — `WalStorage` & `SaveSubsystem` chuẩn LSM-Tree (SSTable + Backup + WAL + ZSTD đa luồng đồng bộ `TaskID`).
14. `08_security_and_data_encryption.md` — `CryptoKeystore` & `EncryptedWalStorage` (`AES-256` + `HMAC-SHA256`, fallback khóa phần cứng, xóa sạch RAM).
15. `09_spatial_culling_and_lod.md` — `SpatialCullingSubsystem` lưới 32x32m `O(1)`, Culling 3 tầng & Altitude Culling > 25m.
16. `10_rendering_multimesh_and_shaders.md` — `PsoPrewarmer`, `MultiMeshScatter`, `EnvironmentFx`, chuẩn GLES3 cho 3 shader lõi.
17. `11_vfx_and_audio_pools.md` — `VfxPool` (Ring-Buffer) & `AudioPool` (Priority Stealing + `AudioServer` Buses + `AudioStreamPolyphonic`).
18. `12_shader_pack_sandbox.md` — `ShaderPackSubsystem` kiểm duyệt ZIPReader, whitelist 7 slots và cách ly mã độc.
19. `13_live_ops_cdn_and_patching.md` — `LiveOpsSubsystem` cập nhật nóng Fail-Safe qua Cloudflare/GitHub Pages + xác thực SHA-256/HMAC.
20. `14_android_ios_export_and_release.md` — Cấu hình `export_presets.cfg` Android (AAB/Gradle/arm64-v8a) & iOS, ký số và đóng gói `.pck`.
21. `15_automated_qa_and_ci_verification.md` — Cổng kiểm định Headless CI, Unit Test mã hóa/WAL/Culling và Checklist đo hiệu năng máy thật.

### Nhóm 3: Gameplay Systems (`docs/gameplay/`)
22. `01_catalog_and_data_pipeline.md` — `CatalogSubsystem` & `CatalogValidator` (`O(1)` `StringName` table, kiểm tra vòng lặp combo).
23. `02_localization_two_tier.md` — `LocaleSubsystem` 2 tầng (`.po` trong `TranslationServer` C++ & `.bbcode` nạp theo yêu cầu).
24. `03_world_streaming_and_regions.md` — `WorldState` chuyển vùng bất đồng bộ qua `ResourceLoader.load_threaded_request()`.
25. `04_ground_locomotion_and_mobility.md` — `GroundLocomotion` mặt đất không I-frames miễn phí & kỹ năng lướt/lăn cấu hình JSON.
26. `05_modular_gyro_flight.md` — `FlightAbility` gắn rời + Complementary Filter chống trôi con quay hồi chuyển.
27. `06_combat_loop_and_hitbox_queries.md` — `CombatLoop`, `CombatFormulas`, `PhysicsServer3D` direct queries, Input Buffer & Perfect Parry `0.15s`.
28. `07_status_effects_and_species.md` — `StatusEffect` hiển thị kép & bảng quy tắc `SpeciesType` / `LocomotionDomain`.
29. `08_enemy_ai_and_swarm_vat.md` — `EnemyAi` (`NavigationServer3D` 4Hz), `SwarmMultiMesh` (VAT 1 Draw Call), `CombatActor`, `ActorPool`, `LootDrop`.
30. `09_companions_and_bloodline.md` — `CompanionActor`, `CompanionPool`, `BloodlineTrait` 10 nút & Rubber-Banding Steering (cấm NavMesh).
31. `10_player_progression_and_gear.md` — `PlayerModel` (`SaveableContract`), 8 ô trang bị + Mount slot & bảng chỉ số tổng hợp.
32. `11_mobile_hud_and_touch_controls.md` — `ActionCamera`, `CombatHud`, `TouchPad`, Auto Lock-on định hướng, `FloatingUiPool`, `EmoteWheel`.
33. `12_inventory_lore_and_settings_ui.md` — `BootView`, `ShutdownView`, `InventoryView` 3 tab, `LoreModal`, `SettingsView`, `ShaderPackModal`, `DebugProfilerHud`.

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


================================================================================
# Engine 01: Kernel Singleton (`GameEngine`), Boot Sequence & Physics Decoupling

**Document ID:** `ENG-01`  
**Module Paths:** `res://source/engine/kernel/game_engine.gd`, `res://source/main.gd`  
**Dependencies:** `STD-01`, `STD-02`, `STD-04`

---

## 1. Kiến Trúc Singleton Duy Nhất (`GameEngine`)

* Toàn dự án chỉ có **1 Autoload duy nhất** là `GameEngine` (`*res://source/engine/kernel/game_engine.gd`).
* Tệp `game_engine.gd` **CẤM khai báo `class_name GameEngine`** để tránh lỗi xung đột định danh toàn cục trên Godot 4.8-Stable.
* Mọi dịch vụ khác kế thừa `SubsystemContract` và đăng ký động vào `GameEngine` theo thứ tự kiểm soát được, đảm bảo tắt ứng dụng theo thứ tự ngược lại (`LIFO`).

```gdscript
# res://source/engine/kernel/game_engine.gd
# Autoload duy nhất trong project.godot -> CẤM khai báo class_name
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
	return _instance != null and _instance._subsystems.has(subsystem_script)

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

## 2. Tách Nhịp Mô Phỏng 60Hz & Hiển Thị 30–120Hz (`Physics Interpolation`)

| Thành Phần | Tần Số | Mục Đích |
| :--- | :--- | :--- |
| **Physics & Combat Tick** | Khóa cứng **`60Hz`** (`16.67ms`) | Hitbox `PhysicsServer3D`, cửa sổ `Perfect Parry (0.15s)`, I-frames chính xác 100% và chống quá nhiệt CPU. |
| **Display Render FPS** | **`30 / 60 / 90 / 120 FPS`** | Tự lọc theo `DisplayServer.screen_get_refresh_rate()` của phần cứng. |
| **Physics Interpolation** | Bật ở tầng C++ (`project.godot`) | Nội suy mượt chuyển động 60Hz lên màn hình 90Hz/120Hz mà không tốn thêm tính toán logic GDScript. |

---

## 3. Chuỗi Khởi Động 6 Pha (`res://source/main.gd`)

1. **Pha 1 (`0% -> 15%`) — Kernel & Security:** Khởi tạo `SignalSubsystem`, `SecuritySubsystem` (mở khóa phần cứng), `ConfigSubsystem` (giải mã `preferences.enc`), `PlatformSubsystem`, `MemorySubsystem`.
2. **Pha 2 (`15% -> 35%`) — LiveOps CDN:** Kiểm tra `live_ops.json`, tải/kiểm tra SHA-256 + chữ ký gói vá `.pck`. Offline bỏ qua trong `< 5ms`.
3. **Pha 3 (`35% -> 50%`) — Encrypted Storage:** Khởi tạo `SaveSubsystem`, mở `WalStorage` giải mã `profile.sst.enc`, `world_delta.sst.enc` và replay `.wal.enc`.
4. **Pha 4 (`50% -> 65%`) — Catalog & Locale:** Nạp JSON vào `CatalogSubsystem`, chạy `CatalogValidator` ở bản Debug, nạp `.po` vào `TranslationServer` C++.
5. **Pha 5 (`65% -> 80%`) — Shader Sandbox & GLES3 Prewarm:** Kiểm duyệt `ShaderPackSubsystem`, prewarm material trên `gl_compatibility`.
6. **Pha 6 (`80% -> 100%`) — Pools & Region 1:** Cấp phát tĩnh 5 Pools theo từng mẻ frame, gọi `finalize_subsystem_bindings()` và stream vùng đầu tiên qua `WorldState`.

```gdscript
# res://source/main.gd
class_name MainBoot
extends Node

@export var boot_view_scene: PackedScene
@export var first_region_path: String = "res://source/gameplay/world/valley_region.tscn"
@export var resident_materials: Array[Material] = []
@export var enemy_actor_scene: PackedScene
@export var loot_drop_scene: PackedScene
@export var companion_scene: PackedScene
@export var vfx_prefabs: Dictionary[StringName, PackedScene] = {}

var _boot_view: BootView = null
var _player_model: PlayerModel = PlayerModel.new()

func _ready() -> void:
	if boot_view_scene != null:
		_boot_view = boot_view_scene.instantiate() as BootView
		add_child(_boot_view)
	await _run_boot_sequence()

func _run_boot_sequence() -> void:
	_update_boot(8.0, "Đang khởi tạo bảo mật và lõi hệ thống...")
	var sig: SignalSubsystem = GameEngine.register_subsystem(SignalSubsystem) as SignalSubsystem
	GameEngine.register_subsystem(SecuritySubsystem)
	GameEngine.register_subsystem(ConfigSubsystem)
	GameEngine.register_subsystem(PlatformSubsystem)
	GameEngine.register_subsystem(MemorySubsystem)
	await get_tree().process_frame

	_update_boot(22.0, "Đang kiểm tra cập nhật dữ liệu...")
	var live_ops: LiveOpsSubsystem = GameEngine.register_subsystem(LiveOpsSubsystem) as LiveOpsSubsystem
	if live_ops != null:
		await live_ops.execute_boot_patch_check()

	_update_boot(40.0, "Đang giải mã và khôi phục tiến trình...")
	var save_sys: SaveSubsystem = GameEngine.register_subsystem(SaveSubsystem) as SaveSubsystem
	await get_tree().process_frame

	_update_boot(55.0, "Đang nạp dữ liệu và ngôn ngữ...")
	GameEngine.register_subsystem(CatalogSubsystem)
	GameEngine.register_subsystem(LocaleSubsystem)
	if OS.is_debug_build():
		CatalogValidator.validate_all()
	if save_sys != null:
		save_sys.load_contract_object(_player_model, false)
	if sig != null:
		sig.sync_state_before_save.connect(_on_sync_before_save)
	await get_tree().process_frame

	_update_boot(70.0, "Đang chuẩn bị Shader GL Compatibility...")
	GameEngine.register_subsystem(ShaderPackSubsystem)
	var prewarmer: PsoPrewarmer = GameEngine.register_subsystem(PsoPrewarmer) as PsoPrewarmer
	if prewarmer != null:
		await prewarmer.prewarm_materials(resident_materials)

	_update_boot(86.0, "Đang cấp phát tĩnh các bể đối tượng...")
	GameEngine.register_subsystem(SpatialCullingSubsystem)
	var vfx_pool: VfxPool = GameEngine.register_subsystem(VfxPool) as VfxPool
	if vfx_pool != null:
		for vfx_id: StringName in vfx_prefabs.keys():
			vfx_pool.register_vfx_prefab(vfx_id, vfx_prefabs[vfx_id], 8)
	GameEngine.register_subsystem(AudioPool)
	var actor_pool: ActorPool = GameEngine.register_subsystem(ActorPool) as ActorPool
	if actor_pool != null:
		actor_pool.initialize_pool(enemy_actor_scene, loot_drop_scene)
	var comp_pool: CompanionPool = GameEngine.register_subsystem(CompanionPool) as CompanionPool
	if comp_pool != null:
		comp_pool.initialize_pool(companion_scene)
	GameEngine.register_subsystem(CombatLoop)
	GameEngine.register_subsystem(FloatingUiPool)
	await get_tree().process_frame

	GameEngine.finalize_subsystem_bindings()

	_update_boot(95.0, "Đang nạp vùng thế giới đầu tiên...")
	var world_state: WorldState = GameEngine.register_subsystem(WorldState) as WorldState
	if world_state != null:
		await world_state.load_region_async(&"valley_region", first_region_path)

	_update_boot(100.0, "Hoàn tất!")
	await get_tree().process_frame
	if is_instance_valid(_boot_view):
		_boot_view.queue_free()
		_boot_view = null

func _on_sync_before_save() -> void:
	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.save_contract_object(_player_model, false)

func _update_boot(percent: float, msg: String) -> void:
	if is_instance_valid(_boot_view):
		_boot_view.set_progress(percent, msg)
```


================================================================================
# Engine 02: Zero-Allocation Signal Bus (`SignalSubsystem`)

**Document ID:** `ENG-02`  
**Module Path:** `res://source/engine/kernel/signal_subsystem.gd`  
**Dependencies:** `STD-04`, `ENG-01`

---

## 1. Vai Trò Kiến Trúc

`SignalSubsystem` là cầu nối sự kiện trung tâm theo mô hình Publish–Subscribe giữa các `SubsystemContract` và các thành phần Gameplay mà **không tạo tham chiếu chéo cứng** và **không cấp phát Dictionary/Object tạm thời** mỗi lần phát tín hiệu.

### Quy Tắc Bắt Buộc
1. Mọi tham số truyền qua Signal phải là kiểu nguyên thủy (`int`, `float`, `bool`, `Vector3`, `Rect2i`, `StringName`) hoặc tham chiếu trực tiếp (`Node3D`).
2. Không tạo `Dictionary` mới mỗi frame khi bắn tín hiệu combat/HUD.
3. Chỉ kết nối tín hiệu trong pha `on_subsystem_ready()` của `SubsystemContract` và ngắt kết nối tự động khi node bị giải phóng.

---

## 2. Mã Nguồn Chuẩn Production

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
@warning_ignore("unused_signal")
signal security_tamper_detected(domain: StringName, reason: String)
@warning_ignore("unused_signal")
signal graphics_quality_changed(shadow_quality: int, brightness: float)
@warning_ignore("unused_signal")
signal shader_pack_changed
```


================================================================================
# Engine 03: Hardware Preset Detection & Encrypted Config (`ConfigSubsystem`)

**Document ID:** `ENG-03`  
**Module Path:** `res://source/engine/kernel/config_subsystem.gd`  
**Dependencies:** `STD-01`, `STD-03`, `ENG-01`, `ENG-08`

---

## 1. Thiết Kế Cấu Hình Cho `gl_compatibility` & Bảo Mật

1. **Khảo Sát Phần Cứng Tự Động (First-Run Auto-Preset):**
   * Dựa vào `OS.get_processor_count()`, `DisplayServer.screen_get_refresh_rate()` và tên GPU (`RenderingServer.get_video_adapter_name()`) để chọn `quality_preset` ban đầu:
     * Máy <= 4 nhân hoặc GPU đời cũ: `Smooth (0)` — `render_scale = 0.70`, `shadow_quality = 1 (1024)`, `vfx_quality = 1`, `chunk_render_distance = 3`.
     * Máy 6–8 nhân phổ thông: `Balanced (1)` — `render_scale = 0.85`, `shadow_quality = 1 (1024)`, `vfx_quality = 2`, `chunk_render_distance = 4`.
     * Máy Flagship >= 8 nhân: `HD (2)` — `render_scale = 0.95`, `shadow_quality = 2 (2048)`, `vfx_quality = 2`, `chunk_render_distance = 5`.
2. **Bảo Mật Tệp Cấu Hình (`user://config/preferences.enc`):**
   * Thay vì lưu `preferences.cfg` dạng plain-text dễ bị chỉnh sửa thông số khóa mục tiêu/độ nhạy hoặc chèn giá trị ngoài biên, toàn bộ nội dung `ConfigFile.encode_to_text()` được chuyển thành UTF-8 bytes, nén ZSTD và mã hóa qua `SecuritySubsystem` (`AES-256 + HMAC-SHA256`).
3. **Áp Dụng C++ Servers Trực Tiếp:**
   * Điều chỉnh FPS qua `Engine.max_fps`, Scaling 3D qua `Viewport.SCALING_3D_MODE_BILINEAR`, Shadow size qua `RenderingServer.directional_shadow_atlas_set_size()`, Bus âm lượng qua `AudioServer`, Ngôn ngữ qua `TranslationServer`.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/engine/kernel/config_subsystem.gd
class_name ConfigSubsystem
extends SubsystemContract

const CONFIG_DIR: String = "user://config/"
const CONFIG_PATH: String = "user://config/preferences.enc"
const ENC_DOMAIN: StringName = &"user_config"

var _cfg: ConfigFile = ConfigFile.new()

# Graphics Settings (GL_Compatibility Safe)
var quality_preset: int = 1          # 0: Smooth, 1: Balanced, 2: HD, 3: Ultra, 4: Custom
var target_fps: int = 60             # 30, 60, 90, 120
var render_scale: float = 0.85       # 0.60 -> 1.00
var anti_aliasing: int = 0           # 0: Off, 1: MSAA 2x (only when depth foam disabled)
var shadow_quality: int = 1          # 0: Off, 1: Low (1024), 2: Med (2048), 3: High (4096)
var chunk_render_distance: int = 4   # 1 -> 16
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
	if not FileAccess.file_exists(CONFIG_PATH):
		_auto_detect_initial_preset()
		save_preferences()
		return

	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	var raw_blob: PackedByteArray = FileAccess.get_file_as_bytes(CONFIG_PATH)
	if sec == null or raw_blob.is_empty():
		_auto_detect_initial_preset()
		save_preferences()
		return

	var plain_bytes: PackedByteArray = sec.verify_and_decrypt(raw_blob, ENC_DOMAIN)
	if plain_bytes.is_empty():
		_auto_detect_initial_preset()
		save_preferences()
		return

	if _cfg.parse(plain_bytes.get_string_from_utf8()) != OK:
		_auto_detect_initial_preset()
		save_preferences()
		return

	quality_preset = clampi(int(_cfg.get_value("graphics", "quality_preset", 1)), 0, 4)
	target_fps = clampi(int(_cfg.get_value("graphics", "target_fps", 60)), 30, 120)
	render_scale = clampf(float(_cfg.get_value("graphics", "render_scale", 0.85)), 0.60, 1.0)
	anti_aliasing = clampi(int(_cfg.get_value("graphics", "anti_aliasing", 0)), 0, 1)
	shadow_quality = clampi(int(_cfg.get_value("graphics", "shadow_quality", 1)), 0, 3)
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

	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var sealed: PackedByteArray = sec.encrypt_and_sign(_cfg.encode_to_text().to_utf8_buffer(), ENC_DOMAIN)
	if not sealed.is_empty():
		SecuritySubsystem.write_atomic_bytes(CONFIG_PATH, sealed)

func apply_all_settings() -> void:
	var max_hw_hz: int = int(DisplayServer.screen_get_refresh_rate())
	if max_hw_hz <= 0:
		max_hw_hz = 60
	Engine.max_fps = mini(target_fps, max_hw_hz)

	var vp: Viewport = get_viewport()
	if vp != null:
		vp.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		vp.scaling_3d_scale = render_scale
		# GLES3 (gl_compatibility): MSAA 2x chỉ an toàn khi render_scale == 1.0
		if anti_aliasing == 1 and render_scale >= 0.99:
			vp.msaa_3d = Viewport.MSAA_2X
		else:
			vp.msaa_3d = Viewport.MSAA_DISABLED

	var shadow_sizes: Array[int] = [0, 1024, 2048, 4096]
	var sz: int = shadow_sizes[clampi(shadow_quality, 0, 3)]
	RenderingServer.directional_shadow_atlas_set_size(maxi(512, sz), false)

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
		sig.graphics_quality_changed.emit(shadow_quality, brightness)

func _auto_detect_initial_preset() -> void:
	var cpu_cores: int = OS.get_processor_count()
	if cpu_cores <= 4:
		quality_preset = 0
		render_scale = 0.70
		shadow_quality = 0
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


================================================================================
# Engine 04: Mobile Lifecycle (`PlatformSubsystem`) & Safe Shutdown

**Document ID:** `ENG-04`  
**Module Path:** `res://source/engine/kernel/platform_subsystem.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-02`, `ENG-07`

---

## 1. Quản Lý Vòng Đời Android & iOS (Zero-Drop Resume)

1. **Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):**
   * Dừng `get_tree().paused = true` và mute Audio Bus `Master` (`AudioServer.set_bus_mute(0, true)`).
   * Phát `sync_state_before_save` và gọi `SaveSubsystem.checkpoint_flush_async()` qua `WorkerThreadPool`.
   * **Không giải phóng RAM/Pools**, giữ nguyên trạng thái trong bộ nhớ để khi quay lại (`RESUMED`) tiếp tục ở `0ms` độ trễ.
2. **Nút Back Hệ Thống Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):**
   * Chặn thoát đột ngột, phát tín hiệu `exit_confirmation_requested` mở hộp thoại xác nhận.
3. **Thoát Trò Chơi An Toàn (`request_graceful_shutdown`):**
   * Vô hiệu hóa tự đóng (`set_auto_accept_quit(false)`), hiển thị `ShutdownView` và thực thi 4 bước tuần tự: Tạm dừng (25%) -> Đồng bộ state (50%) -> Nén ZSTD + Mã hóa AES-256 + Đóng File Handle (85%) -> Tắt toàn bộ Subsystems theo thứ tự ngược (`LIFO`) (100%) -> `get_tree().quit()`.

---

## 2. Mã Nguồn Chuẩn Production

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

	shutdown_progress.emit(85.0, "Đang mã hóa và ghi an toàn xuống bộ nhớ...")
	var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem) as SaveSubsystem
	if save_sys != null:
		save_sys.finalize_and_close()
	await get_tree().process_frame

	shutdown_progress.emit(100.0, "Hoàn tất! Đang thoát ứng dụng...")
	GameEngine.shutdown_all_subsystems()
	await get_tree().create_timer(0.15, true, false, true).timeout
	get_tree().quit()
```


================================================================================
# Engine 05: Two-Tier Memory Budget & Dynamic Resolution Scaling (`MemorySubsystem`)

**Document ID:** `ENG-05`  
**Module Path:** `res://source/engine/memory/memory_subsystem.gd`  
**Dependencies:** `STD-01`, `STD-03`, `ENG-01`, `ENG-02`

---

## 1. Chiến Lược Tối Giản Bộ Nhớ Cho Thiết Bị 3GB–4GB RAM

Với `gl_compatibility` trên Godot v4.8-Stable, mục tiêu tổng RAM sử dụng khi đang chiến đấu phải giữ ổn định dưới **`260MB–320MB`** (giảm ~35% so với `mobile`/Vulkan):

1. **Tầng 1 — Persistent Resident Memory (~140MB–180MB):**
   * Lõi `GameEngine` + `SubsystemContract`, JSON `CatalogSubsystem`, duy nhất 1 ngôn ngữ `.po` trong `TranslationServer`, Player Rig, 5 Pools cấp phát tĩnh, Shaders GLES3 đã prewarm.
2. **Tầng 2 — Region Streaming Memory (~90MB–130MB):**
   * Tải bất đồng bộ qua `ResourceLoader.load_threaded_request()`.
   * Toàn bộ Texture vùng dùng nén phần cứng **ETC2 / ASTC** (`textures/vram_compression/import_etc2_astc=true`) và gộp kênh `ORM` (`Occlusion-Roughness-Metallic`) để giảm 66% dung lượng VRAM.
   * Khi đổi vùng: thu hồi 100% Pool -> xóa bucket `SpatialCullingSubsystem` -> `queue_free()` Scene vùng cũ -> chờ 2 khung hình cho OS/GLES3 thu hồi texture trước khi nạp vùng mới.

---

## 2. Dynamic Resolution Scaling (DRS) & Thermal Guard

`MemorySubsystem` theo dõi FPS trung bình mỗi `5.0s` (không cấp phát bất kỳ mảng log nào) và điều chỉnh `Viewport.scaling_3d_scale` (`SCALING_3D_MODE_BILINEAR`) từng bước `0.05` trong biên `[0.60, base_scale]`, đồng thời giám sát `OS.get_static_memory_peak_usage()` ở chế độ Debug để cảnh báo sớm nếu vượt ngưỡng ngân sách.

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

func get_static_memory_mb() -> float:
	return float(OS.get_static_memory_usage()) / 1048576.0
```


================================================================================
# Engine 06: Zero-Runtime-Allocation & 5 Segregated Pools Architecture

**Document ID:** `ENG-06`  
**Module Paths:** `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`  
**Dependencies:** `STD-01`, `STD-04`, `ENG-05`

---

## 1. Luật Không Cấp Phát Rác Trong Vòng Lặp Gameplay

Mỗi lần gọi `.instantiate()` hay `.queue_free()` trên SceneTree trong lúc chiến đấu đều tạo ra đột biến CPU (stutter) và phân mảnh bộ nhớ heap. Toàn bộ đối tượng xuất hiện/biến mất trong gameplay phải tuân thủ kiến trúc **5 Bể Cấp Phát Tĩnh Chuyên Biệt** gắn thành phần `PoolableContract` (`STD-04`):

| Tên Pool | Tầng | Giới Hạn Tĩnh | Chính Sách Khi Đầy | Trách Nhiệm Giải Phóng |
| :--- | :--- | :--- | :--- | :--- |
| **`ActorPool`** | Gameplay | `25` CombatActor + `35` LootDrop | Từ chối spawn hoặc thu hồi quái xa ngoài tầm | Gọi `SpatialCullingSubsystem.unregister_visual()` trước khi ẩn |
| **`CompanionPool`** | Gameplay | `6` Companion/Mount | Tái sử dụng slot cũ theo ID | Dừng AI & `FlightAbility`, ẩn khỏi lưới culling |
| **`VfxPool`** | Engine | `0 / 15 / 30 / 45` (theo `vfx_quality`) | **Ring-Buffer**: ghi đè VFX cũ nhất (trừ cảnh báo đỏ Boss) | Reset `GPUParticles3D.emitting = false` |
| **`AudioPool`** | Engine | `20` kênh 3D + `AudioStreamPolyphonic` | **Priority Stealing**: giữ âm Player, đè kênh xa Camera nhất | Dừng player, trả về bus tương ứng |
| **`FloatingUiPool`** | Gameplay | `35` Damage + `20` HP Bar + `8` SpeechBubble | Ring-Buffer xoay vòng nhãn cũ nhất | `visible = false`, dừng Tween |

---

## 2. Quy Trình Vòng Đời Một Đối Tượng Trong Pool

1. **Boot Pre-Allocation (Pha 6):** Cấp phát theo từng mẻ nhỏ (`4–6` instances/frame) để thanh tiến trình `BootView` mượt mà, đặt toàn bộ vào trạng thái `on_pool_release()` (`visible = false`, `process_mode = PROCESS_MODE_DISABLED`).
2. **Acquire (`O(1)`):** Lấy con trỏ kế tiếp (từ Free-Stack hoặc Ring-Buffer cursor), cập nhật transform, gọi `on_pool_acquire(context)` và đăng ký vào `SpatialCullingSubsystem` nếu là thực thể 3D.
3. **Release (`O(1)`):** Thực thể gọi `request_return_to_pool()`, bể thu hồi sẽ chạy `on_pool_release()`, gỡ khỏi lưới Culling để không bao giờ xảy ra lỗi hiển thị lại xác cũ khi Camera quay lại vùng cũ.


================================================================================
# Engine 07: LSM-Tree Storage (`WalStorage` & `SaveSubsystem`) with Async ZSTD Compaction

**Document ID:** `ENG-07`  
**Module Paths:** `res://source/engine/storage/wal_storage.gd`, `res://source/engine/storage/save_subsystem.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-01`, `ENG-08`

---

## 1. Kiến Trúc Lưu Trữ 3 Lớp Chống Hỏng Dữ Liệu

1. **Lớp 1 — Write-Ahead Log (`active.wal.enc` / `world_active.wal.enc`):**
   * Mọi sự kiện quan trọng (nhặt đồ hiếm, mở rương, lên cấp, hạ Boss) được ghi nối tiếp (`append-only`) chỉ tốn `< 0.2ms`, không bao giờ viết lại toàn bộ file save trong lúc đang chơi.
   * Mỗi bản ghi WAL đều chứa: `Magic Header`, `IV 16-byte`, `Ciphertext`, `HMAC-SHA256 32-byte`.
2. **Lớp 2 — SSTable Nén ZSTD & Mã Hóa (`profile.sst.enc`, `world_delta.sst.enc`):**
   * Khi ẩn ứng dụng (`PlatformSubsystem`) hoặc đạt checkpoint, `WorkerThreadPool.add_task()` nén toàn bộ MemTable bằng `FileAccess.COMPRESSION_ZSTD`, bọc `SecureEnvelope` (`AES-256 + HMAC-SHA256`) và ghi ra `.tmp`.
3. **Lớp 3 — Atomic Rename & Backup Rotation (`*_backup.sst.enc`):**
   * Khi ghi `.tmp` thành công và `flush()`, hoán đổi tên nguyên tử: `profile.sst.enc -> profile_backup.sst.enc`, `.tmp -> profile.sst.enc`. Dù mất pin đột ngột giữa lúc ghi, bản chính hoặc bản backup vẫn toàn vẹn 100%.

---

## 2. Mã Nguồn Chuẩn Production

### 2.1. `res://source/engine/storage/wal_storage.gd`
```gdscript
# res://source/engine/storage/wal_storage.gd
class_name WalStorage
extends EncryptableContract

const MAGIC_HEADER: int = 0x47444C44 # "GDLD"
const STORAGE_FORMAT_VERSION: int = 2

var _sst_path: String = ""
var _backup_path: String = ""
var _wal_path: String = ""
var _domain: StringName = &"save_data"
var _memtable: Dictionary[String, Variant] = {}
var _wal_file: FileAccess = null
var _is_dirty: bool = false
var _io_mutex: Mutex = Mutex.new()
var _compaction_in_flight: bool = false
var _compaction_task_id: int = -1

func get_encryption_domain() -> StringName:
	return _domain

func configure_paths(sst_file: String, backup_file: String, wal_file: String, enc_domain: StringName = &"save_data") -> void:
	_sst_path = sst_file
	_backup_path = backup_file
	_wal_path = wal_file
	_domain = enc_domain

func open() -> void:
	var base_dir: String = _sst_path.get_base_dir()
	if not DirAccess.dir_exists_absolute(base_dir):
		DirAccess.make_dir_recursive_absolute(base_dir)
	if not _load_sstable(_sst_path):
		_load_sstable(_backup_path)
	_replay_wal()
	_open_wal_append()

func put(key: String, value: Variant, immediate_flush: bool = false) -> void:
	var record: Dictionary = {"k": key, "v": value}
	var sealed: PackedByteArray = seal_payload(var_to_bytes(record))
	if sealed.is_empty():
		return

	_io_mutex.lock()
	_memtable[key] = value
	_is_dirty = true
	if _wal_file != null:
		_wal_file.store_32(MAGIC_HEADER)
		_wal_file.store_32(sealed.size())
		_wal_file.store_buffer(sealed)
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
	_compaction_task_id = WorkerThreadPool.add_task(func() -> void:
		_write_snapshot_to_disk(snapshot)
	)
	_io_mutex.unlock()

func compact_to_sstable_sync() -> bool:
	_wait_pending_async_compaction()
	_io_mutex.lock()
	if not _is_dirty and FileAccess.file_exists(_sst_path):
		_io_mutex.unlock()
		return true
	var snapshot: Dictionary = _memtable.duplicate(true)
	_io_mutex.unlock()
	return _write_snapshot_to_disk(snapshot)

func _wait_pending_async_compaction() -> void:
	_io_mutex.lock()
	var pending_id: int = _compaction_task_id
	_compaction_task_id = -1
	_io_mutex.unlock()
	if pending_id != -1:
		WorkerThreadPool.wait_for_task_completion(pending_id)

func _write_snapshot_to_disk(snapshot: Dictionary) -> bool:
	var envelope: Dictionary = {
		"format_ver": STORAGE_FORMAT_VERSION,
		"data": snapshot
	}
	var raw_bytes: PackedByteArray = var_to_bytes(envelope)
	var compressed: PackedByteArray = raw_bytes.compress(FileAccess.COMPRESSION_ZSTD)

	var frame_buf: PackedByteArray = PackedByteArray()
	frame_buf.resize(8)
	frame_buf.encode_u32(0, MAGIC_HEADER)
	frame_buf.encode_u32(4, raw_bytes.size())
	frame_buf.append_array(compressed)

	var sealed_blob: PackedByteArray = seal_payload(frame_buf)
	if sealed_blob.is_empty():
		_io_mutex.lock()
		_compaction_in_flight = false
		_io_mutex.unlock()
		return false

	var temp_path: String = _sst_path + ".tmp"
	var out_file: FileAccess = FileAccess.open(temp_path, FileAccess.WRITE)
	if out_file == null:
		_io_mutex.lock()
		_compaction_in_flight = false
		_io_mutex.unlock()
		return false

	out_file.store_buffer(sealed_blob)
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
	var sealed_blob: PackedByteArray = FileAccess.get_file_as_bytes(path)
	if sealed_blob.is_empty():
		return false
	var frame_buf: PackedByteArray = unseal_payload(sealed_blob)
	if frame_buf.size() < 9:
		return false

	var magic: int = frame_buf.decode_u32(0)
	var original_size: int = frame_buf.decode_u32(4)
	if magic != MAGIC_HEADER or original_size <= 0:
		return false

	var compressed: PackedByteArray = frame_buf.slice(8)
	var decompressed: PackedByteArray = compressed.decompress(original_size, FileAccess.COMPRESSION_ZSTD)
	var parsed: Variant = bytes_to_var(decompressed)
	if parsed is Dictionary and parsed.has("data") and parsed["data"] is Dictionary:
		var raw_data: Dictionary = parsed["data"] as Dictionary
		_memtable.clear()
		_memtable.assign(raw_data)
		return true
	return false

func _replay_wal() -> void:
	if not FileAccess.file_exists(_wal_path):
		return
	var file: FileAccess = FileAccess.open(_wal_path, FileAccess.READ)
	if file == null:
		return
	while file.get_position() + 8 <= file.get_length():
		var magic: int = file.get_32()
		var blob_size: int = file.get_32()
		if magic != MAGIC_HEADER or blob_size <= 0 or file.get_position() + blob_size > file.get_length():
			break
		var sealed_record: PackedByteArray = file.get_buffer(blob_size)
		var plain_record: PackedByteArray = unseal_payload(sealed_record)
		if plain_record.is_empty():
			break
		var entry: Variant = bytes_to_var(plain_record)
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
```

### 2.2. `res://source/engine/storage/save_subsystem.gd`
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
		slot_dir + "profile.sst.enc",
		slot_dir + "profile_backup.sst.enc",
		slot_dir + "active.wal.enc",
		&"save_profile"
	)
	_world_delta_store.configure_paths(
		slot_dir + "world_delta.sst.enc",
		slot_dir + "world_delta_backup.sst.enc",
		slot_dir + "world_active.wal.enc",
		&"save_world"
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


================================================================================
# Engine 08: Security Architecture & Full User Data Encryption (`SecuritySubsystem`)

**Document ID:** `ENG-08`  
**Module Paths:** `res://source/engine/security/crypto_keystore.gd`, `secure_envelope.gd`, `security_subsystem.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-01`, `ENG-02`

---

## 1. Kiến Trúc Bảo Mật Toàn Diện Dữ Liệu Người Dùng

Tài liệu cũ chỉ kiểm tra lỗi file bằng SHA-256 khiến dữ liệu save (`profile.sst`, `active.wal`) và cấu hình (`preferences.cfg`) lưu dưới dạng nhị phân/văn bản có thể giải mã ngược dễ dàng. Hệ thống mới mã hóa **100% dữ liệu người dùng** bằng **C++ mbedTLS (`AESContext`, `HMACContext`, `Crypto`, `HashingContext`)** theo mô hình **Encrypt-then-MAC (`AES-256-CBC` + `PKCS#7` + `HMAC-SHA256`)**:

1. **Dẫn Xuất Khóa Riêng Theo Thiết Bị & Miền Dữ Liệu (`CryptoKeystore`):**
   * Tạo **Master Device Salt (256-bit)** bằng `Crypto.generate_random_bytes(32)` tại lần chạy đầu tiên và lưu tại `user://keystore/device_seal.bin`.
   * Kết hợp `OS.get_unique_id()` (Android ID / iOS IdentifierForVendor) + `Device Salt` + `App Pepper` (tách mảnh bitwise, không lưu string plain-text) thông qua nhiều vòng `HMAC-SHA256` (HKDF-Expand) để sinh ra cặp khóa riêng biệt cho từng miền (`save_profile`, `save_world`, `user_config`, `user_cache`, `shader_packs`):
     * `enc_key` (32 bytes = 256-bit cho AES-256).
     * `mac_key` (32 bytes = 256-bit độc lập cho HMAC-SHA256).
2. **Đóng Gói `SecureEnvelope` (Chống Sửa File, Chống Replay, Chống Đọc Trộm):**
   * Cấu trúc nhị phân của mỗi khối dữ liệu được niêm phong:
     `[Magic: 4B "GSEC"] [Version: 1B] [DomainHash: 4B] [IV: 16B CSPRNG] [Ciphertext: N*16B] [HMAC-SHA256: 32B]`
   * **Thứ tự xác thực khi đọc (`Verify-then-Decrypt`):**
     1. Kiểm tra kích thước tối thiểu (`>= 57 bytes`) và Magic Header.
     2. Tính `HMAC-SHA256(mac_key, Header + DomainHash + IV + Ciphertext)` và so sánh **Constant-Time** (chống Timing Attack) với 32 byte cuối.
     3. Nếu sai HMAC hoặc sai Domain -> từ chối giải mã ngay, phát tín hiệu `security_tamper_detected`, khôi phục từ bản `*_backup.sst.enc`.
     4. Giải mã `AES-256-CBC` và gỡ `PKCS#7 Padding` an toàn.
3. **Xóa Sạch Khóa Trên RAM Khi Tắt App (`Zeroization`):**
   * Khi `on_subsystem_shutdown()` chạy, ghi đè `0x00` vào toàn bộ `PackedByteArray` chứa khóa trong RAM trước khi giải phóng.

---

## 2. Mã Nguồn Chuẩn Production

### 2.1. `res://source/engine/security/crypto_keystore.gd`
```gdscript
# res://source/engine/security/crypto_keystore.gd
class_name CryptoKeystore
extends RefCounted

const SEAL_DIR: String = "user://keystore/"
const SEAL_FILE: String = "user://keystore/device_seal.bin"
const FALLBACK_ID_FILE: String = "user://keystore/install_token.bin"

var _crypto: Crypto = Crypto.new()
var _master_ikm: PackedByteArray = PackedByteArray()

func initialize() -> void:
	if not DirAccess.dir_exists_absolute(SEAL_DIR):
		DirAccess.make_dir_recursive_absolute(SEAL_DIR)

	var device_salt: PackedByteArray = _load_or_create_csprng_file(SEAL_FILE, 32)

	# Một số thiết bị Android/emulator trả về rỗng cho OS.get_unique_id()
	# -> Fallback sang install_token.bin (CSPRNG 32B) kết hợp Native Keystore/Keychain khi đóng gói Store.
	var raw_hw_id: String = OS.get_unique_id().strip_edges()
	var hw_id: PackedByteArray
	if raw_hw_id.is_empty():
		hw_id = _load_or_create_csprng_file(FALLBACK_ID_FILE, 32)
	else:
		hw_id = raw_hw_id.to_utf8_buffer()

	var pepper: PackedByteArray = _assemble_pepper()
	var seed_buf: PackedByteArray = PackedByteArray()
	seed_buf.append_array(device_salt)
	seed_buf.append_array(hw_id)
	seed_buf.append_array(pepper)

	var hctx: HashingContext = HashingContext.new()
	hctx.start(HashingContext.HASH_SHA256)
	hctx.update(seed_buf)
	_master_ikm = hctx.finish()

	for _i: int in range(64):
		_master_ikm = _hmac_sha256(_master_ikm, pepper)

	seed_buf.fill(0)
	pepper.fill(0)
	device_salt.fill(0)
	hw_id.fill(0)

func _load_or_create_csprng_file(path: String, size_bytes: int) -> PackedByteArray:
	var buf: PackedByteArray = PackedByteArray()
	if FileAccess.file_exists(path):
		buf = FileAccess.get_file_as_bytes(path)
	if buf.size() != size_bytes:
		buf = _crypto.generate_random_bytes(size_bytes)
		var f: FileAccess = FileAccess.open(path, FileAccess.WRITE)
		if f != null:
			f.store_buffer(buf)
			f.flush()
			f.close()
	return buf

func derive_domain_keys(domain: StringName) -> Dictionary[String, PackedByteArray]:
	var info_enc: PackedByteArray = ("enc:" + String(domain)).to_utf8_buffer()
	var info_mac: PackedByteArray = ("mac:" + String(domain)).to_utf8_buffer()
	var out: Dictionary[String, PackedByteArray] = {}
	out["enc_key"] = _hmac_sha256(_master_ikm, info_enc)
	out["mac_key"] = _hmac_sha256(_master_ikm, info_mac)
	return out

func generate_iv() -> PackedByteArray:
	return _crypto.generate_random_bytes(16)

func compute_hmac(mac_key: PackedByteArray, data: PackedByteArray) -> PackedByteArray:
	return _hmac_sha256(mac_key, data)

func destroy() -> void:
	_master_ikm.fill(0)
	_master_ikm.clear()

func _hmac_sha256(key: PackedByteArray, msg: PackedByteArray) -> PackedByteArray:
	var hmac: HMACContext = HMACContext.new()
	hmac.start(HashingContext.HASH_SHA256, key)
	hmac.update(msg)
	return hmac.finish()

func _assemble_pepper() -> PackedByteArray:
	var p: PackedByteArray = PackedByteArray([0x5A, 0x91, 0x3C, 0xE7, 0x18, 0x44, 0xB9, 0x62, 0xD0, 0x7E, 0x25, 0xAF, 0x83, 0x19, 0x4C, 0x99])
	for i: int in range(p.size()):
		p[i] = p[i] ^ 0x37
	return p
```

### 2.2. `res://source/engine/security/secure_envelope.gd`
```gdscript
# res://source/engine/security/secure_envelope.gd
class_name SecureEnvelope
extends RefCounted

const ENVELOPE_MAGIC: int = 0x47534543 # "GSEC"
const ENVELOPE_VERSION: int = 1
const HEADER_SIZE: int = 9 # 4B magic + 1B version + 4B domain_hash
const IV_SIZE: int = 16
const HMAC_SIZE: int = 32

static func seal(plaintext: PackedByteArray, enc_key: PackedByteArray, mac_key: PackedByteArray, iv: PackedByteArray, domain: StringName, keystore: CryptoKeystore) -> PackedByteArray:
	if plaintext.is_empty() or enc_key.size() != 32 or mac_key.size() != 32 or iv.size() != IV_SIZE:
		return PackedByteArray()

	var padded: PackedByteArray = _pkcs7_pad(plaintext)
	var aes: AESContext = AESContext.new()
	if aes.start(AESContext.MODE_CBC_ENCRYPT, enc_key, iv) != OK:
		return PackedByteArray()
	var ciphertext: PackedByteArray = aes.update(padded)
	aes.finish()
	padded.fill(0)

	var body: PackedByteArray = PackedByteArray()
	body.resize(HEADER_SIZE)
	body.encode_u32(0, ENVELOPE_MAGIC)
	body[4] = ENVELOPE_VERSION
	body.encode_u32(5, int(hash(domain)) & 0xFFFFFFFF)
	body.append_array(iv)
	body.append_array(ciphertext)

	var tag: PackedByteArray = keystore.compute_hmac(mac_key, body)
	body.append_array(tag)
	return body

static func unseal(blob: PackedByteArray, enc_key: PackedByteArray, mac_key: PackedByteArray, domain: StringName, keystore: CryptoKeystore) -> PackedByteArray:
	var min_size: int = HEADER_SIZE + IV_SIZE + 16 + HMAC_SIZE
	if blob.size() < min_size or enc_key.size() != 32 or mac_key.size() != 32:
		return PackedByteArray()

	var magic: int = blob.decode_u32(0)
	var ver: int = blob[4]
	var dom_hash: int = blob.decode_u32(5)
	var expected_hash: int = int(hash(domain)) & 0xFFFFFFFF
	if magic != ENVELOPE_MAGIC or ver != ENVELOPE_VERSION or dom_hash != expected_hash:
		return PackedByteArray()

	var payload_end: int = blob.size() - HMAC_SIZE
	var authenticated_part: PackedByteArray = blob.slice(0, payload_end)
	var stored_tag: PackedByteArray = blob.slice(payload_end, blob.size())
	var computed_tag: PackedByteArray = keystore.compute_hmac(mac_key, authenticated_part)
	if not _constant_time_equals(stored_tag, computed_tag):
		return PackedByteArray()

	var iv: PackedByteArray = blob.slice(HEADER_SIZE, HEADER_SIZE + IV_SIZE)
	var ciphertext: PackedByteArray = blob.slice(HEADER_SIZE + IV_SIZE, payload_end)
	if ciphertext.is_empty() or (ciphertext.size() % 16) != 0:
		return PackedByteArray()

	var aes: AESContext = AESContext.new()
	if aes.start(AESContext.MODE_CBC_DECRYPT, enc_key, iv) != OK:
		return PackedByteArray()
	var padded: PackedByteArray = aes.update(ciphertext)
	aes.finish()
	return _pkcs7_unpad(padded)

static func _pkcs7_pad(data: PackedByteArray) -> PackedByteArray:
	var pad_len: int = 16 - (data.size() % 16)
	var out: PackedByteArray = data.duplicate()
	var start: int = out.size()
	out.resize(start + pad_len)
	for i: int in range(start, out.size()):
		out[i] = pad_len
	return out

static func _pkcs7_unpad(data: PackedByteArray) -> PackedByteArray:
	if data.is_empty() or (data.size() % 16) != 0:
		return PackedByteArray()
	var pad_len: int = data[data.size() - 1]
	if pad_len < 1 or pad_len > 16 or pad_len > data.size():
		return PackedByteArray()
	for i: int in range(data.size() - pad_len, data.size()):
		if data[i] != pad_len:
			return PackedByteArray()
	return data.slice(0, data.size() - pad_len)

static func _constant_time_equals(a: PackedByteArray, b: PackedByteArray) -> bool:
	if a.size() != b.size():
		return false
	var diff: int = 0
	for i: int in range(a.size()):
		diff |= (a[i] ^ b[i])
	return diff == 0
```

### 2.3. `res://source/engine/security/security_subsystem.gd`
```gdscript
# res://source/engine/security/security_subsystem.gd
class_name SecuritySubsystem
extends SubsystemContract

var _keystore: CryptoKeystore = CryptoKeystore.new()
var _domain_cache: Dictionary[StringName, Dictionary] = {}
var _key_mutex: Mutex = Mutex.new()

func on_subsystem_init() -> void:
	_keystore.initialize()

func encrypt_and_sign(plaintext: PackedByteArray, domain: StringName) -> PackedByteArray:
	var keys: Dictionary = _get_or_derive_keys(domain)
	var iv: PackedByteArray = _keystore.generate_iv()
	return SecureEnvelope.seal(plaintext, keys["enc_key"] as PackedByteArray, keys["mac_key"] as PackedByteArray, iv, domain, _keystore)

func verify_and_decrypt(blob: PackedByteArray, domain: StringName) -> PackedByteArray:
	var keys: Dictionary = _get_or_derive_keys(domain)
	var plain: PackedByteArray = SecureEnvelope.unseal(blob, keys["enc_key"] as PackedByteArray, keys["mac_key"] as PackedByteArray, domain, _keystore)
	if plain.is_empty() and not blob.is_empty():
		var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
		if sig != null:
			sig.security_tamper_detected.emit(domain, "HMAC verification or decryption failed")
	return plain

static func write_atomic_bytes(target_path: String, data: PackedByteArray) -> bool:
	var tmp_path: String = target_path + ".tmp"
	var f: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
	if f == null:
		return false
	f.store_buffer(data)
	f.flush()
	f.close()
	if FileAccess.file_exists(target_path):
		DirAccess.remove_absolute(target_path)
	return DirAccess.rename_absolute(tmp_path, target_path) == OK

func on_subsystem_shutdown() -> void:
	_key_mutex.lock()
	for dom: StringName in _domain_cache.keys():
		var keys: Dictionary = _domain_cache[dom]
		_domain_cache.erase(dom)
		for key_slot: String in ["enc_key", "mac_key"]:
			if keys.has(key_slot):
				var buf: PackedByteArray = keys[key_slot] as PackedByteArray
				keys.erase(key_slot)
				buf.fill(0)
				buf.clear()
	_keystore.destroy()
	_key_mutex.unlock()

func _get_or_derive_keys(domain: StringName) -> Dictionary:
	_key_mutex.lock()
	if not _domain_cache.has(domain):
		_domain_cache[domain] = _keystore.derive_domain_keys(domain)
	var keys: Dictionary = _domain_cache[domain]
	_key_mutex.unlock()
	return keys
```


================================================================================
# Engine 09: 3-Tier Spatial Culling, Visibility Range & Altitude Culling

**Document ID:** `ENG-09`  
**Module Path:** `res://source/engine/spatial/spatial_culling_subsystem.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-01`

---

## 1. Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng + Altitude Culling

1. **Tầng 1 — Lưới Không Gian `32.0m x 32.0m` (`SpatialCullingSubsystem`) & C++ `visibility_range`:**
   * Cảnh tĩnh: gắn `GeometryInstance3D.visibility_range_begin / end` để `RenderingServer` C++ tự loại bỏ theo khoảng cách mà không tốn chu kỳ GDScript.
   * Cảnh động & chi tiết nhỏ (`micro_detail`): chia vào ô lưới ảo `32m x 32m`, bán kính hiển thị `1 -> 16` Chunks (`512m` tối đa).
   * **Altitude Culling (`altitude > 25.0m`):** Khi nhân vật bay cao trên 25m, tắt ngay toàn bộ cụm cỏ/đá nhỏ dưới mặt đất để giữ ổn định 60–120 FPS trên `gl_compatibility`.
2. **Tầng 2 — Frustum & Back-Camera Culling (`VisibleOnScreenNotifier3D`):**
   * Quái vật/cụm cảnh ra ngoài góc nhìn Camera -> tắt `AnimationTree.active = false`, hạ AI tick từ `60Hz` xuống `5Hz`.
3. **Tầng 3 — Occlusion Culling (`OccluderInstance3D`):**
   * Đặt `BoxOccluder3D` / `PolygonOccluder3D` trong vách núi và tường thành lớn, bật `use_occlusion_culling = true` trong `project.godot`.

---

## 2. Mã Nguồn Chuẩn Production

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
		if _buckets[old_cell].is_empty():
			_buckets.erase(old_cell)
	if not _buckets.has(new_cell):
		var list: Array = []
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
	elif node.has_method(&"on_culling_visibility_changed"):
		node.call(&"on_culling_visibility_changed", final_visible)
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


================================================================================
# Engine 10: `gl_compatibility` Rendering, MultiMesh & GLES3 Mobile Shaders

**Document ID:** `ENG-10`  
**Module Paths:** `res://source/engine/rendering/pso_prewarmer.gd`, `multimesh_scatter.gd`, `environment_fx.gd`, `res://assets/shaders/`  
**Dependencies:** `STD-01`, `STD-03`, `ENG-09`

---

## 1. Tối Ưu Đường Ống Kết Xuất `gl_compatibility`

1. **`PsoPrewarmer`:** Gắn các `Material` thường trú lên `QuadMesh` ẩn và render qua 2 khung hình lúc Boot để OpenGL ES 3.0 biên dịch và cache sẵn chương trình GLSL trước khi vào game.
2. **`MultiMeshScatter`:** Gộp toàn bộ cỏ, hoa, đá vụn theo từng ô `32m x 32m` vào `MultiMeshInstance3D` thông qua `RenderingServer.multimesh_allocate_data()` & `multimesh_instance_set_transform()`, giảm hàng nghìn node về 1 Draw Call mỗi cụm và tự động tắt khi bay cao `> 25m`.
3. **Quy Tắc GLSL Trên `gl_compatibility`:**
   * Giới hạn tối đa **16 `instance uniform`** mỗi shader để không vượt ngưỡng Uniform Buffer Object trên GLES3.
   * Dùng biến toàn cục `global uniform float wind_strength` và `global uniform vec2 wind_direction` (đồng bộ từ `project.godot`).
   * Nước (`stylized_water.gdshader`) mặc định dùng **Vertex Color `COLOR.r` làm độ sâu bờ** (`use_depth_foam = false`) để tránh sao chép `DEPTH_TEXTURE` gây nghẽn Tile-Based GPU.
   * Với các GPU OpenGL ES 3.0 đời cũ lỗi Transform Feedback ở `GPUParticles3D`, `VfxPool` hỗ trợ tự chuyển sang prefab `CPUParticles3D` qua cờ `use_cpu_particles_fallback`.

---

## 2. Mã Nguồn Engine Rendering (`res://source/engine/rendering/`)

### 2.1. `res://source/engine/rendering/pso_prewarmer.gd`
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

### 2.2. `res://source/engine/rendering/multimesh_scatter.gd`
```gdscript
# res://source/engine/rendering/multimesh_scatter.gd
class_name MultiMeshScatter
extends Node3D

@export var scatter_mesh: Mesh
@export var scatter_material: Material
@export var is_micro_ground_detail: bool = true
@export var visibility_end_meters: float = 96.0

var _cell_meshes: Dictionary[Vector2i, MultiMeshInstance3D] = {}

func build_from_transforms(transforms: Array[Transform3D], custom_colors: Array[Color] = []) -> void:
	clear_scatter()
	if scatter_mesh == null or transforms.is_empty():
		return

	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	var grouped: Dictionary[Vector2i, Array] = {}
	var color_grouped: Dictionary[Vector2i, Array] = {}

	for i: int in range(transforms.size()):
		var xf: Transform3D = transforms[i]
		var cell: Vector2i = culling.world_to_cell(xf.origin) if culling != null else Vector2i.ZERO
		if not grouped.has(cell):
			grouped[cell] = []
			color_grouped[cell] = []
		grouped[cell].append(xf)
		color_grouped[cell].append(custom_colors[i] if i < custom_colors.size() else Color.WHITE)

	for cell: Vector2i in grouped.keys():
		var list: Array = grouped[cell]
		var colors: Array = color_grouped[cell]
		var mm: MultiMesh = MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.use_colors = not custom_colors.is_empty()
		mm.mesh = scatter_mesh
		mm.instance_count = list.size()

		var mm_rid: RID = mm.get_rid()
		for idx: int in range(list.size()):
			RenderingServer.multimesh_instance_set_transform(mm_rid, idx, list[idx] as Transform3D)
			if mm.use_colors:
				RenderingServer.multimesh_instance_set_color(mm_rid, idx, colors[idx] as Color)

		var inst: MultiMeshInstance3D = MultiMeshInstance3D.new()
		inst.multimesh = mm
		inst.material_override = scatter_material
		inst.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		inst.visibility_range_end = visibility_end_meters
		inst.visibility_range_fade_mode = GeometryInstance3D.VISIBILITY_RANGE_FADE_SELF
		add_child(inst)
		_cell_meshes[cell] = inst

		if culling != null:
			var center_pos: Vector3 = Vector3((float(cell.x) + 0.5) * 32.0, 0.0, (float(cell.y) + 0.5) * 32.0)
			culling.register_visual(inst, center_pos, is_micro_ground_detail)

func clear_scatter() -> void:
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	for cell: Vector2i in _cell_meshes.keys():
		var inst: MultiMeshInstance3D = _cell_meshes[cell]
		if culling != null and is_instance_valid(inst):
			culling.unregister_visual(inst, cell)
		if is_instance_valid(inst):
			inst.queue_free()
	_cell_meshes.clear()
```

### 2.3. `res://source/engine/rendering/environment_fx.gd`
```gdscript
# res://source/engine/rendering/environment_fx.gd
class_name EnvironmentFx
extends Node

@export var world_environment: WorldEnvironment
@export var sun_light: DirectionalLight3D

func _ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.graphics_quality_changed.connect(apply_graphics_quality)
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	if cfg != null:
		apply_graphics_quality(cfg.shadow_quality, cfg.brightness)

func apply_graphics_quality(shadow_quality: int, brightness: float) -> void:
	if sun_light != null:
		sun_light.shadow_enabled = shadow_quality > 0
	if world_environment != null and world_environment.environment != null:
		world_environment.environment.adjustment_enabled = true
		world_environment.environment.adjustment_brightness = clampf(brightness, 0.7, 1.3)

func set_wind_parameters(strength: float, dir: Vector2) -> void:
	RenderingServer.global_shader_parameter_set(&"wind_strength", clampf(strength, 0.0, 2.0))
	if dir.length_squared() > 0.001:
		RenderingServer.global_shader_parameter_set(&"wind_direction", dir.normalized())
```

---

## 3. Mã Nguồn Shaders Chuẩn `gl_compatibility`

### 3.1. `res://assets/shaders/toon_mobile.gdshader`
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

### 3.2. `res://assets/shaders/vegetation_wind.gdshader`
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

### 3.3. `res://assets/shaders/stylized_water.gdshader`
```glsl
shader_type spatial;
render_mode cull_back, blend_mix;

uniform sampler2D DEPTH_TEXTURE : hint_depth_texture, filter_linear_mipmap;
uniform sampler2D normal_map_a : hint_normal, filter_linear_mipmap;
uniform sampler2D normal_map_b : hint_normal, filter_linear_mipmap;

uniform bool use_depth_foam = false; // Mặc định false cho hiệu năng GL_Compatibility tối đa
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


================================================================================
# Engine 11: VFX Ring-Buffer (`VfxPool`) & Audio Priority Stealing (`AudioPool`)

**Document ID:** `ENG-11`  
**Module Paths:** `res://source/engine/rendering/vfx_pool.gd`, `res://source/engine/kernel/audio_pool.gd`, `res://default_bus_layout.tres`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-06`

---

## 1. `VfxPool` (Ring-Buffer & Ngân Sách Tự Co Giãn)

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
	for _i: int in range(clamped_count):
		var root_node: Node3D = scene.instantiate() as Node3D
		if root_node == null:
			continue
		var handle: PoolableContract = PoolableContract.find_in(root_node)
		if handle == null:
			handle = PoolableContract.new()
			handle.name = &"PoolableContract"
			root_node.add_child(handle)
		add_child(root_node)
		handle.on_pool_release()
		list.append(handle)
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
	var host: Node3D = selected.get_host_3d()
	if host != null:
		host.global_position = world_pos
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

---

## 2. `AudioPool` (`AudioServer` Buses & `AudioStreamPolyphonic`)

* **Cấu trúc `res://default_bus_layout.tres`:**
  * Bus `0`: `Master`
  * Bus `1`: `BGM` (send -> `Master`)
  * Bus `2`: `SFX` (send -> `Master`, gắn `AudioEffectLowPassFilter` tắt mặc định, bật khi nhân vật lặn nước/choáng)
  * Bus `3`: `Voice` (send -> `Master`)
  * Bus `4`: `UI` (send -> `Master`)
* **20 kênh `AudioStreamPlayer3D` Priority Stealing + 1 `AudioStreamPolyphonic` cho UI/chân/vũ khí lặp nhanh.**

### `res://source/engine/kernel/audio_pool.gd`
```gdscript
# res://source/engine/kernel/audio_pool.gd
class_name AudioPool
extends SubsystemContract

const MAX_3D_CHANNELS: int = 20

var _streams: Dictionary[StringName, AudioStream] = {}
var _channels: Array[AudioStreamPlayer3D] = []
var _channel_priorities: PackedInt32Array = PackedInt32Array()
var _poly_player: AudioStreamPlayer = null
var _poly_playback: AudioStreamPlaybackPolyphonic = null
var _bgm_player: AudioStreamPlayer = null

func on_subsystem_init() -> void:
	_channel_priorities.resize(MAX_3D_CHANNELS)
	for i: int in range(MAX_3D_CHANNELS):
		var p: AudioStreamPlayer3D = AudioStreamPlayer3D.new()
		p.bus = &"SFX"
		p.max_distance = 32.0
		p.attenuation_model = AudioStreamPlayer3D.ATTENUATION_INVERSE_DISTANCE
		add_child(p)
		_channels.append(p)
		_channel_priorities[i] = 0

	var poly_stream: AudioStreamPolyphonic = AudioStreamPolyphonic.new()
	poly_stream.polyphony = 16
	_poly_player = AudioStreamPlayer.new()
	_poly_player.bus = &"SFX"
	_poly_player.stream = poly_stream
	add_child(_poly_player)
	_poly_player.play()
	_poly_playback = _poly_player.get_stream_playback() as AudioStreamPlaybackPolyphonic

	_bgm_player = AudioStreamPlayer.new()
	_bgm_player.bus = &"BGM"
	add_child(_bgm_player)

func register_stream(sfx_id: StringName, stream: AudioStream) -> void:
	if not sfx_id.is_empty() and stream != null:
		_streams[sfx_id] = stream

func play_2d_fast(sfx_id: StringName, volume_db: float = 0.0, pitch_scale: float = 1.0) -> void:
	if not _streams.has(sfx_id):
		return
	if _poly_playback == null and _poly_player != null:
		_poly_playback = _poly_player.get_stream_playback() as AudioStreamPlaybackPolyphonic
	if _poly_playback == null:
		return
	_poly_playback.play_stream(_streams[sfx_id], 0.0, volume_db, maxf(0.05, pitch_scale))

func play_3d(sfx_id: StringName, world_pos: Vector3, priority: int = 1, pitch_scale: float = 1.0) -> void:
	if not _streams.has(sfx_id):
		return
	var cam: Camera3D = get_viewport().get_camera_3d()
	var cam_pos: Vector3 = cam.global_position if cam != null else world_pos

	var chosen_idx: int = -1
	var worst_score: float = 999999.0

	for i: int in range(MAX_3D_CHANNELS):
		var ch: AudioStreamPlayer3D = _channels[i]
		if not ch.playing:
			chosen_idx = i
			break
		var dist: float = ch.global_position.distance_to(cam_pos)
		var score: float = float(_channel_priorities[i]) * 100.0 - dist
		if _channel_priorities[i] <= priority and score < worst_score:
			worst_score = score
			chosen_idx = i

	if chosen_idx == -1:
		return

	var target: AudioStreamPlayer3D = _channels[chosen_idx]
	target.stop()
	target.stream = _streams[sfx_id]
	target.global_position = world_pos
	target.pitch_scale = maxf(0.05, pitch_scale)
	_channel_priorities[chosen_idx] = priority
	target.play()

func play_bgm(bgm_stream: AudioStream) -> void:
	if _bgm_player == null or bgm_stream == null:
		return
	if _bgm_player.stream == bgm_stream and _bgm_player.playing:
		return
	_bgm_player.stream = bgm_stream
	_bgm_player.play()

func set_underwater_filter(enabled: bool) -> void:
	var sfx_bus: int = AudioServer.get_bus_index(&"SFX")
	if sfx_bus >= 0 and AudioServer.get_bus_effect_count(sfx_bus) > 0:
		AudioServer.set_bus_effect_enabled(sfx_bus, 0, enabled)
```


================================================================================
# Engine 12: Sandboxed Shader Pack System (`ShaderPackSubsystem`)

**Document ID:** `ENG-12`  
**Module Path:** `res://source/engine/rendering/shader_pack_subsystem.gd`  
**Dependencies:** `STD-01`, `ENG-03`, `ENG-08`, `ENG-10`

---

## 1. Kiểm Duyệt & Cách Ly Gói Shader Cộng Đồng

1. **Thư Mục & Định Dạng:** Hỗ trợ nạp tệp `.zip` tại `user://shader_packs/` qua `ZIPReader`. Lưu tên gói đang kích hoạt tại `user://shader_packs/active_pack.enc` (mã hóa AES-256 + HMAC-SHA256).
2. **Whitelist 7 Slots:** `character_toon.gdshader`, `environment_terrain.gdshader`, `vegetation_wind.gdshader`, `stylized_water.gdshader`, `sky_atmosphere.gdshader`, `vfx_particles.gdshader`, `post_process.gdshader`.
3. **Bảo Mật & Tương Thích `gl_compatibility`:** Từ chối ngay lập tức gói thiếu `pack.json`, chứa tệp thực thi/script (`.gd`, `.cs`, `.pck`, `.so`, `.dll`, `.exe`, `.sh`), hoặc chứa từ khóa không chạy trên GLES3 (`compute`, `imageStore`, `shared`).

---

## 2. Mã Nguồn Chuẩn Production (`shader_pack_subsystem.gd`)

```gdscript
# res://source/engine/rendering/shader_pack_subsystem.gd
class_name ShaderPackSubsystem
extends SubsystemContract

const PACKS_DIR: String = "user://shader_packs/"
const ACTIVE_CFG_PATH: String = "user://shader_packs/active_pack.enc"
const ENC_DOMAIN: StringName = &"shader_packs"

const WHITELIST_SLOTS: Array[String] = [
	"character_toon.gdshader",
	"environment_terrain.gdshader",
	"vegetation_wind.gdshader",
	"stylized_water.gdshader",
	"sky_atmosphere.gdshader",
	"vfx_particles.gdshader",
	"post_process.gdshader"
]

const FORBIDDEN_EXTENSIONS: Array[String] = [".gd", ".cs", ".pck", ".so", ".dll", ".exe", ".sh", ".dylib"]
const FORBIDDEN_GLSL_TOKENS: Array[String] = ["shader_type compute", "imageStore", "shared "]

var _active_shaders: Dictionary[String, Shader] = {}
var _active_pack_name: String = ""

func on_subsystem_init() -> void:
	if not DirAccess.dir_exists_absolute(PACKS_DIR):
		DirAccess.make_dir_recursive_absolute(PACKS_DIR)
	_restore_saved_pack()

func scan_available_packs() -> Array[Dictionary]:
	var results: Array[Dictionary] = []
	var dir: DirAccess = DirAccess.open(PACKS_DIR)
	if dir == null:
		return results
	dir.list_dir_begin()
	var entry_name: String = dir.get_next()
	while not entry_name.is_empty():
		if not dir.current_is_dir() and entry_name.ends_with(".zip"):
			var inspect: Dictionary = _inspect_zip_pack(PACKS_DIR + entry_name)
			inspect["file_name"] = entry_name
			results.append(inspect)
		entry_name = dir.get_next()
	dir.list_dir_end()
	return results

func apply_pack(zip_file_name: String) -> bool:
	var full_path: String = PACKS_DIR + zip_file_name
	var report: Dictionary = _inspect_zip_pack(full_path)
	if not bool(report.get("valid", false)):
		return false

	var zip: ZIPReader = ZIPReader.new()
	if zip.open(full_path) != OK:
		return false

	var compiled: Dictionary[String, Shader] = {}
	for slot: String in WHITELIST_SLOTS:
		var candidate_path: String = "shaders/" + slot
		if zip.file_exists(candidate_path):
			var code: String = zip.read_file(candidate_path).get_string_from_utf8()
			if _contains_forbidden_glsl(code):
				zip.close()
				return false
			var sh: Shader = Shader.new()
			sh.code = code
			compiled[slot] = sh
	zip.close()

	_active_shaders = compiled
	_active_pack_name = zip_file_name
	_save_active_pack_name(zip_file_name)
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.shader_pack_changed.emit()
	return true

func clear_pack() -> void:
	_active_shaders.clear()
	_active_pack_name = ""
	_save_active_pack_name("")
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.shader_pack_changed.emit()

func get_override_shader(slot_name: String) -> Shader:
	return _active_shaders.get(slot_name, null)

func _inspect_zip_pack(full_path: String) -> Dictionary:
	var zip: ZIPReader = ZIPReader.new()
	if zip.open(full_path) != OK:
		return {"valid": false, "error": "Cannot open archive"}
	var files: PackedStringArray = zip.get_files()
	if not files.has("pack.json"):
		zip.close()
		return {"valid": false, "error": "Missing pack.json"}

	for fpath: String in files:
		var lower: String = fpath.to_lower()
		for bad_ext: String in FORBIDDEN_EXTENSIONS:
			if lower.ends_with(bad_ext):
				zip.close()
				return {"valid": false, "error": "Forbidden file: " + fpath}

	var meta_raw: Variant = JSON.parse_string(zip.read_file("pack.json").get_string_from_utf8())
	zip.close()
	if not (meta_raw is Dictionary):
		return {"valid": false, "error": "Invalid pack.json"}
	return {
		"valid": true,
		"name": str(meta_raw.get("name", "Unnamed Pack")),
		"author": str(meta_raw.get("author", "Unknown")),
		"version": str(meta_raw.get("version", "1.0"))
	}

func _contains_forbidden_glsl(code: String) -> bool:
	for tok: String in FORBIDDEN_GLSL_TOKENS:
		if code.find(tok) != -1:
			return true
	return false

func _save_active_pack_name(pack_name: String) -> void:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var sealed: PackedByteArray = sec.encrypt_and_sign(pack_name.to_utf8_buffer(), ENC_DOMAIN)
	if not sealed.is_empty():
		SecuritySubsystem.write_atomic_bytes(ACTIVE_CFG_PATH, sealed)

func _restore_saved_pack() -> void:
	if not FileAccess.file_exists(ACTIVE_CFG_PATH):
		return
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var plain: PackedByteArray = sec.verify_and_decrypt(FileAccess.get_file_as_bytes(ACTIVE_CFG_PATH), ENC_DOMAIN)
	var saved_name: String = plain.get_string_from_utf8().strip_edges()
	if not saved_name.is_empty():
		if not apply_pack(saved_name):
			clear_pack()
```


================================================================================
# Engine 13: Fail-Safe LiveOps CDN & Signed Patch Pipeline (`LiveOpsSubsystem`)

**Document ID:** `ENG-13`  
**Module Path:** `res://source/engine/live_ops/live_ops_subsystem.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-08`

---

## 1. Hạ Tầng Cập Nhật Nóng Fail-Safe & Xác Thực Toàn Vẹn

* Vận hành trên **Cloudflare Pages** (Primary) và **GitHub Pages** (Fallback) theo 3 nguyên tắc:
  1. **Fail-Safe:** Tắt cờ `hot_update_enabled`, mất mạng, timeout `4.0s`, hoặc lỗi HTTP -> bỏ qua trong `< 5ms`, không chặn game offline.
  2. **Rolling Single File:** Duy nhất 1 tệp `user://patches/active_patch.pck` tích lũy.
  3. **Kiểm Tra Toàn Vẹn Hai Lớp:** Đối chiếu `SHA-256` (`HashingContext`) và xác thực cấu hình `local_manifest` thông qua `SecuritySubsystem` trước khi gọi `ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)`.

---

## 2. Cấu Hình Cô Lập (`res://data/schemas/live_ops.json`)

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

---

## 3. Mã Nguồn Chuẩn Production

```gdscript
# res://source/engine/live_ops/live_ops_subsystem.gd
class_name LiveOpsSubsystem
extends SubsystemContract

signal status_changed(status_text: String)

const CONFIG_PATH: String = "res://data/schemas/live_ops.json"
const PATCH_DIR: String = "user://patches/"
const ACTIVE_PCK_PATH: String = "user://patches/active_patch.pck"
const TEMP_PCK_PATH: String = "user://patches/download.tmp"
const LOCAL_MANIFEST_PATH: String = "user://patches/manifest.enc"
const ENC_DOMAIN: StringName = &"live_ops_manifest"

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
	if int(_config.get("client_version", 1)) < min_client:
		return false

	var has_patch: bool = bool(manifest.get("has_active_patch", false))
	var remote_ver: int = int(manifest.get("patch_version", 0))
	var patch_url: String = str(manifest.get("patch_url", "")).strip_edges()
	var expected_sha256: String = str(manifest.get("patch_sha256", "")).strip_edges().to_lower()

	if not has_patch or patch_url.is_empty() or expected_sha256.length() != 64:
		return false
	if remote_ver <= _get_local_version() and FileAccess.file_exists(ACTIVE_PCK_PATH):
		return false

	status_changed.emit("Đang tải gói cập nhật mới...")
	var ok: bool = await _download_to_disk(patch_url, TEMP_PCK_PATH, timeout * 6.0)
	if not ok or _compute_sha256(TEMP_PCK_PATH) != expected_sha256:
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
	if target_url.begins_with("https://"):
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
	if not url.begins_with("https://"):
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
	var body: PackedByteArray = res[3] as PackedByteArray
	if int(res[0]) != HTTPRequest.RESULT_SUCCESS or int(res[1]) != 200 or body.is_empty():
		return {}
	var parsed: Variant = JSON.parse_string(body.get_string_from_utf8())
	return parsed if parsed is Dictionary else {}

func _download_to_disk(url: String, dest: String, timeout: float) -> bool:
	if not url.begins_with("https://"):
		return false
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	http.download_file = dest
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return false
	var res: Array = await http.request_completed
	http.queue_free()
	return res.size() >= 2 and int(res[0]) == HTTPRequest.RESULT_SUCCESS and int(res[1]) == 200 and FileAccess.file_exists(dest)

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

func _read_local_manifest() -> Dictionary:
	if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
		return {}
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return {}
	var plain: PackedByteArray = sec.verify_and_decrypt(FileAccess.get_file_as_bytes(LOCAL_MANIFEST_PATH), ENC_DOMAIN)
	if plain.is_empty():
		return {}
	var parsed: Variant = JSON.parse_string(plain.get_string_from_utf8())
	return parsed if parsed is Dictionary else {}

func _get_local_version() -> int:
	return int(_read_local_manifest().get("patch_version", 0))

func _get_local_sha256() -> String:
	return str(_read_local_manifest().get("patch_sha256", "")).to_lower()

func _save_local_manifest(ver: int, sha: String) -> void:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var payload: PackedByteArray = JSON.stringify({"patch_version": ver, "patch_sha256": sha}).to_utf8_buffer()
	var sealed: PackedByteArray = sec.encrypt_and_sign(payload, ENC_DOMAIN)
	if not sealed.is_empty():
		SecuritySubsystem.write_atomic_bytes(LOCAL_MANIFEST_PATH, sealed)

func _remove_if_exists(path: String) -> void:
	if FileAccess.file_exists(path):
		DirAccess.remove_absolute(path)
```


================================================================================
# Engine 14: Android & iOS Production Export, Signing & Hotfix Packaging

**Document ID:** `ENG-14`  
**Module Path:** `res://export_presets.cfg`  
**Dependencies:** `STD-01`, `STD-06`, `ENG-08`, `ENG-13`

---

## 1. Cấu Hình Export Android (`Google Play .aab` & `.apk`)

* **Kiến trúc CPU:** Chỉ bật `arm64-v8a` (64-bit chuẩn Google Play; tắt `x86`/`x86_64` khi phát hành để giảm 50% dung lượng bộ cài).
* **Renderer & Texture:** `gl_compatibility`, bật `ETC2/ASTC` texture compression (`vram_compression/import_etc2_astc = true`).
* **Gradle Build & SDK:** `use_gradle_build = true`, `min_sdk = 24` (Android 7.0), `target_sdk = 35`.
* **Quyền Android Tối Thiểu (Principle of Least Privilege):**
  * Chỉ giữ `INTERNET` và `ACCESS_NETWORK_STATE` (cho `LiveOpsSubsystem` tải `.pck` từ Cloudflare/GitHub Pages).
  * Cấm xin quyền `READ_EXTERNAL_STORAGE`, `WRITE_EXTERNAL_STORAGE`, `ACCESS_FINE_LOCATION` hay `RECORD_AUDIO` — mọi dữ liệu lưu trữ nằm trong sandbox `user://` riêng tư của ứng dụng.
* **Ký Ứng Dụng (Release Signing):**
  * Tạo keystore bằng `keytool -genkeypair -v -keystore release.jks -keyalg RSA -keysize 2048 -validity 10000`.
  * Không commit `release.jks` hay mật khẩu lên Git; truyền qua biến môi trường CI (`GODOT_ANDROID_KEYSTORE_RELEASE_PATH`, `GODOT_ANDROID_KEYSTORE_RELEASE_USER`, `GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD`).

---

## 2. Cấu Hình Export iOS (`IPA / Xcode`)

* **Orientation:** Landscape Left + Landscape Right (`orientation = 6`).
* **Info.plist Privacy Keys:** Khai báo `NSMotionUsageDescription` giải thích sử dụng cảm biến con quay hồi chuyển (`Gyroscope`) cho tính năng điều khiển bay 3D.
* **Capabilities:** Không bật iCloud Drive backup trực tiếp cho thư mục `keystore/` (`device_seal.bin`), giữ khóa gắn với thiết bị hiện tại.

---

## 3. Quy Trình Đóng Gói Bản Vá Nóng (`active_patch.pck`)

1. Đặt chỉ những tài nguyên/JSON/script thay đổi vào thư mục staging đúng đường dẫn `res://...`.
2. Đóng gói bằng Godot CLI:
   ```bash
   godot --headless --export-pack "Android" patch_v1.pck
   ```
3. Tính mã SHA-256 trên máy build:
   ```bash
   sha256sum patch_v1.pck
   ```
4. Cập nhật `version.json` trên Cloudflare Pages & GitHub Pages với `patch_version`, `patch_url`, `patch_sha256` và `patch_size_bytes`.


================================================================================
# Engine 15: Automated QA, Headless Compilation Gate & Mobile Profiling

**Document ID:** `ENG-15`  
**Module Path:** `res://tests/`  
**Dependencies:** `STD-01`, `ENG-07`, `ENG-08`, `ENG-09`, `GDD-01`

---

## 1. Cổng Kiểm Định Tự Động Trước Khi Merge Code (CI Verification Gate)

Mọi thay đổi mã nguồn `.gd` hoặc dữ liệu `.json` phải vượt qua 4 bước kiểm tra tự động sau ở chế độ headless:

1. **Kiểm tra Biên Dịch GDScript 2.0 (0 Errors / 0 Warnings):**
   ```bash
   godot --headless --path . --quit --check-only
   ```
2. **Kiểm định Toàn Vẹn Dữ Liệu (`CatalogValidator`):**
   * Xác minh 100% `apply_status_id`, `vfx_id`, `sfx_id`, `species` tồn tại và không có vòng lặp `next_combo_id`.
3. **Bộ Unit Test Bảo Mật & Lưu Trữ (`tests/test_security_and_storage.gd`):**
   * **Test 1 (Encrypt-then-MAC Roundtrip):** Mã hóa `PackedByteArray` qua `SecuritySubsystem.encrypt_and_sign()`, giải mã và kiểm tra khớp bit 100%.
   * **Test 2 (Tamper Rejection):** Đảo 1 bit bất kỳ trong phần ciphertext hoặc header của blob `SecureEnvelope` -> bắt buộc trả về mảng rỗng và phát `security_tamper_detected`.
   * **Test 3 (WAL Crash Replay & Backup Fallback):** Ghi 10 bản ghi vào `WalStorage`, mô phỏng hỏng file `.sst.enc` chính -> xác nhận `WalStorage.open()` khôi phục thành công từ `*_backup.sst.enc` + replay toàn bộ 10 bản ghi WAL.
   * **Test 4 (Concurrent Compaction Shutdown):** Gọi `compact_to_sstable_async()` ngay trước `close()` -> xác nhận `WorkerThreadPool.wait_for_task_completion()` hoàn tất không lỗi.
4. **Bộ Kiểm Tra Không Rò Rỉ Pool & Culling (`tests/test_culling_and_pools.gd`):**
   * Acquire và Release 25 `CombatActor` liên tục qua `ActorPool` -> xác nhận `_buckets` trong `SpatialCullingSubsystem` trở về `0` phần tử sau khi thu hồi và chuyển vùng.

---

## 2. Danh Mục Kiểm Tra Thực Tế Trên Thiết Bị Thật (Android 3GB–4GB RAM & iOS)

| Hạng Mục Kiểm Tra | Tiêu Chuẩn Đạt |
| :--- | :--- |
| **Thời gian Boot (`BootView`)** | `< 4.0s` trên máy tầm trung (kể cả timeout CDN Offline `< 5ms`) |
| **RAM Cao Điểm Khi Giao Tranh** | `<= 320 MB` tổng RSS (`MemorySubsystem.get_static_memory_mb()` ổn định) |
| **Draw Calls Trên Màn Hình Đông Quái** | `<= 120` Draw Calls trên `gl_compatibility` |
| **Chuyển Vùng (`WorldState`)** | 0 lỗi, 0 tăng trưởng RAM sau 10 lần chuyển vùng qua lại |
| **Ẩn/Mở Lại App (Pause/Resume)** | Quay lại khung hình cũ tức thì (`0ms`), âm thanh khớp Bus Config |
| **Thoát An Toàn (`ShutdownView`)** | Ghi toàn bộ SSTable mã hóa trong `< 1.0s`, mở lại đúng tiến trình |


================================================================================
# Gameplay 01: Static Data Catalog & Validator (`CatalogSubsystem`)

**Document ID:** `GDD-01`  
**Module Paths:** `res://source/gameplay/catalog/catalog_subsystem.gd`, `catalog_validator.gd`  
**Dependencies:** `STD-01`, `STD-02`, `ENG-01`

---

## 1. Kiến Trúc Kho Dữ Liệu Tĩnh `O(1)` (`res://data/schemas/`)

* Toàn bộ thông số cân bằng được tách khỏi mã nguồn thành 7 bảng JSON tĩnh:
  * `items.json`, `skills.json`, `species.json`, `actors.json`, `mounts.json`, `companions.json`, `status_effects.json`.
* `CatalogSubsystem` nạp toàn bộ bảng vào RAM duy nhất 1 lần lúc Boot (`Pha 4`), chuyển mọi khóa sang `StringName` (`&"id"`) để tra cứu trong `O(1)` và không bao giờ đọc lại JSON trong lúc chiến đấu.
* Trong bản Debug/CI, `CatalogValidator.validate_all()` kiểm tra tính toàn vẹn khóa ngoại và phát hiện vòng lặp vô hạn của `next_combo_id`.

---

## 2. Mã Nguồn Chuẩn Production

### 2.1. `res://source/gameplay/catalog/catalog_subsystem.gd`
```gdscript
# res://source/gameplay/catalog/catalog_subsystem.gd
class_name CatalogSubsystem
extends SubsystemContract

const SCHEMA_TABLES: Dictionary[StringName, String] = {
	&"items": "res://data/schemas/items.json",
	&"skills": "res://data/schemas/skills.json",
	&"species": "res://data/schemas/species.json",
	&"actors": "res://data/schemas/actors.json",
	&"mounts": "res://data/schemas/mounts.json",
	&"companions": "res://data/schemas/companions.json",
	&"status_effects": "res://data/schemas/status_effects.json"
}

var _tables: Dictionary[StringName, Dictionary] = {}

func on_subsystem_init() -> void:
	for table_name: StringName in SCHEMA_TABLES.keys():
		_load_table(table_name, SCHEMA_TABLES[table_name])

func get_table(table_name: StringName) -> Dictionary:
	return _tables.get(table_name, {})

func get_record(table_name: StringName, record_id: StringName) -> Dictionary:
	var table: Dictionary = _tables.get(table_name, {})
	return table.get(record_id, {})

func _load_table(table_name: StringName, path: String) -> void:
	var typed_map: Dictionary[StringName, Dictionary] = {}
	if FileAccess.file_exists(path):
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(path))
		if parsed is Dictionary:
			for raw_key: Variant in parsed.keys():
				if parsed[raw_key] is Dictionary:
					var entry_dict: Dictionary = parsed[raw_key] as Dictionary
					typed_map[StringName(str(raw_key))] = entry_dict
	_tables[table_name] = typed_map
```

### 2.2. `res://source/gameplay/catalog/catalog_validator.gd`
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
	var actors: Dictionary = catalog.get_table(&"actors")
	var species_tbl: Dictionary = catalog.get_table(&"species")
	var items: Dictionary = catalog.get_table(&"items")

	for skill_id: StringName in skills.keys():
		var data: Dictionary = skills[skill_id] as Dictionary
		var status_id: StringName = StringName(str(data.get("apply_status_id", "")))
		if not status_id.is_empty() and not statuses.has(status_id):
			push_error("CatalogValidator: Skill '%s' references missing status '%s'" % [skill_id, status_id])
			ok = false
		if _has_combo_cycle(skill_id, skills):
			push_error("CatalogValidator: Circular next_combo_id detected at '%s'" % skill_id)
			ok = false

	for actor_id: StringName in actors.keys():
		var actor_data: Dictionary = actors[actor_id] as Dictionary
		var sp: StringName = StringName(str(actor_data.get("species", "")))
		if not sp.is_empty() and not species_tbl.has(sp):
			push_error("CatalogValidator: Actor '%s' references missing species '%s'" % [actor_id, sp])
			ok = false
		var loot_raw: Variant = actor_data.get("loot_table", [])
		if loot_raw is Array:
			for item_raw: Variant in (loot_raw as Array):
				var item_id: StringName = StringName(str(item_raw))
				if not items.has(item_id):
					push_error("CatalogValidator: Actor '%s' references missing loot item '%s'" % [actor_id, item_id])
					ok = false
	return ok

static func _has_combo_cycle(start_id: StringName, skills: Dictionary) -> bool:
	var visited: Dictionary[StringName, bool] = {}
	var curr: StringName = start_id
	while not curr.is_empty() and skills.has(curr):
		if visited.has(curr):
			return true
		visited[curr] = true
		var curr_data: Dictionary = skills[curr] as Dictionary
		curr = StringName(str(curr_data.get("next_combo_id", "")))
	return false
```


================================================================================
# Gameplay 02: Two-Tier Localization Pipeline (`LocaleSubsystem`)

**Document ID:** `GDD-02`  
**Module Path:** `res://source/gameplay/catalog/locale_subsystem.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-03`

---

## 1. Chiến Lược Đa Ngôn Ngữ 2 Tầng Tiết Kiệm RAM

Để hỗ trợ đa ngôn ngữ (`vi`, `en`, mở rộng thêm qua Hot-Update `.pck`) mà không làm phình bộ nhớ RAM trên thiết bị 3GB–4GB:

1. **Tầng 1 — Chuỗi Ngắn UI & Catalog (`.po` GNU Gettext trong `TranslationServer` C++):**
   * Các tệp `res://data/locales/<lang>/strings/ui_hud.po` và `catalog.po` được biên dịch/nạp qua `ResourceLoader` chỉ cho **1 ngôn ngữ hiện tại** vào `TranslationServer`.
   * Khi đổi ngôn ngữ trong `SettingsView`, gọi `TranslationServer.clear()` rồi nạp gói ngôn ngữ mới để giải phóng ngay ngôn ngữ cũ khỏi RAM.
2. **Tầng 2 — Văn Bản Cốt Truyện Dài (`.bbcode` On-Demand):**
   * Toàn bộ mô tả truyền thuyết vật phẩm, thư từ, cốt truyện nhiệm vụ lưu tại `res://data/locales/<lang>/lore/**/*.bbcode`.
   * Chỉ đọc vào `RichTextLabel` khi người chơi bấm mở `LoreModal`, và giải phóng chuỗi ngay khi đóng modal.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/catalog/locale_subsystem.gd
class_name LocaleSubsystem
extends SubsystemContract

var _active_locale: String = "vi"
var _loaded_translations: Array[Translation] = []

func on_subsystem_init() -> void:
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var lang: String = cfg.language_code if cfg != null else "vi"
	apply_locale(lang)

func apply_locale(lang_code: String) -> void:
	for prev: Translation in _loaded_translations:
		TranslationServer.remove_translation(prev)
	_loaded_translations.clear()

	_active_locale = lang_code
	TranslationServer.set_locale(lang_code)

	var paths: Array[String] = [
		"res://data/locales/%s/strings/ui_hud.po" % lang_code,
		"res://data/locales/%s/strings/catalog.po" % lang_code
	]
	for path: String in paths:
		if ResourceLoader.exists(path):
			var tr_res: Translation = ResourceLoader.load(path) as Translation
			if tr_res != null:
				TranslationServer.add_translation(tr_res)
				_loaded_translations.append(tr_res)

func load_lore_bbcode(category: String, entry_id: StringName) -> String:
	var path: String = "res://data/locales/%s/lore/%s/%s.bbcode" % [_active_locale, category, String(entry_id)]
	if FileAccess.file_exists(path):
		return FileAccess.get_file_as_string(path)
	return tr(&"LORE_NOT_FOUND")
```


================================================================================
# Gameplay 03: Region Streaming & World Transition (`WorldState`)

**Document ID:** `GDD-03`  
**Module Path:** `res://source/gameplay/world/world_state.gd`  
**Dependencies:** `STD-03`, `ENG-05`, `ENG-06`, `ENG-09`

---

## 1. Quy Trình Chuyển Vùng Không Rò Rỉ Bộ Nhớ (Zero-Leak Transition)

1. Phát `region_transition_started` qua `SignalSubsystem` để UI mở màn che chuyển cảnh.
2. Thu hồi 100% thực thể động (`ActorPool`, `CompanionPool`, `VfxPool`, `FloatingUiPool`) trước khi xóa cảnh cũ.
3. Gọi `SpatialCullingSubsystem.clear_region_buckets()` để xóa sạch tham chiếu ô lưới 32x32m cũ.
4. `queue_free()` Scene vùng cũ và chờ `2` khung hình cho trình dọn rác VRAM/GLES3 thu hồi tài nguyên.
5. Dùng `ResourceLoader.load_threaded_request()` (luồng nền C++) để nạp Scene vùng mới mượt mà.

---

## 2. Mã Nguồn Chuẩn Production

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
	var actor_pool: ActorPool = GameEngine.get_subsystem(ActorPool) as ActorPool
	if actor_pool != null:
		actor_pool.release_all_actors()
	var comp_pool: CompanionPool = GameEngine.get_subsystem(CompanionPool) as CompanionPool
	if comp_pool != null:
		comp_pool.release_all_companions()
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
# Gameplay 04: Ground Locomotion & Data-Driven Mobility Skills (`GroundLocomotion`)

**Document ID:** `GDD-04`  
**Module Path:** `res://source/gameplay/movement/ground_locomotion.gd`  
**Dependencies:** `STD-01`, `STD-03`, `GDD-01`

---

## 1. Quy Tắc Vận Động Mặt Đất

1. **Tách Bạch Di Chuyển Thường & Kỹ Năng Né Đòn:**
   * `GroundLocomotion` xử lý chạy bộ (`Walk`/`Run`), chạy nước rút (`Sprint`), nhảy (`Jump`), trọng lực và xoay hướng mượt qua `lerp_angle()`.
   * **Không có khung hình bất tử miễn phí (No Free I-Frames):** Né đòn thực chiến dựa vào quan sát cảnh báo đỏ (`AI_TELEGRAPH`), hủy pha thu chiêu (`Recovery Cancel`) hoặc kích hoạt kỹ năng chủ động.
2. **Kỹ Năng Di Chuyển (`Mobility Skills` trong `skills.json`):**
   * `Dash`, `Roll`, `Backstep`, `Blink` đọc thông số `stamina_cost`, `cooldown_sec`, `dash_speed`, `duration_sec`, `invulnerability_sec` trực tiếp từ `CatalogSubsystem`.
   * Chỉ cấp I-Frames khi `invulnerability_sec > 0.0` trong dữ liệu JSON.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/movement/ground_locomotion.gd
class_name GroundLocomotion
extends Node

@export var walk_speed: float = 4.2
@export var run_speed: float = 6.8
@export var sprint_speed: float = 9.4
@export var jump_velocity: float = 7.6
@export var gravity_accel: float = 22.0
@export var turn_speed: float = 12.0

var _mobility_timer: float = 0.0
var _mobility_velocity: Vector3 = Vector3.ZERO

func start_mobility_impulse(dir: Vector3, speed: float, duration_sec: float) -> void:
	if dir.length_squared() <= 0.001:
		return
	_mobility_velocity = dir.normalized() * speed
	_mobility_timer = maxf(0.05, duration_sec)

func step_movement(body: CharacterBody3D, delta: float, move_input: Vector2, cam_yaw: float, is_sprinting: bool, want_jump: bool) -> void:
	if not body.is_on_floor():
		body.velocity.y -= gravity_accel * delta
	elif want_jump:
		body.velocity.y = jump_velocity

	if _mobility_timer > 0.0:
		_mobility_timer -= delta
		body.velocity.x = _mobility_velocity.x
		body.velocity.z = _mobility_velocity.z
		body.move_and_slide()
		return

	var input_len: float = move_input.length()
	if input_len > 0.05:
		var wish_dir: Vector3 = (Vector3(move_input.x, 0.0, move_input.y).rotated(Vector3.UP, cam_yaw)).normalized()
		var target_speed: float = sprint_speed if is_sprinting else (run_speed if input_len > 0.65 else walk_speed)
		body.velocity.x = lerpf(body.velocity.x, wish_dir.x * target_speed, 14.0 * delta)
		body.velocity.z = lerpf(body.velocity.z, wish_dir.z * target_speed, 14.0 * delta)
		var target_yaw: float = atan2(-wish_dir.x, -wish_dir.z)
		body.rotation.y = lerp_angle(body.rotation.y, target_yaw, turn_speed * delta)
	else:
		body.velocity.x = lerpf(body.velocity.x, 0.0, 16.0 * delta)
		body.velocity.z = lerpf(body.velocity.z, 0.0, 16.0 * delta)

	body.move_and_slide()
```


================================================================================
# Gameplay 05: Modular Gyroscope Flight (`FlightAbility`)

**Document ID:** `GDD-05`  
**Module Path:** `res://source/gameplay/movement/flight_ability.gd`  
**Dependencies:** `STD-01`, `ENG-03`, `ENG-09`

---

## 1. Kiến Trúc Thành Phần Bay Độc Lập (Plug-and-Play)

`FlightAbility` là node năng lực gắn rời — **không gắn chết vào Player**, dùng chung cho:
* **Phi Kiếm (`SWORD_MOUNT`):** Tháo kiếm từ `BackSocket`, phóng to theo `mount_scale`, gắn vào `FootMountSocket`.
* **Pháp Khí (`ARTIFACT_MOUNT`):** Đài sen, hồ lô, quạt thần từ `CompanionPool`.
* **Linh Sủng Bay (`BEAST_MOUNT`):** Thú cưỡi có `"can_fly": true` trong `companions.json`.
* **Phi Thuyền (`AIRSHIP_MOUNT`):** Mở rộng FOV `ActionCamera` lên `75.0`.
* **Sinh Vật Tự Nhiên Hệ Phi Hành (`AERIAL`):** Chim ưng, Rồng, Yêu linh bay lượn tuần tra.

### Sensor Fusion Chống Trôi Gyro (Complementary Filter)
1. Khi bấm `TAKE_OFF`, gọi `calibrate_neutral_pose()` lấy góc trọng lực `Input.get_gravity()` làm gốc `_neutral_pitch_ref` (đứng, ngồi hay nằm đều bay thoải mái).
2. Mỗi tick `60Hz`: lấy 96% tích phân `Input.get_gyroscope()` + 4% `Input.get_gravity()` chuẩn hóa để triệt tiêu hoàn toàn hiện tượng trôi góc.
3. Nếu tắt `flight_gyro_enabled` -> tự động dùng góc xoay `ActionCamera`.
4. Cạn năng lượng bay -> chuyển sang `Safe Glide` hạ cánh an toàn. Bay cao `> 25.0m` -> kích hoạt Altitude Culling trong `SpatialCullingSubsystem`.

---

## 2. Mã Nguồn Chuẩn Production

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
		var prev_energy: float = current_energy
		current_energy = minf(max_flight_energy, current_energy + energy_regen_per_sec * delta)
		if not is_equal_approx(prev_energy, current_energy):
			flight_energy_updated.emit(current_energy, max_flight_energy)
		return Vector3.ZERO

	var drain: float = boost_drain_per_sec if is_boosting else energy_drain_per_sec
	var prev_active_energy: float = current_energy
	current_energy = maxf(0.0, current_energy - drain * delta)
	if not is_equal_approx(prev_active_energy, current_energy):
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
	var wish_raw: Vector3 = forward_dir * maxf(0.25, -move_input.y) + right_dir * move_input.x
	var wish_dir: Vector3 = wish_raw.normalized() if wish_raw.length_squared() > 0.001 else forward_dir
	var final_speed: float = base_flight_speed * (boost_speed_multiplier if is_boosting else 1.0)
	return wish_dir * final_speed
```


================================================================================
# Gameplay 06: Data-Driven Combat Loop, `PhysicsServer3D` Hitboxes & Parry (`CombatLoop`)

**Document ID:** `GDD-06`  
**Module Paths:** `res://source/gameplay/combat/combat_loop.gd`, `combat_formulas.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-02`, `GDD-01`

---

## 1. Đồ Thị Combo Hướng Dữ Liệu (`skills.json`) & Cơ Chế Chiến Đấu 60Hz

1. **Chuỗi Combo Đồ Thị:** Không code cứng chuỗi chiêu trong GDScript; đọc `next_combo_id`, `startup_sec`, `active_sec`, `recovery_sec`, `damage_mult`, `stamina_cost`, `vfx_id`, `sfx_id`, `apply_status_id` từ `CatalogSubsystem`.
2. **Input Buffering (`0.15s`):** Lưu lệnh bấm nút trong `150ms` cuối pha đánh để kích hoạt mượt ở khung hình đầu tiên của đòn kế tiếp.
3. **Guard & Perfect Parry (`0.15s`):**
   * Giữ Guard: giảm `70%` sát thương, trừ Stamina theo đòn; cạn Stamina chuyển `STATE_STAGGER`.
   * Bấm Guard trong `0.15s` trước va chạm: chặn `100%` sát thương, `0` mất Stamina, kích hoạt `hit_stop_triggered(0.05, 0.08)`, phát VFX tia lửa và mở khóa `counter_skill_id` trong `1.5s`.
4. **Hitbox C++ `PhysicsServer3D`:** Dùng `PhysicsShapeQueryParameters3D` + `SphereShape3D` cấp phát sẵn 1 lần trong `on_subsystem_init()`, lọc trực tiếp theo Bitmask Layer `1 << 4` (`EnemyHurtbox`).

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/combat/combat_loop.gd
class_name CombatLoop
extends SubsystemContract

const HITBOX_MASK_ENEMY: int = 1 << 4
const HITBOX_MASK_PLAYER: int = 1 << 3
const MAX_HIT_RESULTS: int = 16
const PARRY_WINDOW_SEC: float = 0.15
const INPUT_BUFFER_SEC: float = 0.15

var _sphere_shape: SphereShape3D = SphereShape3D.new()
var _query: PhysicsShapeQueryParameters3D = PhysicsShapeQueryParameters3D.new()

func on_subsystem_init() -> void:
	_sphere_shape.radius = 2.2
	_query.shape = _sphere_shape
	_query.collide_with_areas = true
	_query.collide_with_bodies = false
	_query.collision_mask = HITBOX_MASK_ENEMY

func query_melee_targets(world_space_rid: RID, origin: Vector3, radius: float, mask: int, exclude_rids: Array[RID]) -> Array[Dictionary]:
	_sphere_shape.radius = radius
	_query.transform = Transform3D(Basis.IDENTITY, origin)
	_query.collision_mask = mask
	_query.exclude = exclude_rids
	var direct_state: PhysicsDirectSpaceState3D = PhysicsServer3D.space_get_direct_state(world_space_rid)
	if direct_state == null:
		return []
	return direct_state.intersect_shape(_query, MAX_HIT_RESULTS)
```

### `res://source/gameplay/combat/combat_formulas.gd`
```gdscript
# res://source/gameplay/combat/combat_formulas.gd
class_name CombatFormulas
extends RefCounted

static func compute_damage(atk: float, skill_mult: float, target_def: float, crit_rate: float, crit_mult: float) -> Dictionary:
	var mitigation: float = 100.0 / (100.0 + maxf(0.0, target_def))
	var base_dmg: float = atk * skill_mult * mitigation
	var is_crit: bool = randf() < clampf(crit_rate, 0.0, 1.0)
	if is_crit:
		base_dmg *= maxf(1.2, crit_mult)
	return {
		"amount": maxi(1, int(roundf(base_dmg))),
		"is_crit": is_crit
	}
```


================================================================================
# Gameplay 07: Dual-Layer Status Effects & Species Domain Rules (`StatusEffect`)

**Document ID:** `GDD-07`  
**Module Path:** `res://source/gameplay/combat/status_effect.gd`  
**Dependencies:** `STD-01`, `ENG-10`, `ENG-11`, `GDD-01`

---

## 1. Hiển Thị Trạng Thái Bất Lợi Kép (`StatusEffect`)

* **Lớp 1 — Toàn Thân (Shader Uniform + Socket VFX từ `VfxPool`):**
  * `STUN`: Gắn vòng sao từ `VfxPool` vào `HeadTopSocket` + kích hoạt state choáng trên `AnimationTree`.
  * `FREEZE`: Gọi `mesh.set_instance_shader_parameter(&"freeze_amount", 1.0)` trên `toon_mobile.gdshader` + tạm dừng `AnimationTree.active = false`.
  * `BURN` / `POISON`: Gắn hạt lửa/khói độc từ `VfxPool` vào `ChestSocket`, tích sát thương theo tick `1.0s` (không dùng `_process` mỗi frame).
* **Lớp 2 — Icon 2D Trên HUD:** Chỉ hiển thị biểu tượng đếm ngược dưới thanh máu Boss/Mục tiêu đang khóa để tránh rối mắt trên màn hình điện thoại.

---

## 2. Ma Trận Phân Loại Sinh Vật Theo Loài (`res://data/schemas/species.json`)

| Mã Loài (`SpeciesType`) | Miền Vận Động (`LocomotionDomain`) | Quy Tắc Vật Lý & Năng Lực Bắt Buộc |
| :--- | :--- | :--- |
| `BEAST` / `HUMANOID` / `CONSTRUCT` | `TERRESTRIAL` (Mặt đất) | Chịu trọng lực (`is_on_floor()`), cấm gắn `FlightAbility`, kiểm tra mép vực qua `PhysicsServer3D` raycast. |
| `AVIAN` / `DRAGON` / `SKY_SPIRIT` | `AERIAL` (Phi hành) | Gắn `FlightAbility` độc lập, tuần tra ở `preferred_altitude`, ép hạ cánh khi trúng `STUN` hoặc `FREEZE`. |
| `AQUATIC` / `AMPHIBIAN` | `AMPHIBIOUS` (Lưỡng cư) | Di chuyển bình thường cả trên cạn lẫn dưới vùng mặt nước `stylized_water`. |
| `WRAITH` / `ELEMENTAL` | `ETHEREAL` (Phi vật thể) | Lơ lửng cố định `0.8m` (`hover_offset`), miễn nhiễm bẫy mặt đất. |

---

## 3. Mã Nguồn Chuẩn Production (`status_effect.gd`)

```gdscript
# res://source/gameplay/combat/status_effect.gd
class_name StatusEffect
extends Node

signal status_applied(status_id: StringName, duration_sec: float)
signal status_removed(status_id: StringName)
signal dot_damage_tick(amount: int, status_id: StringName)

@export var target_mesh: MeshInstance3D
@export var target_anim_tree: AnimationTree
@export var head_socket: Node3D
@export var chest_socket: Node3D

var _active_timers: Dictionary[StringName, float] = {}
var _dot_accum: float = 0.0

func apply_status(status_id: StringName) -> void:
	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog == null:
		return
	var data: Dictionary = catalog.get_record(&"status_effects", status_id)
	if data.is_empty():
		return

	var duration: float = maxf(0.2, float(data.get("duration_sec", 3.0)))
	_active_timers[status_id] = maxf(_active_timers.get(status_id, 0.0), duration)
	_apply_visual_layer(status_id, data, true)
	status_applied.emit(status_id, duration)

func has_status(status_id: StringName) -> bool:
	return _active_timers.has(status_id)

func is_movement_locked() -> bool:
	return _active_timers.has(&"status_stun") or _active_timers.has(&"status_freeze")

func clear_all() -> void:
	for sid: StringName in _active_timers.keys():
		_apply_visual_layer(sid, {}, false)
		status_removed.emit(sid)
	_active_timers.clear()
	_dot_accum = 0.0

func _physics_process(delta: float) -> void:
	if _active_timers.is_empty():
		return

	var expired: Array[StringName] = []
	for sid: StringName in _active_timers.keys():
		var left: float = _active_timers[sid] - delta
		if left <= 0.0:
			expired.append(sid)
		else:
			_active_timers[sid] = left

	for sid: StringName in expired:
		_active_timers.erase(sid)
		_apply_visual_layer(sid, {}, false)
		status_removed.emit(sid)

	_dot_accum += delta
	if _dot_accum >= 1.0:
		_dot_accum = 0.0
		_process_dot_ticks()

func _process_dot_ticks() -> void:
	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog == null:
		return
	for sid: StringName in _active_timers.keys():
		var data: Dictionary = catalog.get_record(&"status_effects", sid)
		var tick_dmg: int = int(data.get("dot_damage_per_sec", 0))
		if tick_dmg > 0:
			dot_damage_tick.emit(tick_dmg, sid)

func _apply_visual_layer(status_id: StringName, data: Dictionary, active: bool) -> void:
	if status_id == &"status_freeze":
		if target_mesh != null:
			target_mesh.set_instance_shader_parameter(&"freeze_amount", 1.0 if active else 0.0)
		if target_anim_tree != null:
			target_anim_tree.active = not active
	elif active:
		var vfx_id: StringName = StringName(str(data.get("vfx_id", "")))
		var vfx_pool: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
		if vfx_pool != null and not vfx_id.is_empty():
			var anchor: Node3D = head_socket if status_id == &"status_stun" else chest_socket
			var pos: Vector3 = anchor.global_position if anchor != null else (get_parent() as Node3D).global_position
			vfx_pool.spawn_vfx(vfx_id, pos)
```


================================================================================
# Gameplay 08: Enemy AI (`EnemyAi`), VAT Swarm (`SwarmMultiMesh`), `ActorPool` & `LootDrop`

**Document ID:** `GDD-08`  
**Module Paths:** `res://source/gameplay/actors/enemy_ai.gd`, `combat_actor.gd`, `swarm_multimesh.gd`, `loot_drop.gd`, `res://source/gameplay/combat/actor_pool.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-06`, `ENG-09`, `GDD-06`, `GDD-07`

---

## 1. Cấu Trúc Scene Tree Chuẩn Của `CombatActor` (`.tscn`)

```text
CombatActor (CharacterBody3D -> combat_actor.gd, CollisionLayer=3 EnemyBody, Mask=1 Terrain)
├── PoolableContract (poolable_contract.gd)
├── MeshRoot (Node3D)
│   └── BodyMesh (MeshInstance3D -> toon_mobile.gdshader)
├── AnimationTree (C++ StateMachine)
├── HurtboxArea (Area3D -> CollisionLayer=5 EnemyHurtbox, Monitoring=false)
│   └── CollisionShape3D
├── VisibilityNotifier (VisibleOnScreenNotifier3D)
├── HeadTopSocket (Marker3D)
├── ChestSocket (Marker3D)
├── WeaponHandSocket (Marker3D)
├── StatusEffect (status_effect.gd)
└── EnemyAi (enemy_ai.gd)
```

---

## 2. Mã Nguồn Production Đầy Đủ

### 2.1. `res://source/gameplay/actors/combat_actor.gd`
```gdscript
# res://source/gameplay/actors/combat_actor.gd
class_name CombatActor
extends CharacterBody3D

@export var max_hp: int = 100
@export var atk_stat: float = 18.0
@export var def_stat: float = 10.0
@export var pool_handle: PoolableContract
@export var body_mesh: MeshInstance3D
@export var anim_tree: AnimationTree
@export var status_fx: StatusEffect
@export var enemy_ai: EnemyAi
@export var visibility_notifier: VisibleOnScreenNotifier3D

var actor_id: StringName = &""
var current_hp: int = 100
var is_boss: bool = false
var _cull_cell: Vector2i = Vector2i.ZERO
var _cull_registered: bool = false

func _ready() -> void:
	if pool_handle == null:
		pool_handle = PoolableContract.find_in(self)
	if pool_handle != null:
		pool_handle.pool_acquired.connect(_on_pool_acquired)
		pool_handle.pool_released.connect(_on_pool_released)
	if visibility_notifier != null:
		visibility_notifier.screen_entered.connect(_on_screen_entered)
		visibility_notifier.screen_exited.connect(_on_screen_exited)

func _on_pool_acquired(spawn_context: Dictionary) -> void:
	actor_id = StringName(str(spawn_context.get("actor_id", "mob_wolf")))
	is_boss = bool(spawn_context.get("is_boss", false))
	max_hp = maxi(1, int(spawn_context.get("max_hp", 100)))
	atk_stat = float(spawn_context.get("atk", 18.0))
	def_stat = float(spawn_context.get("def", 10.0))
	current_hp = max_hp
	velocity = Vector3.ZERO

	if enemy_ai != null:
		var player_node: Node3D = spawn_context.get("player_target", null) as Node3D
		enemy_ai.reset_anchor(global_position, player_node, atk_stat)
	if anim_tree != null:
		anim_tree.active = true

	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		_cull_cell = culling.register_visual(self, global_position, false)
		_cull_registered = true

func _on_pool_released() -> void:
	if _cull_registered:
		var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
		if culling != null:
			culling.unregister_visual(self, _cull_cell)
		_cull_registered = false
	if status_fx != null:
		status_fx.clear_all()
	if anim_tree != null:
		anim_tree.active = false

func _on_screen_entered() -> void:
	if anim_tree != null:
		anim_tree.active = true
	if enemy_ai != null:
		enemy_ai.set_on_screen(true)

func _on_screen_exited() -> void:
	if anim_tree != null:
		anim_tree.active = false
	if enemy_ai != null:
		enemy_ai.set_on_screen(false)

func apply_hit(raw_amount: int, is_crit: bool, status_id: StringName = &"") -> void:
	if pool_handle == null or not pool_handle.is_pool_active() or current_hp <= 0:
		return
	current_hp = maxi(0, current_hp - raw_amount)
	_trigger_hit_flash()

	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.damage_number_requested.emit(global_position + Vector3(0.0, 1.8, 0.0), raw_amount, is_crit, &"")

	if not status_id.is_empty() and status_fx != null:
		status_fx.apply_status(status_id)

	if current_hp <= 0:
		_on_defeated()

func _trigger_hit_flash() -> void:
	if body_mesh == null:
		return
	body_mesh.set_instance_shader_parameter(&"hit_flash", 1.0)
	var tw: Tween = create_tween()
	tw.tween_method(func(val: float) -> void:
		if is_instance_valid(body_mesh):
			body_mesh.set_instance_shader_parameter(&"hit_flash", val)
	, 1.0, 0.0, 0.12)

func _on_defeated() -> void:
	var pool: ActorPool = GameEngine.get_subsystem(ActorPool) as ActorPool
	if pool != null:
		pool.spawn_loot(&"item_gold_pouch", global_position)
	if pool_handle != null:
		pool_handle.request_return_to_pool()
```

### 2.2. `res://source/gameplay/actors/enemy_ai.gd` (`NavigationServer3D` 4Hz + Offscreen 5Hz)
```gdscript
# res://source/gameplay/actors/enemy_ai.gd
class_name EnemyAi
extends Node

enum State { PATROL, PURSUIT, TELEGRAPH, RECOVER }

@export var detect_radius: float = 14.0
@export var leash_radius: float = 24.0
@export var attack_range: float = 2.4
@export var move_speed: float = 4.6
@export var telegraph_sec: float = 0.35
@export var recover_sec: float = 0.65

var current_state: State = State.PATROL
var _home_anchor: Vector3 = Vector3.ZERO
var _target_node: Node3D = null
var _attack_power: float = 18.0
var _is_on_screen: bool = true
var _ai_accum: float = 0.0
var _nav_accum: float = 0.0
var _state_timer: float = 0.0
var _cached_path: PackedVector3Array = PackedVector3Array()
var _path_idx: int = 0

func reset_anchor(anchor_pos: Vector3, player_target: Node3D, base_atk: float = 18.0) -> void:
	_home_anchor = anchor_pos
	_target_node = player_target
	_attack_power = base_atk
	current_state = State.PATROL
	_state_timer = 0.0
	_cached_path.clear()
	_path_idx = 0

func set_on_screen(visible_on_screen: bool) -> void:
	_is_on_screen = visible_on_screen

func _physics_process(delta: float) -> void:
	var tick_interval: float = (1.0 / 60.0) if _is_on_screen else 0.20 # 60Hz vs 5Hz offscreen
	_ai_accum += delta
	if _ai_accum < tick_interval:
		return
	var step_dt: float = _ai_accum
	_ai_accum = 0.0

	var body: CharacterBody3D = get_parent() as CharacterBody3D
	if body == null or not body.visible:
		return

	if not body.is_on_floor():
		body.velocity.y -= 22.0 * step_dt

	match current_state:
		State.PATROL:
			body.velocity.x = 0.0
			body.velocity.z = 0.0
			body.move_and_slide()
			if _target_node != null and body.global_position.distance_to(_target_node.global_position) <= detect_radius:
				current_state = State.PURSUIT
		State.PURSUIT:
			_step_pursuit(body, step_dt)
		State.TELEGRAPH:
			body.velocity.x = 0.0
			body.velocity.z = 0.0
			body.move_and_slide()
			_state_timer -= step_dt
			if _state_timer <= 0.0:
				_execute_attack(body)
				_state_timer = recover_sec
				current_state = State.RECOVER
		State.RECOVER:
			body.velocity.x = 0.0
			body.velocity.z = 0.0
			body.move_and_slide()
			_state_timer -= step_dt
			if _state_timer <= 0.0:
				current_state = State.PURSUIT

func _step_pursuit(body: CharacterBody3D, step_dt: float) -> void:
	if _target_node == null or body.global_position.distance_to(_home_anchor) > leash_radius:
		current_state = State.PATROL
		return

	var dist: float = body.global_position.distance_to(_target_node.global_position)
	if dist <= attack_range:
		current_state = State.TELEGRAPH
		_state_timer = telegraph_sec
		var vfx_pool: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
		if vfx_pool != null:
			vfx_pool.spawn_vfx(&"vfx_boss_telegraph", body.global_position, {}, true)
		return

	_nav_accum += step_dt
	if _nav_accum >= 0.25: # Max 4Hz NavigationServer3D C++ pathing
		_nav_accum = 0.0
		var nav_map: RID = body.get_world_3d().navigation_map
		if nav_map.is_valid():
			_cached_path = NavigationServer3D.map_get_path(nav_map, body.global_position, _target_node.global_position, true)
			_path_idx = 0

	var next_pt: Vector3 = _target_node.global_position
	if _path_idx < _cached_path.size():
		next_pt = _cached_path[_path_idx]
		if body.global_position.distance_to(next_pt) < 0.8:
			_path_idx += 1

	var dir: Vector3 = next_pt - body.global_position
	dir.y = 0.0
	if dir.length_squared() > 0.001:
		var norm_dir: Vector3 = dir.normalized()
		body.velocity.x = norm_dir.x * move_speed
		body.velocity.z = norm_dir.z * move_speed
		body.rotation.y = lerp_angle(body.rotation.y, atan2(-norm_dir.x, -norm_dir.z), 10.0 * step_dt)
	body.move_and_slide()

func _execute_attack(body: CharacterBody3D) -> void:
	var combat: CombatLoop = GameEngine.get_subsystem(CombatLoop) as CombatLoop
	if combat == null:
		return
	var forward_origin: Vector3 = body.global_position - body.global_transform.basis.z * 1.4
	var hits: Array[Dictionary] = combat.query_melee_targets(body.get_world_3d().space, forward_origin, 1.8, CombatLoop.HITBOX_MASK_PLAYER, [])
	for hit: Dictionary in hits:
		var collider_obj: Object = hit.get("collider", null) as Object
		var target_node: Node = collider_obj as Node
		if target_node != null and target_node.get_parent() != null and target_node.get_parent().has_method(&"apply_hit"):
			var dmg_result: Dictionary = CombatFormulas.compute_damage(_attack_power, 1.0, 0.0, 0.05, 1.5)
			target_node.get_parent().call(&"apply_hit", int(dmg_result["amount"]), bool(dmg_result["is_crit"]), &"")
```

### 2.3. `res://source/gameplay/actors/swarm_multimesh.gd` (1 Draw Call VAT)
```gdscript
# res://source/gameplay/actors/swarm_multimesh.gd
class_name SwarmMultiMesh
extends MultiMeshInstance3D

@export var boid_count: int = 80
@export var swarm_radius: float = 12.0

var _positions: PackedVector3Array = PackedVector3Array()
var _phases: PackedFloat32Array = PackedFloat32Array()

func _ready() -> void:
	if multimesh == null:
		return
	multimesh.transform_format = MultiMesh.TRANSFORM_3D
	multimesh.use_custom_data = true
	multimesh.instance_count = boid_count
	_positions.resize(boid_count)
	_phases.resize(boid_count)
	for i: int in range(boid_count):
		var angle: float = (float(i) / float(boid_count)) * TAU
		_positions[i] = Vector3(cos(angle) * swarm_radius * 0.5, randf_range(1.0, 4.0), sin(angle) * swarm_radius * 0.5)
		_phases[i] = randf() * TAU

func on_culling_visibility_changed(is_visible_now: bool) -> void:
	set_process(is_visible_now)

func _process(delta: float) -> void:
	if not visible or multimesh == null:
		return
	var mm_rid: RID = multimesh.get_rid()
	for i: int in range(boid_count):
		_phases[i] += delta * 2.2
		var p: Vector3 = _positions[i] + Vector3(cos(_phases[i]) * 0.4, sin(_phases[i] * 1.5) * 0.25, sin(_phases[i]) * 0.4)
		RenderingServer.multimesh_instance_set_transform(mm_rid, i, Transform3D(Basis.IDENTITY, p))
		RenderingServer.multimesh_instance_set_custom_data(mm_rid, i, Color(fmod(_phases[i], 1.0), 1.0, 0.0, 0.0))
```

### 2.4. `res://source/gameplay/actors/loot_drop.gd` & `res://source/gameplay/combat/actor_pool.gd`
```gdscript
# res://source/gameplay/actors/loot_drop.gd
class_name LootDrop
extends Node3D

@export var pool_handle: PoolableContract

var item_id: StringName = &""
var _magnet_target: Node3D = null
var _cull_cell: Vector2i = Vector2i.ZERO

func _ready() -> void:
	if pool_handle == null:
		pool_handle = PoolableContract.find_in(self)
	if pool_handle != null:
		pool_handle.pool_acquired.connect(_on_pool_acquired)
		pool_handle.pool_released.connect(_on_pool_released)

func _on_pool_acquired(spawn_context: Dictionary) -> void:
	item_id = StringName(str(spawn_context.get("item_id", "item_gold_pouch")))
	_magnet_target = null
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		_cull_cell = culling.register_visual(self, global_position, false)

func _on_pool_released() -> void:
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		culling.unregister_visual(self, _cull_cell)
	_magnet_target = null

func set_magnet_target(target: Node3D) -> void:
	_magnet_target = target

func _physics_process(delta: float) -> void:
	if pool_handle == null or not pool_handle.is_pool_active() or _magnet_target == null:
		return
	global_position = global_position.lerp(_magnet_target.global_position + Vector3(0.0, 0.8, 0.0), 10.0 * delta)
	if global_position.distance_to(_magnet_target.global_position) < 0.9:
		var audio: AudioPool = GameEngine.get_subsystem(AudioPool) as AudioPool
		if audio != null:
			audio.play_2d_fast(&"sfx_loot_pickup")
		pool_handle.request_return_to_pool()
```

```gdscript
# res://source/gameplay/combat/actor_pool.gd
class_name ActorPool
extends SubsystemContract

const MAX_ACTORS: int = 25
const MAX_LOOT: int = 35

var _actors: Array[CombatActor] = []
var _loot: Array[LootDrop] = []

func initialize_pool(actor_scene: PackedScene, loot_scene: PackedScene) -> void:
	if actor_scene != null and _actors.is_empty():
		for _i: int in range(MAX_ACTORS):
			var a: CombatActor = actor_scene.instantiate() as CombatActor
			if a != null:
				if a.pool_handle == null:
					a.pool_handle = PoolableContract.find_in(a)
				if a.pool_handle == null:
					var h: PoolableContract = PoolableContract.new()
					h.name = &"PoolableContract"
					a.add_child(h)
					a.pool_handle = h
				add_child(a)
				a.pool_handle.pool_return_requested.connect(_on_item_returned)
				a.pool_handle.on_pool_release()
				_actors.append(a)

	if loot_scene != null and _loot.is_empty():
		for _j: int in range(MAX_LOOT):
			var l: LootDrop = loot_scene.instantiate() as LootDrop
			if l != null:
				if l.pool_handle == null:
					l.pool_handle = PoolableContract.find_in(l)
				if l.pool_handle == null:
					var lh: PoolableContract = PoolableContract.new()
					lh.name = &"PoolableContract"
					l.add_child(lh)
					l.pool_handle = lh
				add_child(l)
				l.pool_handle.pool_return_requested.connect(_on_item_returned)
				l.pool_handle.on_pool_release()
				_loot.append(l)

func spawn_actor(world_pos: Vector3, context: Dictionary) -> CombatActor:
	for a: CombatActor in _actors:
		if a.pool_handle != null and not a.pool_handle.is_pool_active():
			a.global_position = world_pos
			a.pool_handle.on_pool_acquire(context)
			return a
	return null

func spawn_loot(item_id: StringName, world_pos: Vector3) -> LootDrop:
	for l: LootDrop in _loot:
		if l.pool_handle != null and not l.pool_handle.is_pool_active():
			l.global_position = world_pos
			l.pool_handle.on_pool_acquire({"item_id": item_id})
			return l
	return null

func release_all_actors() -> void:
	for a: CombatActor in _actors:
		if a.pool_handle != null and a.pool_handle.is_pool_active():
			a.pool_handle.on_pool_release()
	for l: LootDrop in _loot:
		if l.pool_handle != null and l.pool_handle.is_pool_active():
			l.pool_handle.on_pool_release()

func _on_item_returned(handle: PoolableContract) -> void:
	handle.on_pool_release()
```


================================================================================
# Gameplay 09: Unified Companion System, Rubber-Banding & Bloodline Ascension

**Document ID:** `GDD-09`  
**Module Paths:** `res://source/gameplay/companions/companion_actor.gd`, `companion_pool.gd`, `bloodline_trait.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-06`, `GDD-05`

---

## 1. Phân Tầng Tiến Hóa (`CompanionActor` + `CompanionPool`)

1. **Bậc 1 — Thú Cưng (`TIER_PET`):** Đi theo cạnh nhân vật, không có AI tấn công, cộng hào quang thụ động và hút `LootDrop` trong `10.0m` khi ở `MODE_SUPPORT`.
2. **Bậc 2 — Linh Sủng (`TIER_SPIRIT_BEAST`):** Đột phá qua `BloodlineTrait`, mở khóa AI hỗ trợ chiến đấu và gắn `FlightAbility` nếu `"can_fly": true`.
3. **Rubber-Banding Steering (Cấm `NavigationAgent3D`):** Nội suy mượt về `CompanionFollowAnchor`; vượt `12.0m` phát VFX và dịch chuyển ngay về cạnh Player.

---

## 2. Mã Nguồn Production Đầy Đủ

### 2.1. `res://source/gameplay/companions/companion_actor.gd`
```gdscript
# res://source/gameplay/companions/companion_actor.gd
class_name CompanionActor
extends Node3D

enum Mode { COMBAT, SUPPORT, STOWED }

const WARP_DISTANCE_METERS: float = 12.0
const FOLLOW_LERP_SPEED: float = 6.5

@export var pool_handle: PoolableContract

var companion_id: StringName = &""
var current_mode: Mode = Mode.SUPPORT
var follow_anchor: Node3D = null
var _cull_cell: Vector2i = Vector2i.ZERO

func _ready() -> void:
	if pool_handle == null:
		pool_handle = PoolableContract.find_in(self)
	if pool_handle != null:
		pool_handle.pool_acquired.connect(_on_pool_acquired)
		pool_handle.pool_released.connect(_on_pool_released)

func _on_pool_acquired(spawn_context: Dictionary) -> void:
	companion_id = StringName(str(spawn_context.get("companion_id", "pet_fox")))
	follow_anchor = spawn_context.get("anchor", null) as Node3D
	current_mode = Mode.SUPPORT
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		_cull_cell = culling.register_visual(self, global_position, false)

func _on_pool_released() -> void:
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		culling.unregister_visual(self, _cull_cell)
	follow_anchor = null

func set_mode(new_mode: Mode) -> void:
	current_mode = new_mode
	var active: bool = pool_handle != null and pool_handle.is_pool_active()
	visible = (new_mode != Mode.STOWED) and active

func _physics_process(delta: float) -> void:
	if pool_handle == null or not pool_handle.is_pool_active() or current_mode == Mode.STOWED or follow_anchor == null:
		return

	var target_pos: Vector3 = follow_anchor.global_position
	var dist: float = global_position.distance_to(target_pos)
	if dist > WARP_DISTANCE_METERS:
		var vfx: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
		if vfx != null:
			vfx.spawn_vfx(&"vfx_companion_warp", global_position)
		global_position = target_pos
		return

	global_position = global_position.lerp(target_pos, FOLLOW_LERP_SPEED * delta)
	var look_dir: Vector3 = target_pos - global_position
	look_dir.y = 0.0
	if look_dir.length_squared() > 0.01:
		rotation.y = lerp_angle(rotation.y, atan2(-look_dir.x, -look_dir.z), 8.0 * delta)
```

### 2.2. `res://source/gameplay/companions/companion_pool.gd`
```gdscript
# res://source/gameplay/companions/companion_pool.gd
class_name CompanionPool
extends SubsystemContract

const MAX_COMPANION_INSTANCES: int = 6

var _pool: Array[CompanionActor] = []

func initialize_pool(companion_scene: PackedScene) -> void:
	if companion_scene == null or not _pool.is_empty():
		return
	for _i: int in range(MAX_COMPANION_INSTANCES):
		var inst: CompanionActor = companion_scene.instantiate() as CompanionActor
		if inst != null:
			if inst.pool_handle == null:
				inst.pool_handle = PoolableContract.find_in(inst)
			if inst.pool_handle == null:
				var h: PoolableContract = PoolableContract.new()
				h.name = &"PoolableContract"
				inst.add_child(h)
				inst.pool_handle = h
			add_child(inst)
			inst.pool_handle.pool_return_requested.connect(_on_returned)
			inst.pool_handle.on_pool_release()
			_pool.append(inst)

func acquire_companion(companion_id: StringName, anchor: Node3D) -> CompanionActor:
	for inst: CompanionActor in _pool:
		if inst.pool_handle != null and not inst.pool_handle.is_pool_active():
			if anchor != null:
				inst.global_position = anchor.global_position
			inst.pool_handle.on_pool_acquire({"companion_id": companion_id, "anchor": anchor})
			return inst
	return null

func release_all_companions() -> void:
	for inst: CompanionActor in _pool:
		if inst.pool_handle != null and inst.pool_handle.is_pool_active():
			inst.pool_handle.on_pool_release()

func _on_returned(handle: PoolableContract) -> void:
	handle.on_pool_release()
```

### 2.3. `res://source/gameplay/companions/bloodline_trait.gd`
```gdscript
# res://source/gameplay/companions/bloodline_trait.gd
class_name BloodlineTrait
extends SaveableContract

const MAX_NODES_PER_TIER: int = 10
const TIER_NAMES: Array[String] = ["Phàm Thú", "Linh Thú", "Thánh Thú", "Thần Thú"]

var entity_id: StringName = &""
var unlocked_nodes: int = 0
var ascension_tier: int = 0 # 0..3

func get_save_key() -> String:
	return "bloodline_" + String(entity_id)

func serialize_state() -> Dictionary:
	return {
		"schema_version": 1,
		"entity_id": String(entity_id),
		"nodes": unlocked_nodes,
		"tier": ascension_tier
	}

func _apply_migrated_state(data: Dictionary) -> void:
	entity_id = StringName(str(data.get("entity_id", "")))
	unlocked_nodes = clampi(int(data.get("nodes", 0)), 0, MAX_NODES_PER_TIER)
	ascension_tier = clampi(int(data.get("tier", 0)), 0, TIER_NAMES.size() - 1)

func unlock_next_node() -> bool:
	if unlocked_nodes >= MAX_NODES_PER_TIER:
		return false
	unlocked_nodes += 1
	return true

func try_ascend() -> bool:
	if unlocked_nodes < MAX_NODES_PER_TIER or ascension_tier >= TIER_NAMES.size() - 1:
		return false
	ascension_tier += 1
	unlocked_nodes = 0
	return true

func get_bonus_multipliers() -> Dictionary[StringName, float]:
	var total_steps: int = ascension_tier * MAX_NODES_PER_TIER + unlocked_nodes
	var bonuses: Dictionary[StringName, float] = {}
	bonuses[&"atk_pct"] = float(total_steps) * 0.025
	bonuses[&"crit_rate"] = float(total_steps) * 0.005
	bonuses[&"elem_dmg_pct"] = float(ascension_tier) * 0.12
	return bonuses
```


================================================================================
# Gameplay 10: Player Progression, 8-Slot Equipment & Encrypted Save State (`PlayerModel`)

**Document ID:** `GDD-10`  
**Module Path:** `res://source/gameplay/progression/player_model.gd`  
**Dependencies:** `STD-04`, `ENG-07`, `ENG-08`, `GDD-01`, `GDD-09`

---

## 1. Cấu Trúc 8 Ô Trang Bị & Bảng Chỉ Số Tổng Hợp

`PlayerModel` kế thừa `SaveableContract` (`CURRENT_SCHEMA_VERSION`, `migrate_save_data()`) và lưu trữ vào `SaveSubsystem` (tự động nén ZSTD + mã hóa AES-256 + HMAC-SHA256):

* **8 Ô Trang Bị Chuẩn + 1 Ô Phương Tiện Bay:**
  `MAIN_WEAPON`, `SUB_WEAPON`, `HELMET`, `ARMOR`, `GLOVES`, `BOOTS`, `ACCESSORY_1`, `ACCESSORY_2`, `MOUNT_SLOT`.
* **Tính Lại Chỉ Số (`recalculate_stats()`):** Chỉ thực thi khi mặc/tháo trang bị, lên cấp hoặc nâng `BloodlineTrait` (tuyệt đối không tính lại mỗi frame). Tổng hợp `MaxHP`, `MaxStamina`, `ATK`, `DEF`, `CritRate`, `CritMult`, `MoveSpeed`.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/progression/player_model.gd
class_name PlayerModel
extends SaveableContract

const SCHEMA_VERSION: int = 2
const EQUIPMENT_SLOTS: Array[StringName] = [
	&"MAIN_WEAPON", &"SUB_WEAPON", &"HELMET", &"ARMOR",
	&"GLOVES", &"BOOTS", &"ACCESSORY_1", &"ACCESSORY_2", &"MOUNT_SLOT"
]

var level: int = 1
var exp_points: int = 0
var gold: int = 0
var equipped_items: Dictionary[StringName, StringName] = {}
var inventory_counts: Dictionary[StringName, int] = {}
var active_companion_id: StringName = &""
var computed_stats: Dictionary[StringName, float] = {}

func get_save_key() -> String:
	return "player_profile_v2"

func serialize_state() -> Dictionary:
	return {
		"schema_version": SCHEMA_VERSION,
		"level": level,
		"exp": exp_points,
		"gold": gold,
		"equipped": equipped_items.duplicate(),
		"inventory": inventory_counts.duplicate(),
		"companion": String(active_companion_id)
	}

func migrate_save_data(data: Dictionary, from_version: int) -> Dictionary:
	var out: Dictionary = data.duplicate(true)
	if from_version < 2:
		if not out.has("companion"):
			out["companion"] = ""
		out["schema_version"] = SCHEMA_VERSION
	return out

func _apply_migrated_state(data: Dictionary) -> void:
	level = maxi(1, int(data.get("level", 1)))
	exp_points = maxi(0, int(data.get("exp", 0)))
	gold = maxi(0, int(data.get("gold", 0)))
	active_companion_id = StringName(str(data.get("companion", "")))

	equipped_items.clear()
	var raw_eq: Variant = data.get("equipped", {})
	if raw_eq is Dictionary:
		for k: Variant in raw_eq.keys():
			equipped_items[StringName(str(k))] = StringName(str(raw_eq[k]))

	inventory_counts.clear()
	var raw_inv: Variant = data.get("inventory", {})
	if raw_inv is Dictionary:
		for k: Variant in raw_inv.keys():
			inventory_counts[StringName(str(k))] = maxi(0, int(raw_inv[k]))

	recalculate_stats()

func recalculate_stats() -> void:
	var max_hp: float = 200.0 + float(level - 1) * 28.0
	var max_stamina: float = 100.0
	var atk: float = 24.0 + float(level - 1) * 4.0
	var def: float = 10.0 + float(level - 1) * 2.0
	var crit_rate: float = 0.08
	var crit_mult: float = 1.50
	var move_speed: float = 1.0

	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog != null:
		for slot: StringName in equipped_items.keys():
			var item_id: StringName = equipped_items[slot]
			var item_data: Dictionary = catalog.get_record(&"items", item_id)
			max_hp += float(item_data.get("hp", 0.0))
			max_stamina += float(item_data.get("stamina", 0.0))
			atk += float(item_data.get("atk", 0.0))
			def += float(item_data.get("def", 0.0))
			crit_rate += float(item_data.get("crit_rate", 0.0))
			crit_mult += float(item_data.get("crit_mult", 0.0))
			move_speed += float(item_data.get("move_speed_bonus", 0.0))

	computed_stats.clear()
	computed_stats[&"max_hp"] = max_hp
	computed_stats[&"max_stamina"] = max_stamina
	computed_stats[&"atk"] = atk
	computed_stats[&"def"] = def
	computed_stats[&"crit_rate"] = clampf(crit_rate, 0.0, 1.0)
	computed_stats[&"crit_mult"] = crit_mult
	computed_stats[&"move_speed"] = move_speed
```


================================================================================
# Gameplay 11: ActionCamera, Mobile HUD, TouchPad & Floating UI Pool

**Document ID:** `GDD-11`  
**Module Paths:** `res://source/gameplay/actors/action_camera.gd`, `res://source/gameplay/ui/combat_hud.gd`, `touch_pad.gd`, `floating_ui_pool.gd`, `emote_wheel.gd`  
**Dependencies:** `STD-03`, `ENG-02`, `ENG-04`, `ENG-06`

---

## 1. `ActionCamera` (`res://source/gameplay/actors/action_camera.gd`)

* Dùng `SpringArm3D` lọc theo Layer `8` (`CameraOccluder = 1 << 7`) để tránh xuyên tường.
* Tự động mở rộng FOV (`62.0 -> 75.0`) khi `FlightAbility.is_flying == true` và hỗ trợ `combat_camera_assist_speed`.

```gdscript
# res://source/gameplay/actors/action_camera.gd
class_name ActionCamera
extends Node3D

@export var target_node: Node3D
@export var spring_arm: SpringArm3D
@export var camera: Camera3D
@export var base_fov: float = 62.0
@export var flight_fov: float = 75.0

var _yaw: float = 0.0
var _pitch: float = -0.35

func _ready() -> void:
	if spring_arm != null:
		spring_arm.collision_mask = 1 << 7 # Layer 8: CameraOccluder

func apply_look_delta(delta_px: Vector2) -> void:
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var sens: float = (cfg.camera_sensitivity if cfg != null else 1.0) * 0.004
	_yaw -= delta_px.x * sens
	_pitch = clampf(_pitch - delta_px.y * sens, -1.1, 0.65)

func set_flight_fov(is_flying: bool) -> void:
	if camera == null:
		return
	var tw: Tween = create_tween()
	tw.tween_property(camera, "fov", flight_fov if is_flying else base_fov, 0.35)

func get_camera_yaw() -> float:
	return _yaw

func _physics_process(delta: float) -> void:
	if target_node == null:
		return
	global_position = global_position.lerp(target_node.global_position + Vector3(0.0, 1.5, 0.0), 14.0 * delta)
	rotation.y = _yaw
	if spring_arm != null:
		spring_arm.rotation.x = _pitch
```

---

## 2. `TouchPad` & Directional Auto Lock-on (`res://source/gameplay/ui/touch_pad.gd`)

```gdscript
# res://source/gameplay/ui/touch_pad.gd
class_name TouchPad
extends Control

signal action_pressed(action_id: StringName)
signal look_dragged(delta: Vector2)

const MAX_JOYSTICK_RADIUS: float = 72.0

var move_vector: Vector2 = Vector2.ZERO
var is_sprint_locked: bool = false
var _joy_touch_idx: int = -1
var _cam_touch_idx: int = -1
var _joy_origin: Vector2 = Vector2.ZERO
var _sprint_hold_sec: float = 0.0

func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		var t: InputEventScreenTouch = event as InputEventScreenTouch
		var half_w: float = get_viewport_rect().size.x * 0.5
		if t.pressed:
			if t.position.x < half_w and _joy_touch_idx == -1:
				_joy_touch_idx = t.index
				_joy_origin = t.position
			elif t.position.x >= half_w and _cam_touch_idx == -1:
				_cam_touch_idx = t.index
		else:
			if t.index == _joy_touch_idx:
				_joy_touch_idx = -1
				move_vector = Vector2.ZERO
				is_sprint_locked = false
				_sprint_hold_sec = 0.0
			elif t.index == _cam_touch_idx:
				_cam_touch_idx = -1
	elif event is InputEventScreenDrag:
		var d: InputEventScreenDrag = event as InputEventScreenDrag
		if d.index == _joy_touch_idx:
			var offset: Vector2 = (d.position - _joy_origin).limit_length(MAX_JOYSTICK_RADIUS)
			move_vector = offset / MAX_JOYSTICK_RADIUS
		elif d.index == _cam_touch_idx:
			look_dragged.emit(d.relative)

func _process(delta: float) -> void:
	if _joy_touch_idx != -1 and move_vector.y < -0.92:
		_sprint_hold_sec += delta
		if _sprint_hold_sec >= 1.0:
			is_sprint_locked = true
	else:
		_sprint_hold_sec = 0.0

static func score_lock_on_candidate(joy_dir_3d: Vector3, to_enemy: Vector3, max_range: float) -> float:
	var dist: float = to_enemy.length()
	if dist <= 0.001 or dist > max_range:
		return -1.0
	var dir_norm: Vector3 = to_enemy / dist
	return (joy_dir_3d.dot(dir_norm) * 0.7) + ((1.0 - (dist / max_range)) * 0.3)
```

---

## 3. `FloatingUiPool` (`res://source/gameplay/ui/floating_ui_pool.gd`), `CombatHud` & `EmoteWheel`

```gdscript
# res://source/gameplay/ui/floating_ui_pool.gd
class_name FloatingUiPool
extends SubsystemContract

const MAX_DAMAGE_LABELS: int = 35
const MAX_HP_BARS: int = 20
const MAX_SPEECH_BUBBLES: int = 8

var _dmg_labels: Array[Label] = []
var _dmg_tweens: Array[Tween] = []
var _dmg_cursor: int = 0
var _speech_labels: Array[Label] = []
var _speech_tweens: Array[Tween] = []
var _speech_cursor: int = 0

func on_subsystem_init() -> void:
	for _i: int in range(MAX_DAMAGE_LABELS):
		var lbl: Label = Label.new()
		lbl.visible = false
		add_child(lbl)
		_dmg_labels.append(lbl)
		_dmg_tweens.append(null)
	for _j: int in range(MAX_SPEECH_BUBBLES):
		var sb: Label = Label.new()
		sb.visible = false
		add_child(sb)
		_speech_labels.append(sb)
		_speech_tweens.append(null)

func on_subsystem_ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.damage_number_requested.connect(_spawn_damage_number)
		sig.speech_bubble_requested.connect(_spawn_speech_bubble)

func _spawn_damage_number(world_pos: Vector3, amount: int, is_crit: bool, _tag_key: StringName) -> void:
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam == null or cam.is_position_behind(world_pos):
		return
	var slot: int = _dmg_cursor
	_dmg_cursor = (_dmg_cursor + 1) % MAX_DAMAGE_LABELS
	var prev_tw: Tween = _dmg_tweens[slot]
	if prev_tw != null and prev_tw.is_valid():
		prev_tw.kill()

	var lbl: Label = _dmg_labels[slot]
	lbl.text = str(amount) + ("!" if is_crit else "")
	lbl.modulate = Color(1.0, 0.82, 0.2, 1.0) if is_crit else Color.WHITE
	lbl.position = cam.unproject_position(world_pos)
	lbl.visible = true

	var tw: Tween = create_tween()
	tw.tween_property(lbl, "position:y", lbl.position.y - 42.0, 0.55)
	tw.parallel().tween_property(lbl, "modulate:a", 0.0, 0.55)
	tw.tween_callback(func() -> void: lbl.visible = false)
	_dmg_tweens[slot] = tw

func _spawn_speech_bubble(target_node: Node3D, text_key: StringName, duration_sec: float) -> void:
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam == null or target_node == null or cam.is_position_behind(target_node.global_position):
		return
	var slot: int = _speech_cursor
	_speech_cursor = (_speech_cursor + 1) % MAX_SPEECH_BUBBLES
	var prev_tw: Tween = _speech_tweens[slot]
	if prev_tw != null and prev_tw.is_valid():
		prev_tw.kill()

	var lbl: Label = _speech_labels[slot]
	lbl.text = tr(text_key)
	lbl.position = cam.unproject_position(target_node.global_position + Vector3(0.0, 2.3, 0.0))
	lbl.visible = true
	var tw: Tween = create_tween()
	tw.tween_interval(maxf(0.5, duration_sec))
	tw.tween_callback(func() -> void: lbl.visible = false)
	_speech_tweens[slot] = tw
```

```gdscript
# res://source/gameplay/ui/combat_hud.gd
class_name CombatHud
extends CanvasLayer

@export var safe_margin: MarginContainer
@export var hp_bar: ProgressBar
@export var stamina_bar: ProgressBar
@export var boss_bar_root: Control
@export var emote_wheel: EmoteWheel

func _ready() -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.ui_safe_area_updated.connect(_on_safe_area_updated)
		_on_safe_area_updated(DisplayServer.get_display_safe_area())

func _on_safe_area_updated(rect: Rect2i) -> void:
	if safe_margin == null:
		return
	var screen_size: Vector2 = Vector2(DisplayServer.window_get_size())
	var vp_size: Vector2 = get_viewport().get_visible_rect().size
	var scale_x: float = vp_size.x / maxf(1.0, screen_size.x)
	var scale_y: float = vp_size.y / maxf(1.0, screen_size.y)

	var left_px: int = int(roundf(float(rect.position.x) * scale_x))
	var top_px: int = int(roundf(float(rect.position.y) * scale_y))
	var right_px: int = int(roundf((screen_size.x - float(rect.end.x)) * scale_x))
	var bottom_px: int = int(roundf((screen_size.y - float(rect.end.y)) * scale_y))

	safe_margin.add_theme_constant_override("margin_left", maxi(16, left_px))
	safe_margin.add_theme_constant_override("margin_top", maxi(12, top_px))
	safe_margin.add_theme_constant_override("margin_right", maxi(16, right_px))
	safe_margin.add_theme_constant_override("margin_bottom", maxi(12, bottom_px))
```

```gdscript
# res://source/gameplay/ui/emote_wheel.gd
class_name EmoteWheel
extends Control

signal emote_selected(emote_id: StringName)

const EMOTE_IDS: Array[StringName] = [&"wave", &"cheer", &"bow", &"laugh", &"alert", &"sit"]

func open_wheel() -> void:
	visible = true

func close_wheel() -> void:
	visible = false

func select_by_index(idx: int) -> void:
	if idx >= 0 and idx < EMOTE_IDS.size():
		emote_selected.emit(EMOTE_IDS[idx])
	close_wheel()
```


================================================================================
# Gameplay 12: UI Views (`BootView`, `ShutdownView`, `InventoryView`, `SettingsView`, `LoreModal`, `ShaderPackModal`, `DebugProfilerHud`)

**Document ID:** `GDD-12`  
**Module Paths:** `res://source/gameplay/ui/boot_view.gd`, `shutdown_view.gd`, `inventory_view.gd`, `lore_modal.gd`, `settings_view.gd`, `shader_pack_modal.gd`, `debug_profiler_hud.gd`  
**Dependencies:** `ENG-03`, `ENG-04`, `ENG-12`, `ENG-13`, `GDD-02`, `GDD-10`

---

## 1. Cấu Trúc & Mã Nguồn Các Màn Hình Hệ Thống (`BootView`, `ShutdownView`, `DebugProfilerHud`)

### 1.1. `res://source/gameplay/ui/boot_view.gd` & `shutdown_view.gd`
```gdscript
# res://source/gameplay/ui/boot_view.gd
class_name BootView
extends CanvasLayer

@export var progress_bar: ProgressBar
@export var status_label: Label

func set_progress(percent: float, msg: String) -> void:
	if progress_bar != null:
		progress_bar.value = clampf(percent, 0.0, 100.0)
	if status_label != null:
		status_label.text = msg
```

```gdscript
# res://source/gameplay/ui/shutdown_view.gd
class_name ShutdownView
extends CanvasLayer

@export var progress_bar: ProgressBar
@export var status_label: Label

func _ready() -> void:
	visible = false
	process_mode = Node.PROCESS_MODE_ALWAYS
	var plat: PlatformSubsystem = GameEngine.get_subsystem(PlatformSubsystem) as PlatformSubsystem
	if plat != null:
		plat.shutdown_started.connect(_on_started)
		plat.shutdown_progress.connect(_on_progress)

func _on_started(msg: String) -> void:
	visible = true
	if status_label != null:
		status_label.text = msg

func _on_progress(percent: float, msg: String) -> void:
	if progress_bar != null:
		progress_bar.value = percent
	if status_label != null:
		status_label.text = msg
```

### 1.2. `res://source/gameplay/ui/debug_profiler_hud.gd`
```gdscript
# res://source/gameplay/ui/debug_profiler_hud.gd
class_name DebugProfilerHud
extends CanvasLayer

@export var telemetry_label: Label
var _accum: float = 0.0

func _ready() -> void:
	visible = OS.is_debug_build()

func _process(delta: float) -> void:
	if not visible or telemetry_label == null:
		return
	_accum += delta
	if _accum < 0.5:
		return
	_accum = 0.0
	var mem: MemorySubsystem = GameEngine.get_subsystem(MemorySubsystem) as MemorySubsystem
	var ram_mb: float = mem.get_static_memory_mb() if mem != null else 0.0
	var draw_calls: int = RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME)
	telemetry_label.text = "FPS: %d | RAM: %.1f MB | DrawCalls: %d" % [int(Engine.get_frames_per_second()), ram_mb, draw_calls]
```

---

## 2. Balo 3-Tab (`InventoryView`), `LoreModal`, `SettingsView` & `ShaderPackModal`

```gdscript
# res://source/gameplay/ui/lore_modal.gd
class_name LoreModal
extends Control

@export var title_label: Label
@export var rich_body: RichTextLabel

func open_entry(category: String, entry_id: StringName, display_title: String) -> void:
	var locale: LocaleSubsystem = GameEngine.get_subsystem(LocaleSubsystem) as LocaleSubsystem
	if title_label != null:
		title_label.text = display_title
	if rich_body != null and locale != null:
		rich_body.text = locale.load_lore_bbcode(category, entry_id)
	visible = true

func close_modal() -> void:
	if rich_body != null:
		rich_body.text = ""
	visible = false
```

```gdscript
# res://source/gameplay/ui/inventory_view.gd
class_name InventoryView
extends Control

@export var tab_container: TabContainer
@export var stats_label: Label
@export var lore_modal: LoreModal

func refresh_from_model(model: PlayerModel) -> void:
	if model == null or stats_label == null:
		return
	var s: Dictionary = model.computed_stats
	stats_label.text = "HP: %d | ATK: %d | DEF: %d | CRIT: %d%%" % [
		int(s.get(&"max_hp", 0.0)),
		int(s.get(&"atk", 0.0)),
		int(s.get(&"def", 0.0)),
		int(roundf(float(s.get(&"crit_rate", 0.0)) * 100.0))
	]
```

```gdscript
# res://source/gameplay/ui/settings_view.gd
class_name SettingsView
extends Control

func apply_graphics_preset(preset_id: int) -> void:
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	if cfg == null:
		return
	cfg.quality_preset = clampi(preset_id, 0, 3)
	match cfg.quality_preset:
		0:
			cfg.render_scale = 0.70
			cfg.anti_aliasing = 0
			cfg.shadow_quality = 0
			cfg.vfx_quality = 1
		1:
			cfg.render_scale = 0.85
			cfg.anti_aliasing = 0
			cfg.shadow_quality = 1
			cfg.vfx_quality = 2
		2:
			cfg.render_scale = 0.95
			cfg.anti_aliasing = 0
			cfg.shadow_quality = 2
			cfg.vfx_quality = 2
		3:
			cfg.render_scale = 1.00
			cfg.anti_aliasing = 1 # MSAA 2x an toàn vì render_scale == 1.0
			cfg.shadow_quality = 3
			cfg.vfx_quality = 3
	cfg.apply_all_settings()
	cfg.save_preferences()

func trigger_save_and_exit() -> void:
	var plat: PlatformSubsystem = GameEngine.get_subsystem(PlatformSubsystem) as PlatformSubsystem
	if plat != null:
		plat.request_graceful_shutdown()
```

```gdscript
# res://source/gameplay/ui/shader_pack_modal.gd
class_name ShaderPackModal
extends Control

@export var pack_list: ItemList
@export var info_label: Label
@export var apply_button: Button

var _scanned_packs: Array[Dictionary] = []
var _selected_idx: int = -1

func _ready() -> void:
	if pack_list != null:
		pack_list.item_selected.connect(_on_pack_selected)
	if apply_button != null:
		apply_button.pressed.connect(_on_apply_pressed)

func open_modal() -> void:
	visible = true
	refresh_packs()

func refresh_packs() -> void:
	var sys: ShaderPackSubsystem = GameEngine.get_subsystem(ShaderPackSubsystem) as ShaderPackSubsystem
	if sys == null or pack_list == null:
		return
	pack_list.clear()
	_selected_idx = -1
	_scanned_packs = sys.scan_available_packs()
	for idx: int in range(_scanned_packs.size()):
		var p: Dictionary = _scanned_packs[idx]
		var valid: bool = bool(p.get("valid", false))
		var label_text: String = str(p.get("name", p.get("file_name", "Pack")))
		if not valid:
			label_text = "[!] " + label_text
		pack_list.add_item(label_text)
		if not valid:
			pack_list.set_item_custom_fg_color(idx, Color(0.95, 0.35, 0.35))

func _on_pack_selected(index: int) -> void:
	_selected_idx = index
	if info_label == null or index < 0 or index >= _scanned_packs.size():
		return
	var p: Dictionary = _scanned_packs[index]
	if bool(p.get("valid", false)):
		info_label.text = "%s - v%s (%s)" % [str(p.get("name", "")), str(p.get("version", "1.0")), str(p.get("author", "Unknown"))]
	else:
		info_label.text = "Không hợp lệ: " + str(p.get("error", "Unknown error"))

func _on_apply_pressed() -> void:
	if _selected_idx < 0 or _selected_idx >= _scanned_packs.size():
		return
	var sys: ShaderPackSubsystem = GameEngine.get_subsystem(ShaderPackSubsystem) as ShaderPackSubsystem
	if sys != null:
		var ok: bool = sys.apply_pack(str(_scanned_packs[_selected_idx].get("file_name", "")))
		if info_label != null:
			info_label.text = "Đã kích hoạt Shader Pack!" if ok else "Gói không tương thích GL_Compatibility, giữ nguyên mặc định."
```


================================================================================
# Standards 01: Godot v4.8-Stable `gl_compatibility` Configuration & Compiler Rules

**Document ID:** `STD-01`  
**Engine:** Godot Engine v4.8-Stable (GDScript 2.0)  
**Renderer:** `gl_compatibility` (OpenGL ES 3.0 / ANGLE)  
**Dependencies:** `PLAN-00`

---

## 1. Cấu Hình `res://project.godot` Chuẩn Production Mobile (`gl_compatibility`)

Tệp `project.godot` khóa cứng phương thức kết xuất **`gl_compatibility`** cho cả Desktop preview lẫn Mobile export, tắt hoàn toàn Vulkan (`mobile`) và `forward_plus`. Đồng thời cấu hình sẵn 8 lớp va chạm vật lý, nội suy vật lý 60Hz và `shader_globals`.

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.8", "GL Compatibility", "Mobile")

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
renderer/rendering_method="gl_compatibility"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
textures/default_filters/anisotropic_filtering_level=1
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
anti_aliasing/quality/screen_space_aa=0
occlusion_culling/use_occlusion_culling=true
shadows/directional_shadow/size=1024
shadows/directional_shadow/soft_shadow_filter_quality=0
lights_and_shadows/positional_shadow/atlas_size=1024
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

## 2. Giới Hạn Phần Cứng Bắt Buộc Của `gl_compatibility` (GLES3 / ANGLE)

Để không phát sinh lỗi đen màn hình, vỡ shader hoặc sụt FPS trên GPU Mali/Adreno/Apple:

1. **Giới hạn Sampler & Uniform:** Mỗi `.gdshader` chỉ dùng tối đa **6–8 `sampler2D`** (trần GLES3 là 16 textures gồm cả shadow map). Gom các map phụ (`Roughness`, `Metallic`, `AO`) vào 1 ảnh kênh RGB (`ORM Texture`) để tiết kiệm 2 texture slot và 66% VRAM.
2. **Cấm Compute Shader & `RenderingDevice`:** `gl_compatibility` không có Vulkan `RenderingDevice`. Mọi hiệu ứng hạt dùng `GPUParticles3D` (chế độ Transform Feedback của GLES3) hoặc `CPUParticles3D` gọn nhẹ cho mobile siêu yếu.
3. **Chính sách `DEPTH_TEXTURE` & `SCREEN_TEXTURE`:**
   * Trên OpenGL ES 3.0, đọc `DEPTH_TEXTURE` ép GPU sao chép depth buffer gây tốn băng thông trên Tile-Based Renderer (Mali/Adreno). Chỉ bật `use_depth_foam` ở mức đồ họa Cao (`Preset >= HD`), mặc định dùng **Vertex Color Alpha / Height Fade** với chi phí bằng `0`.
   * Khi dùng `DEPTH_TEXTURE`, bắt buộc chuẩn hóa NDC theo `#if CURRENT_RENDERER == RENDERER_COMPATIBILITY` (`raw_depth * 2.0 - 1.0`).
4. **Shadow Atlas Tối Ưu:** Giữ `directional_shadow/size = 1024` (Balanced) hoặc `2048` (HD), dùng `soft_shadow_filter_quality = 0` (Hard/2-tap PCF) để tránh stall fragment shader.
5. **Tắt Glow/SSR/SSAO/SSIL Mặc Định:** Trong `gl_compatibility`, hiệu ứng hậu kỳ đa pass (multi-pass post-processing) tiêu tốn fill-rate rất nặng. Sử dụng ánh sáng Toon Rim + Baked Lightmap + Vertex AO để đạt hình ảnh sắc nét mà vẫn giữ 60–120 FPS.

---

## 3. 10 Luật Thép Biên Dịch Godot v4.8-Stable (0 Errors & 0 Warnings)

1. **Duy Nhất 1 Autoload Không `class_name`:** Chỉ `GameEngine` nằm trong `[autoload]` của `project.godot`. Tệp `game_engine.gd` tuyệt đối không khai báo `class_name GameEngine` (tránh lỗi *Class hides a global script class*).
2. **100% Pure Offline Singleplayer Mobile:** Cấm `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer`, RPC hoặc cấu hình export PC/Console.
3. **Zero-Runtime-Allocation:** Cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, `.queue_free()` bên trong `_process()`, `_physics_process()`, hệ thống chiến đấu, AI, nhặt đồ.
4. **100% Static Typing:** Mọi biến, tham số, hàm trả về và Collection (`Array[T]`, `Dictionary[K, V]`) phải khai báo kiểu tường minh.
5. **`StringName` Cho Mọi ID Tra Cứu:** Toàn bộ ID kỹ năng, vật phẩm, loài, VFX, SFX dùng `StringName` (`&"atk_01"`) để so sánh con trỏ `O(1)`.
6. **Chống Lỗi Chia Nguyên (`INTEGER_DIVISION`):** Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tỷ lệ.
7. **Crypto & Hashing Chuẩn Godot 4.8 C++:** Dùng `AESContext`, `HMACContext`, `HashingContext`, `Crypto` của C++; cấm tự viết mã hóa bằng GDScript hoặc gọi `.md5_text()` trực tiếp lên `PackedByteArray`.
8. **An Toàn `Vector3` & `Basis.looking_at()`:** Kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at()`.
9. **Chống Trùng Tên Thuộc Tính Node:** Cấm đặt biến cục bộ tên `name`, `position`, `rotation`, `scale`, `visible`, `owner`, `process`, `ready` trong lớp kế thừa `Node`.
10. **Scaling 3D Chuẩn GLES3:** Thanh trượt Render Scale chỉ dùng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode = 0`); cấm cấu hình `FSR2` / `MetalFX` (không hỗ trợ trên `gl_compatibility`).


================================================================================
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


================================================================================
# Standards 03: Mandatory Godot C++ Low-Level Server Laws

**Document ID:** `STD-03`  
**Engine:** Godot Engine v4.8-Stable (`gl_compatibility`)  
**Dependencies:** `PLAN-00`, `STD-01`, `STD-02`

---

## 1. Nguyên Tắc Tối Thượng: Không Bao Giờ Tự Dựng Lại Những Gì C++ Đã Có

Mọi vòng lặp chạy trong GDScript đều chịu chi phí thông dịch/VM cao hơn C++ từ `10x–40x` và tạo áp lực lớn lên CPU di động. Trước khi viết bất kỳ hệ thống nào, bắt buộc đối chiếu bảng ánh xạ **C++ Server First** bên dưới:

| Tác Vụ | Cách Làm Sai (Cấm) | Bắt Buộc Dùng Godot C++ Server / API Lõi | Lợi Ích Hiệu Năng & Bộ Nhớ |
| :--- | :--- | :--- | :--- |
| **Hiển thị hàng trăm đạn/lá/vật phẩm** | Spawn hàng trăm `MeshInstance3D` / `Node3D` | **`RenderingServer.instance_create2()`**, **`MultiMesh`** (`multimesh_instance_set_transform()`), **`GeometryInstance3D.visibility_range_begin/end`** | Giảm 95% Node Tree overhead, gom về 1 Draw Call trên `gl_compatibility` |
| **Hiệu ứng hạt** | Mảng `Sprite3D` cập nhật vị trí trong `_process()` | **`GPUParticles3D`** (Transform Feedback trên GLES3) hoặc **`CPUParticles3D`** cho chip yếu | Giải phóng hoàn toàn Main Thread GDScript |
| **Kiểm tra Hitbox / Raycast / Lock-on / Hút Loot** | Spawn/free `Area3D` hoặc `RayCast3D` mỗi lần chém | **`PhysicsServer3D.space_get_direct_state()`** (`intersect_shape()`, `intersect_ray()`) với `Shape3D` cấp phát sẵn + Bitmask Layers 1–8 | Zero allocation, 0 Node vào SceneTree, lọc bitmask ở tầng C++ |
| **Đạn đạo số lượng lớn** | Dùng `CharacterBody3D` / `Area3D` SceneTree cho từng viên đạn | **`PhysicsServer3D.area_create()`** + `RenderingServer.instance_create2()` | Tiết kiệm >80% RAM/CPU cho hệ thống đạn dày đặc |
| **Tìm đường vượt vật cản (Boss/Quái)** | Tự viết A*, BFS, Dijkstra bằng GDScript | **`NavigationServer3D.map_get_path()`** giới hạn tần suất `2Hz–5Hz` | Thực thi C++ tối ưu hóa bộ nhớ đệm L1/L2 + Funnel smoothing |
| **Đi theo cho Thú cưng / Linh sủng** | Gắn `NavigationAgent3D` cho Companion | Rubber-Banding Steering (`lerp` về `FollowAnchor`) + Distance Warp | Loại bỏ chi phí cập nhật NavMesh liên tục mỗi frame |
| **Âm thanh, Bus & DSP** | Viết `_process()` chỉnh `volume_db` từng node để fade/lọc | **`AudioServer`** (`Master`, `BGM`, `SFX`, `Voice`, `UI`), `AudioEffectLowPassFilter`, **`AudioStreamPolyphonic`** | Trộn âm & DSP hoàn toàn trong luồng C++ Audio riêng biệt |
| **Đa ngôn ngữ chuỗi ngắn** | Tạo `Dictionary` khổng lồ bằng GDScript | **`TranslationServer`** nạp `.po` và gọi `tr()` | Tra cứu C++ hash table, chỉ nạp 1 ngôn ngữ vào RAM |
| **Nén ZSTD, Mã hóa AES, HMAC, SHA-256** | Tự viết AES/SHA/CRC bằng GDScript | **`Crypto`**, **`AESContext`**, **`HMACContext`**, **`HashingContext`**, `PackedByteArray.compress(COMPRESSION_ZSTD)` | Tận dụng thư viện mbedTLS C++ với tốc độ phần cứng native |
| **Tác vụ nền (Save Compaction / Giải nén)** | Nén/mã hóa đồng bộ trên Main Thread hoặc `Thread.new()` thủ công | **`WorkerThreadPool.add_task()`** | Tái sử dụng thread pool hệ thống, không khựng frame |
| **Chuyển vùng & Tải tài nguyên** | `ResourceLoader.load()` đồng bộ gây đứng màn hình | **`ResourceLoader.load_threaded_request()`** + **`load_threaded_get_status()`** | Streaming nền giữ UI mượt ở 60/90/120 FPS |
| **Hoạt ảnh & Chuyển tiếp** | Tự xoay xương `Skeleton3D` trong `_process()` | **`AnimationTree`** (C++ StateMachine / BlendSpace) & **`create_tween()`** (C++ `Tween`) | Đánh giá đường cong Bezier & blend pose ở tốc độ C++ |
| **Thông số màn hình & Cảm biến** | Hardcode độ phân giải hoặc margin tai thỏ | **`DisplayServer`** (`get_display_safe_area()`, `screen_get_refresh_rate()`) & **`Input`** (`get_gyroscope()`, `get_gravity()`) | Tương thích chính xác mọi màn hình Android/iOS |

---

## 2. Ma Trận Collision Layers & Masks Chuẩn C++ (Layers 1–8)

Tuyệt đối không dùng `if body.is_in_group("enemy")` sau khi va chạm; toàn bộ lọc đối tượng thực hiện qua bitmask ở tầng C++ `PhysicsServer3D`:

| Layer Bit | Bitmask Value | Tên Layer | Mục Đích & Quy Tắc Tương Tác |
| :--- | :--- | :--- | :--- |
| `1` | `1 << 0` (`1`) | `Terrain` | Địa hình tĩnh, vách đá, tường thành, sàn đứng |
| `2` | `1 << 1` (`2`) | `PlayerBody` | `CharacterBody3D` của Player (va chạm `Terrain` = `1`) |
| `3` | `1 << 2` (`4`) | `EnemyBody` | `CharacterBody3D` của Quái/Boss (va chạm `Terrain` + đẩy nhẹ nhau) |
| `4` | `1 << 3` (`8`) | `PlayerHurtbox` | Vùng nhận sát thương của Player (lọc bởi truy vấn quái) |
| `5` | `1 << 4` (`16`) | `EnemyHurtbox` | Vùng nhận sát thương của Quái/Boss (lọc bởi `CombatLoop`) |
| `6` | `1 << 5` (`32`) | `LootSensor` | Cảm biến hút vật phẩm rơi (chỉ tương tác Player/Companion) |
| `7` | `1 << 6` (`64`) | `Interactable` | NPC thoại, Cổng chuyển vùng, Rương kho báu |
| `8` | `1 << 7` (`128`) | `CameraOccluder` | Vật cản địa hình làm `ActionCamera` tự thu ngắn tay đòn |


================================================================================
# Standards 04: Abstract Communication Contracts (`res://source/engine/contracts/`)

**Document ID:** `STD-04`  
**Module Path:** `res://source/engine/contracts/`  
**Dependencies:** `PLAN-00`, `STD-01`, `STD-02`, `STD-03`

---

## 1. Mục Đích Kiến Trúc

Để tầng `res://source/engine/` tái sử dụng 100% cho bất kỳ dự án game Godot nào mà không có bất kỳ liên kết chéo (circular dependency) nào tới `res://source/gameplay/`, mọi tương tác giữa 2 tầng bắt buộc đi qua **5 Hợp Đồng Trừu Tượng (`*Contract`)**.

---

## 2. Mã Nguồn 5 Hợp Đồng Chuẩn Godot v4.8-Stable

### 2.1. `subsystem_contract.gd` — Vòng Đời 3 Pha Cho Mọi Dịch Vụ Lõi
```gdscript
# res://source/engine/contracts/subsystem_contract.gd
class_name SubsystemContract
extends Node

func on_subsystem_init() -> void:
	pass

func on_subsystem_ready() -> void:
	pass

func on_subsystem_shutdown() -> void:
	pass
```

### 2.2. `poolable_contract.gd` — Thành Phần Giao Diện Thực Thể Cấp Phát Tĩnh (Composition)
`PoolableContract` kế thừa `Node` và gắn làm node con của mọi thực thể cần tái sử dụng (`CharacterBody3D`, `GPUParticles3D`, `Node3D`) để không xung đột cây kế thừa của Godot 4.8.

```gdscript
# res://source/engine/contracts/poolable_contract.gd
class_name PoolableContract
extends Node

signal pool_acquired(spawn_context: Dictionary)
signal pool_released
signal pool_return_requested(handle: PoolableContract)

var _pool_active: bool = false

func get_host_3d() -> Node3D:
	return get_parent() as Node3D

func is_pool_active() -> bool:
	return _pool_active

func on_pool_acquire(spawn_context: Dictionary) -> void:
	_pool_active = true
	var host: Node3D = get_host_3d()
	if host != null:
		host.visible = true
		host.process_mode = Node.PROCESS_MODE_INHERIT
		if host is GPUParticles3D:
			(host as GPUParticles3D).restart()
			(host as GPUParticles3D).emitting = true
		elif host is CPUParticles3D:
			(host as CPUParticles3D).restart()
			(host as CPUParticles3D).emitting = true
	pool_acquired.emit(spawn_context)

func on_pool_release() -> void:
	_pool_active = false
	var host: Node3D = get_host_3d()
	if host != null:
		if host is GPUParticles3D:
			(host as GPUParticles3D).emitting = false
		elif host is CPUParticles3D:
			(host as CPUParticles3D).emitting = false
		host.visible = false
		host.process_mode = Node.PROCESS_MODE_DISABLED
	pool_released.emit()

func request_return_to_pool() -> void:
	if _pool_active:
		pool_return_requested.emit(self)

static func find_in(host: Node) -> PoolableContract:
	if host == null:
		return null
	for child: Node in host.get_children():
		if child is PoolableContract:
			return child as PoolableContract
	return null
```

### 2.3. `saveable_contract.gd` — Tuần Tự Hóa & Di Trú Phiên Bản Dữ Liệu
```gdscript
# res://source/engine/contracts/saveable_contract.gd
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

### 2.4. `cullable_contract.gd` — Phản Hồi Ẩn/Hiện Từ `SpatialCullingSubsystem`
```gdscript
# res://source/engine/contracts/cullable_contract.gd
class_name CullableContract
extends Node3D

func on_culling_visibility_changed(_is_visible: bool) -> void:
	pass
```

### 2.5. `encryptable_contract.gd` — Hợp Đồng Bảo Mật & Xóa Sạch Bộ Nhớ Nhạy Cảm
Mọi lớp lưu trữ hoặc bộ nhớ đệm chứa dữ liệu người dùng phải triển khai hợp đồng mã hóa qua `SecuritySubsystem` (sử dụng `AESContext` + `HMACContext` C++):

```gdscript
# res://source/engine/contracts/encryptable_contract.gd
class_name EncryptableContract
extends RefCounted

func get_encryption_domain() -> StringName:
	return &"default"

func seal_payload(plaintext: PackedByteArray) -> PackedByteArray:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return PackedByteArray()
	return sec.encrypt_and_sign(plaintext, get_encryption_domain())

func unseal_payload(sealed_blob: PackedByteArray) -> PackedByteArray:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return PackedByteArray()
	return sec.verify_and_decrypt(sealed_blob, get_encryption_domain())
```


================================================================================
# Standards 05: Complete JSON Data Schemas & Localization Templates

**Document ID:** `STD-05`  
**Module Path:** `res://data/schemas/`, `res://data/locales/`  
**Dependencies:** `STD-02`, `GDD-01`, `GDD-02`

---

## 1. Quy Định Kiểu Dữ Liệu Chung Cho 8 Tệp JSON (`res://data/schemas/`)

Mọi khóa gốc trong Object JSON phải là `snake_case` khớp `StringName`. Tuyệt đối không đặt khoảng trắng hoặc chữ hoa trong ID.

### 1.1. `items.json`
```json
{
  "item_sword_azure": {
    "slot": "MAIN_WEAPON",
    "rarity": 3,
    "stackable": false,
    "hp": 0.0,
    "stamina": 10.0,
    "atk": 42.0,
    "def": 0.0,
    "crit_rate": 0.06,
    "crit_mult": 0.15,
    "move_speed_bonus": 0.0,
    "mesh_path": "res://assets/items/sword_azure.glb",
    "lore_id": "sword_azure"
  },
  "item_gold_pouch": {
    "slot": "CONSUMABLE",
    "rarity": 1,
    "stackable": true,
    "gold_value": 25
  }
}
```

### 1.2. `skills.json` (Combat + Mobility Skills)
```json
{
  "atk_01": {
    "category": "MELEE",
    "next_combo_id": "atk_02",
    "startup_sec": 0.12,
    "active_sec": 0.10,
    "recovery_sec": 0.24,
    "damage_mult": 1.0,
    "stamina_cost": 0.0,
    "cooldown_sec": 0.0,
    "invulnerability_sec": 0.0,
    "vfx_id": "vfx_slash_01",
    "sfx_id": "sfx_swing_01",
    "apply_status_id": ""
  },
  "skill_dash": {
    "category": "MOBILITY",
    "next_combo_id": "",
    "startup_sec": 0.0,
    "active_sec": 0.22,
    "recovery_sec": 0.10,
    "dash_speed": 15.0,
    "stamina_cost": 18.0,
    "cooldown_sec": 1.2,
    "invulnerability_sec": 0.14,
    "vfx_id": "vfx_dash_dust",
    "sfx_id": "sfx_dash"
  }
}
```

### 1.3. `species.json`
```json
{
  "BEAST": { "domain": "TERRESTRIAL", "can_fly": false, "hover_offset": 0.0 },
  "HUMANOID": { "domain": "TERRESTRIAL", "can_fly": false, "hover_offset": 0.0 },
  "AVIAN": { "domain": "AERIAL", "can_fly": true, "preferred_altitude": 12.0 },
  "AQUATIC": { "domain": "AMPHIBIOUS", "can_fly": false, "swim_speed_mult": 1.15 },
  "WRAITH": { "domain": "ETHEREAL", "can_fly": false, "hover_offset": 0.8 }
}
```

### 1.4. `actors.json`
```json
{
  "mob_wolf": {
    "species": "BEAST",
    "is_boss": false,
    "max_hp": 140,
    "atk": 18.0,
    "def": 8.0,
    "detect_radius": 14.0,
    "leash_radius": 24.0,
    "loot_table": ["item_gold_pouch"]
  }
}
```

### 1.5. `mounts.json`
```json
{
  "mount_azure_sword": {
    "mount_type": "SWORD_MOUNT",
    "mount_scale": 1.45,
    "socket_name": "FootMountSocket",
    "base_speed": 18.0,
    "boost_mult": 1.85,
    "camera_fov": 68.0
  }
}
```

### 1.6. `companions.json`
```json
{
  "pet_fox": {
    "tier": "TIER_PET",
    "can_fly": false,
    "loot_magnet_radius": 10.0,
    "passive_atk_pct": 0.05
  },
  "beast_roc": {
    "tier": "TIER_SPIRIT_BEAST",
    "can_fly": true,
    "loot_magnet_radius": 10.0,
    "passive_atk_pct": 0.12
  }
}
```

### 1.7. `status_effects.json`
```json
{
  "status_stun": { "duration_sec": 2.0, "dot_damage_per_sec": 0, "vfx_id": "vfx_stun_stars" },
  "status_freeze": { "duration_sec": 2.5, "dot_damage_per_sec": 0, "vfx_id": "" },
  "status_burn": { "duration_sec": 4.0, "dot_damage_per_sec": 12, "vfx_id": "vfx_burn_flame" },
  "status_armor_break": { "duration_sec": 5.0, "def_reduction_pct": 0.25, "vfx_id": "" }
}
```

---

## 2. Mẫu Localization 2 Tầng (`strings/ui_hud.po` & `lore/*.bbcode`)

```po
# res://data/locales/vi/strings/ui_hud.po
msgid ""
msgstr ""
"Language: vi\n"
"MIME-Version: 1.0\n"
"Content-Type: text/plain; charset=UTF-8\n"

msgid "UI_SETTINGS_TITLE"
msgstr "Cài Đặt Hệ Thống"

msgid "LORE_NOT_FOUND"
msgstr "Chưa có ghi chép cho vật phẩm này."
```

```bbcode
# res://data/locales/vi/lore/items/sword_azure.bbcode
[b]Thanh Vân Kiếm[/b]
[color=#7dd3fc]Phẩm chất: Linh Bảo[/color]
Rèn từ huyền thiết đỉnh núi tuyết, hỗ trợ ngự kiếm phi hành trên không trung.
```


================================================================================
# Standards 06: Asset Pipeline, GLES3 Import Budgets & Skeleton Socket Contracts

**Document ID:** `STD-06`  
**Module Path:** `res://assets/`  
**Dependencies:** `STD-01`, `STD-02`, `ENG-05`, `ENG-10`

---

## 1. Ngân Sách Đa Giác & Xương Cho `gl_compatibility` (Mobile 3GB–4GB RAM)

Để đảm bảo Draw Calls < `120` và tổng RAM dưới `320MB`, toàn bộ mô hình 3D (`.glb`) khi đưa vào `res://assets/` bắt buộc tuân thủ bảng giới hạn sau:

| Loại Tài Nguyên | Tam Giác Tối Đa (LOD0) | Tam Giác LOD1 (`> 35m`) | Số Xương Tối Đa (`Skeleton3D`) |
| :--- | :--- | :--- | :--- |
| **Player Character** | `14,000` tris | `—` (luôn gần Camera) | `<= 48` bones (tối ưu skinning GLES3) |
| **Boss** | `16,000` tris | `6,000` tris | `<= 48` bones |
| **Quái Thường (`CombatActor`)** | `4,500` tris | `1,800` tris | `<= 28` bones |
| **Thú Cưng / Linh Sủng** | `3,500` tris | `1,200` tris | `<= 24` bones |
| **VAT Swarm Unit (`SwarmMultiMesh`)** | `350` tris | `120` tris | `0` bones (dùng Vertex Animation Texture) |
| **Cây / Đá / Đạo Cụ Tĩnh** | `1,200` tris | `300` tris | `0` bones (`visibility_range_end` bật sẵn) |

---

## 2. Quy Tắc Texture Packing (ORM), Nén ETC2/ASTC & Audio

1. **Nén VRAM Bắt Buộc:** Bật `compress/mode = 2` (**VRAM Compressed — ETC2/ASTC**) cho 100% Texture 3D; tuyệt đối không để Uncompressed (`compress/mode = 0`) hoặc Lossless trên mô hình 3D.
2. **Gộp Kênh ORM:** Gom `Ambient Occlusion (R)` + `Roughness (G)` + `Metallic (B)` vào duy nhất 1 ảnh để giảm 66% dung lượng VRAM và giữ mỗi vật liệu tối đa `<= 3` Texture Samplers trên `gl_compatibility`.
3. **Độ Phân Giải Tối Đa:**
   * Player / Boss Albedo: `1024 x 1024` (tối đa `2048 x 2048` chỉ cho Boss chính).
   * Quái thường / Trang bị / Cỏ cây: `512 x 512` (cỏ bụi `256 x 256` atlas).
   * Bỏ Mipmaps cho UI Texture (`2D`), giữ Mipmaps cho toàn bộ Texture 3D.
4. **Audio Compression (`res://assets/audio/`):**
   * Nhạc nền (`BGM`, dài > 10s): `.ogg` Vorbis, `96–128 kbps`, bật `loop = true`.
   * Hiệu ứng (`SFX` ngắn < 3s): `.wav` PCM 16-bit `22050 Hz` hoặc `.ogg` cho Voice dài, Mono cho âm thanh 3D (`AudioStreamPlayer3D` chỉ hỗ trợ chuẩn không gian hóa tốt nhất trên kênh Mono).

---

## 3. Hợp Đồng Tên Socket Trên Skeleton3D (`BoneAttachment3D`)

Mọi tệp `.glb` nhân vật, thú cưỡi và quái vật phải đặt chính xác các điểm neo sau để Gameplay gắn vũ khí, VFX và cưỡi thú mà không cần chỉnh code:

| Tên Socket (`Node3D` / `Marker3D`) | Mục Đích Sử Dụng |
| :--- | :--- |
| `WeaponHandSocket` | Tay phải cầm vũ khí chính |
| `OffHandSocket` | Tay trái cầm vũ khí phụ / khiên |
| `BackSocket` | Đeo kiếm/vũ khí sau lưng khi cất |
| `FootMountSocket` | Neo phi kiếm / pháp khí dưới chân khi bay |
| `SaddleMountSocket` | Điểm ngồi trên lưng Linh sủng / Phi thuyền |
| `CompanionFollowAnchor` | Điểm neo sau vai trái Player cho `CompanionActor` |
| `HeadTopSocket` | Gắn VFX choáng (`STUN`) & thanh máu nổi |
| `ChestSocket` | Gắn VFX thiêu đốt (`BURN`), trúng độc (`POISON`) |


