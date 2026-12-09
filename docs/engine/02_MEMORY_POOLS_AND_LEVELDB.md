# TDD-02: TWO-TIER MEMORY ARCHITECTURE, SEGREGATED POOLS & LEVELDB STORAGE
**DOCUMENT ID:** `TDD-02` | **MODULE PATHS:** `res://source/engine/memory/`, `source/engine/storage/`, `source/engine/rendering/` | **DEPENDENCIES:** `TDD-01`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc quản lý bộ nhớ RAM theo tiêu chuẩn các game Mobile thế giới mở AAA (*Genshin Impact*, *Zenless Zone Zero*, *Wuthering Waves*) nhằm đảm bảo vận hành ổn định trên cả thiết bị tầm trung RAM 4GB (giới hạn cấp phát OS ~1.2GB–1.5GB) lẫn thiết bị cao cấp RAM 12GB+, đồng thời thiết lập bộ máy lưu trữ cục bộ chuẩn **LevelDB (MemTable + WAL CRC32 + ZSTD Atomic Rename)** chống hỏng file save tuyệt đối và không tốn chi phí thuê VPS/MySQL.

---

## 1. KIẾN TRÚC BỘ NHỚ 2 TẦNG (CHỐNG OOM CRASH TRÊN MÁY 4GB RAM)

Để tránh tình trạng tràn bộ nhớ (Out-Of-Memory Crash) khi mở game trên điện thoại RAM 4GB, toàn bộ tài nguyên của trò chơi được phân tách thành **2 Tầng Bộ Nhớ** nghiêm ngặt:

### 1.1. Tầng 1 — Bộ Nhớ Thường Trú (`Persistent Resident Memory` — Nạp 1 Lần Lúc Boot)
* **Thời điểm nạp:** Thực hiện duy nhất 1 lần tại màn hình khởi động (`BootScreen`).
* **Thời gian tồn tại:** Giữ cố định trên RAM suốt vòng đời ứng dụng, chỉ giải phóng khi người chơi xác nhận thoát game (`Graceful Shutdown`).
* **Thành phần bao gồm (~350MB – 450MB RAM):**
  * Toàn bộ mã nguồn `GameEngine` và các `EngineSubsystem`.
  * Toàn bộ bảng thông số cân bằng (`CatalogSubsystem` từ `schemas/*.json`) và chuỗi bản địa hóa ngắn (`.po` của ngôn ngữ đang chọn).
  * Mô hình, Rig, AnimationTree và trang bị của **Nhân vật chính (Player)**.
  * Hệ thống giao diện (`CombatHUD`, `CharacterInventoryOverlay`, `SettingsPanel`, `RadialEmoteWheel`, Font chữ).
  * Toàn bộ Shaders đã biên dịch sẵn (`ShaderCacheSubsystem` / `PSOPrewarmer`).
  * **5 Bể Đối Tượng Chuyên Biệt** (`ActorPool`, `CompanionPool`, `VFXPool`, `AudioPool`, `FloatingUIPool`).

### 1.2. Tầng 2 — Bộ Nhớ Phân Vùng Thế Giới (`Region / Zone Streaming Memory`)
* **Thời điểm nạp:** Nạp bất đồng bộ qua `ResourceLoader.load_threaded_request()` khi khởi đầu ở Vùng 1 hoặc khi người chơi di chuyển qua Cổng chuyển vùng (Region Portal) sang Vùng 2, Vùng 3...
* **Thành phần bao gồm:** Địa hình chi tiết, kiến trúc đặc thù, kết cấu (Texture) môi trường, thực vật (`MultiMesh`) và Boss đặc thù của riêng Vùng đó.
* **Quy Trình Chuyển Vùng An Toàn (Zero-Leak Region Transition):**
  1. Thu hồi toàn bộ thực thể động của Vùng cũ về các Pool (`ActorPool`, `VFXPool`).
  2. Gỡ bỏ Scene và tài nguyên của Vùng cũ (`queue_free()` + xóa tham chiếu) -> Ép hệ thống thu hồi VRAM/RAM của Vùng cũ trước.
  3. Nạp tài nguyên Vùng mới vào RAM và biên dịch bổ sung Shader đặc thù (nếu có) trước khi tắt màn hình chuyển cảnh.

