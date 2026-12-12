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
