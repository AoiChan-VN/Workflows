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
