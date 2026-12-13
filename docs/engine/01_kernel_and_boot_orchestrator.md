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