---

## 2. PHÂN LOẠI 5 BỂ ĐỐI TƯỢNG CHUYÊN BIỆT (SEGREGATED TYPED POOLS)

Cấm tuyệt đối việc gộp chung mọi đối tượng vào một bể tổng hợp. Hệ thống tách biệt **5 bể độc lập** theo ngân sách phần cứng Mobile:

1. **`ActorPool` (`res://source/gameplay/combat/actor_pool.gd`):**
   * Quản lý Quái vật chiến đấu (`CombatActor` — tối đa `25` instances) và Vật phẩm rơi (`LootDrop` — tối đa `35` instances).
2. **`CompanionPool` (`res://source/gameplay/companions/companion_pool.gd`):**
   * Quản lý Thú cưng, Linh sủng và Pháp khí/Thú cưỡi bay triệu hồi (`MAX_COMPANION_INSTANCES: int = 6`).
3. **`VFXPool` (`res://source/engine/rendering/vfx_pool.gd`):**
   * Quản lý hiệu ứng hạt (`GPUParticles3D`), vệt chém, sóng va chạm với cơ chế **Ring-Buffer** (tự động thu hồi hiệu ứng cũ nhất khi đầy).
   * Ngân sách tự động co giãn theo cài đặt `vfx_quality`: `OFF = 0` (chỉ giữ vạch cảnh báo đòn đánh đỏ của Boss), `LOW = 15`, `MEDIUM = 30`, `HIGH = 45`.
4. **`AudioPool` (`res://source/engine/core/audio_pool.gd`):**
   * Quản lý `20` kênh phát âm thanh 3D (`AudioStreamPlayer3D`) với chính sách **Priority Stealing** (ưu tiên âm thanh của Player, ghi đè kênh ở xa Camera nhất khi đầy).
5. **`FloatingUIPool` (`res://source/gameplay/interface/floating_ui_pool.gd`):**
   * Quản lý nhãn số sát thương 2D (`35` instances), thanh máu quái thường hiện tạm 3 giây (`20` instances), và bong bóng thoại nổi `SpeechBubble` (`8` instances).

---

## 3. QUY HOẠCH BỘ NHỚ THIẾT BỊ (`user://`)

Mọi tệp tin tạo ra trên máy người chơi bắt buộc nằm gọn trong 5 thư mục chuyên biệt dưới đây, cấm ghi rác ra thư mục gốc `user://`:

```text
user://
├── saves/                                       [Tiến trình người chơi - Bảo vệ 3 lớp SST + Backup + WAL]
│   ├── slots_index.bin                          (Tóm tắt các Slot: Cấp độ, Vùng hiện tại, Thời gian chơi)
│   └── slot_0/
│       ├── profile.sst                          (Chỉ số nhân vật, trang bị, túi đồ, kỹ năng, Pet nén ZSTD)
│       ├── profile_backup.sst                   (Bản dự phòng an toàn của lần nén thành công liền trước)
│       ├── world_delta.sst                      (Biến động thế giới: rương đã mở, Boss đã hạ nén ZSTD)
│       ├── world_delta_backup.sst               (Bản dự phòng an toàn của thế giới)
│       └── active.wal                           (Nhật ký ghi nối tiếp thời gian thực + Checksum 32-bit)
│
├── patches/                                     [Cập nhật nóng từ CDN - Rolling Single File]
│   ├── manifest.json                            (Lưu patch_version hiện tại & mã SHA-256 chuẩn)
│   └── active_patch.pck                         (Duy nhất 1 gói vá tích lũy đã mã hóa AES-256)
│
├── config/                                      [Cấu hình người dùng]
│   └── preferences.cfg                          (Đồ họa, Culling Radius, Gyroscope, Âm thanh, Bố cục HUD)
│
├── cache/                                       [Bộ nhớ đệm tạm - An toàn để xóa khi dọn rác]
│   └── web_banners/                             (Hình ảnh sự kiện tải từ trang Web tĩnh)
│
└── logs/                                        [Nhật ký vận hành]
    └── session_latest.log                       (Ghi nhận cảnh báo/lỗi runtime để chẩn đoán)
```

