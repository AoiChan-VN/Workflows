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
