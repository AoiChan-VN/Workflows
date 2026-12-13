# Engine 11: VFX Ring-Buffer (`VfxPool`) & Audio Priority Stealing (`AudioPool`)

**Document ID:** `ENG-11`  
**Module Paths:** `res://source/engine/rendering/vfx_pool.gd`, `res://source/engine/kernel/audio_pool.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-06`

---

## 1. `VfxPool` (Ring-Buffer & Ngân Sách Tự Co Giãn)

* Quản lý `GPUParticles3D` / `CPUParticles3D` đã khởi tạo sẵn từ lúc Boot.
* Tự co giãn ngân sách theo `vfx_quality` từ `ConfigSubsystem`: `0` (Off — chỉ giữ vạch cảnh báo đỏ của Boss), `15` (Low), `30` (Medium), `45` (High).
* Khi đầy ngân sách, tự động thu hồi hạt cũ nhất theo con trỏ vòng tròn (Ring-Buffer) `O(1)`.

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

---

## 2. `AudioPool` (`AudioServer` Buses & `AudioStreamPolyphonic`)

* Toàn bộ điều chỉnh âm lượng, Mute khi ẩn app và hiệu ứng DSP (`AudioEffectLowPassFilter` khi lặn dưới nước hoặc bị choáng) chạy trên **`AudioServer` C++ Buses**: `Master`, `BGM`, `SFX`, `Voice`, `UI`.
* **20 kênh `AudioStreamPlayer3D`** thường trú dùng cơ chế **Priority Stealing**: ưu tiên giữ kênh của Player và Boss; nếu toàn bộ 20 kênh đang phát, ghi đè kênh có `priority` thấp nhất hoặc xa Camera nhất.
* Sử dụng **`AudioStreamPolyphonic`** cho các SFX tần suất cao (tiếng bước chân, va chạm liên hoàn, nhặt hàng loạt vàng/vật phẩm) để phát tới 16 âm chồng nhau trên 1 Node duy nhất.