---

## 4. MÃ NGUỒN PRODUCTION ĐẦY ĐỦ (`MemorySubsystem`, `BinaryWalStorage` & `SaveSubsystem`)

### 4.1. `res://source/engine/memory/memory_subsystem.gd` (Giám Sát RAM & Dynamic Resolution)
```gdscript
class_name MemorySubsystem
extends EngineSubsystem

const CHECK_INTERVAL_SEC: float = 5.0
const MIN_DYNAMIC_SCALE: float = 0.60

var _elapsed: float = 0.0
var _base_render_scale: float = 0.85
var _current_dynamic_scale: float = 0.85
var _drs_enabled: bool = true

func on_subsystem_init(_engine: GameEngine) -> void:
	_elapsed = 0.0

func configure_drs(enabled: bool, base_scale: float) -> void:
	_drs_enabled = enabled
	_base_render_scale = clampf(base_scale, MIN_DYNAMIC_SCALE, 1.0)
	_current_dynamic_scale = _base_render_scale
	_apply_viewport_scale(_current_dynamic_scale)

func _process(delta: float) -> void:
	if not _drs_enabled:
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

### 4.2. `res://source/engine/storage/binary_wal_storage.gd` (Lõi LevelDB: WAL CRC32 + ZSTD Atomic Write)
```gdscript
class_name BinaryWalStorage
extends RefCounted

const MAGIC_HEADER: int = 0x47444C44 # "GDLD"

var _sst_path: String = ""
var _backup_path: String = ""
var _wal_path: String = ""
var _memtable: Dictionary[String, Variant] = {}
var _wal_file: FileAccess = null
var _is_dirty: bool = false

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

func get_value(key: String, default_value: Variant = null) -> Variant:
	return _memtable.get(key, default_value)

func compact_to_sstable() -> bool:
	if not _is_dirty and FileAccess.file_exists(_sst_path):
		return true

	var raw_bytes: PackedByteArray = var_to_bytes(_memtable)
	var compressed: PackedByteArray = raw_bytes.compress(FileAccess.COMPRESSION_ZSTD)
	var temp_path: String = _sst_path + ".tmp"

	var out_file: FileAccess = FileAccess.open(temp_path, FileAccess.WRITE)
	if out_file == null:
		return false

	out_file.store_32(MAGIC_HEADER)
	out_file.store_32(raw_bytes.size())
	out_file.store_32(_compute_checksum(compressed))
	out_file.store_buffer(compressed)
	out_file.flush()
	out_file.close()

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
	return true

func close() -> void:
	compact_to_sstable()
	if _wal_file != null:
		_wal_file.flush()
		_wal_file.close()
		_wal_file = null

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
class_name SaveSubsystem
extends EngineSubsystem

var _profile_store: BinaryWalStorage = BinaryWalStorage.new()
var _world_delta_store: BinaryWalStorage = BinaryWalStorage.new()
var _active_slot: int = 0

func on_subsystem_init(_engine: GameEngine) -> void:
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

func checkpoint_flush() -> void:
	_profile_store.compact_to_sstable()
	_world_delta_store.compact_to_sstable()

func finalize_and_close() -> void:
	_profile_store.close()
	_world_delta_store.close()

func on_subsystem_shutdown() -> void:
	finalize_and_close()
```
