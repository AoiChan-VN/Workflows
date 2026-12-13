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
