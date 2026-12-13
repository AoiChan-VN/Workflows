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
