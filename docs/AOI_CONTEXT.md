# FULL AI MASTER CONTEXT (AUTO-GENERATED AAA TDD)
Generated automatically from docs/01..08. Do not edit directly.

================================================================================
# 01. CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `DOC-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)

> **CHỈ THỊ KỸ THUẬT CHO AI:** Toàn bộ tầng `res://source/engine/` là **Core Framework tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic hay dữ liệu đặc thù nào của trò chơi hiện tại (không tên kỹ năng, không tên quái, không logic túi đồ). Mọi giao tiếp giữa `Engine` và `Gameplay` phải thông qua các lớp cơ sở / Interface chuẩn (`EngineSubsystem`, `IPoolable`, `ISaveable`, `ISpatialCullable`).

---

## 1. QUY TẮC 1 AUTOLOAD DUY NHẤT (ANTI-AUTOLOAD POLLUTION)

1. **Nghiêm Cấm Lạm Dụng Autoload:**
   * Trong `project.godot`, toàn bộ dự án **CHỈ ĐƯỢC KHAI BÁO DUY NHẤT 1 AUTOLOAD LÀ `GameEngine`** (`res://source/engine/core/game_engine.gd`).
   * **CẤM** tạo thêm các Autoload rời rạc (`EventBus`, `SaveManager`, `AudioManager`, `SettingsManager`, `PoolManager`...).
2. **Kiến Trúc `EngineSubsystem` (Hệ Thống Con Cắm-Và-Chạy):**
   * Mọi dịch vụ lõi đều kế thừa từ `EngineSubsystem` (`res://source/engine/core/engine_subsystem.gd`) với vòng đời 3 pha nghiêm ngặt:
     * `on_subsystem_init(engine: GameEngine) -> void`: Khởi tạo dữ liệu nội bộ, mở kết nối lưu trữ, cấp phát vùng nhớ.
     * `on_subsystem_ready() -> void`: Liên kết tín hiệu giữa các Subsystem sau khi toàn bộ đã khởi tạo xong.
     * `on_subsystem_shutdown() -> void`: Lưu dữ liệu lần cuối và giải phóng RAM theo thứ tự ngược lại với lúc khởi tạo.
   * Truy xuất định kiểu tĩnh từ bất kỳ đâu:
     `var save_sys: SaveSubsystem = GameEngine.get_subsystem(SaveSubsystem)`
3. **Các Lệnh Cấm Tuyệt Đối (Zero-Tolerance Guardrails):**
   * **CẤM PC, Dedicated Server & Multiplayer/Co-op:** Game 100% Pure Offline Singleplayer Mobile, chạy mượt kể cả khi bật chế độ máy bay.
   * **CẤM Cấp Phát Rác Trong Gameplay:** Không gọi `load()`, `instantiate()`, hay `queue_free()` trong vòng lặp chiến đấu/di chuyển.
   * **CẤM Chia Bản Đồ Thành File Chunk `.tscn`:** Chunk (`32m x 32m`) chỉ là ô lưới lọc hiển thị không gian ảo, không phải bản đồ nhỏ.

---

## 2. TÁCH BIỆT TẦN SỐ MÔ PHỎNG & HIỂN THỊ (DECOUPLED 60Hz PHYSICS / 60-90-120Hz RENDER)

1. **Kiến Trúc Chống Nóng Máy Chuẩn AAA Mobile (Genshin Impact / ZZZ / PUBG Mobile):**
   * **Vòng lặp Vật lý & Chiến đấu (`Physics / Combat Tick`):** Khóa cố định ở **`60Hz` (`16.67ms/tick`)** tại `physics/common/physics_ticks_per_second = 60` để đảm bảo tính toán va chạm Hitbox, thời gian né (I-Frames) và combo chính xác tuyệt đối, đồng thời giữ CPU mát mẻ không bị quá nhiệt (Thermal Throttling).
   * **Tần số Hiển thị Hình ảnh (`Render FPS`):** Cho phép người chơi tùy chọn **`30 FPS` / `60 FPS` / `90 FPS` / `120 FPS`** trong Settings (tự động giới hạn theo tần số quét tối đa của màn hình qua `DisplayServer.screen_get_refresh_rate()`).
   * **Physics Interpolation:** Bật `physics/common/physics_interpolation = true` trong `project.godot` để Godot tự động nội suy mượt mà vị trí/góc quay giữa các khung hình vật lý 60Hz lên màn hình 90Hz/120Hz mà không tốn thêm tải CPU.

---

## 3. VÒNG ĐỜI THIẾT BỊ MOBILE (`PlatformSubsystem`)

`PlatformSubsystem` (`res://source/engine/core/platform_subsystem.gd`) bắt chặn toàn bộ tín hiệu hệ điều hành Android/iOS (`_notification`):

1. **Tình Huống 1 — Tạm Ẩn Ứng Dụng (`NOTIFICATION_APPLICATION_PAUSED` / `FOCUS_OUT`):**
   * **Hành vi:** Người dùng bấm nút Home, chuyển sang lướt web/xem phim, nhận cuộc gọi hoặc khóa màn hình.
   * **Xử lý:** Đặt `_is_suspended = true`, tạm dừng vòng lặp mô phỏng (`get_tree().paused = true`), tắt tiếng tổng (`AudioServer.set_bus_mute(0, true)`), và gọi `SaveSubsystem.checkpoint_flush()` để nén dữ liệu hiện tại xuống ổ cứng phòng trường hợp người dùng vuốt tắt app từ trình đa nhiệm.
   * **NGHIÊM CẤM giải phóng RAM hay xóa Pool.** Khi người dùng mở lại app (`NOTIFICATION_APPLICATION_RESUMED`), bật lại tiếng và bỏ tạm dừng ngay lập tức tại đúng khung hình cũ (`0s` chờ đợi).
2. **Tình Huống 2 — Nút Back Android (`NOTIFICATION_WM_GO_BACK_REQUEST`):**
   * Không tắt ngang ứng dụng; phát tín hiệu `SignalSubsystem.exit_confirmation_requested` để mở hộp thoại xác nhận *"Bạn có muốn lưu tiến trình và thoát trò chơi không?"*.
3. **Tình Huống 3 — Thoát Hẳn Trò Chơi (`NOTIFICATION_WM_CLOSE_REQUEST` / Xác nhận Thoát):**
   * Chặn tắt ngang bằng `get_tree().set_auto_accept_quit(false)`.
   * Hiển thị lớp phủ khóa toàn màn hình `ShutdownScreen` với thông báo: *"Đang lưu tiến trình và đóng trò chơi an toàn, vui lòng không tắt nguồn..."*.
   * Thực thi tuần tự 4 bước: Dừng mô phỏng (25%) -> Đồng bộ `WorldState` vào `SaveSubsystem` (50%) -> Nén ZSTD, ghi Atomic Rename & đóng File Handle (85%) -> Gọi `GameEngine.shutdown_all_subsystems()` giải phóng RAM tuần tự (100%) -> Gọi `get_tree().quit()`.

---

## 4. CHỐT CHẶN BIÊN DỊCH GODOT 4.7.2 (COMPILER & RUNTIME SAFETY)

Mọi mã nguồn `.gd` phải tuân thủ 5 quy tắc kỹ thuật sau để đạt **0 Errors & 0 Warnings**:
1. **100% Static Typing:** Khai báo tường minh mọi kiểu biến, tham số và kiểu trả về (`Array[Node3D]`, `Dictionary[StringName, Variant]`).
2. **Chống Lỗi Chia Nguyên (`INTEGER_DIVISION`):** Luôn ép kiểu `float(a) / float(b)` trong mọi phép chia tính tỷ lệ.
3. **Hashing Chuẩn Godot 4.7.2:** Dùng `HashingContext` (`HASH_SHA256` / `HASH_MD5`) + `.hex_encode()`, cấm gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
4. **An Toàn Toán Học `Basis.looking_at()`:** Luôn kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi xoay hướng.
5. **Tránh Trùng Tên Thuộc Tính Node:** Không đặt biến cục bộ trùng tên với thuộc tính có sẵn của `Node`/`Node3D`/`Control` (`name`, `position`, `rotation`, `scale`, `visible`, `owner`).

---

## 5. MÃ NGUỒN LÕI (`engine_subsystem.gd` & `game_engine.gd`)

```gdscript
# res://source/engine/core/engine_subsystem.gd
class_name EngineSubsystem
extends Node

func on_subsystem_init(_engine: GameEngine) -> void:
	pass

func on_subsystem_ready() -> void:
	pass

func on_subsystem_shutdown() -> void:
	pass
```

```gdscript
# res://source/engine/core/game_engine.gd
class_name GameEngine
extends Node

static var _instance: GameEngine = null
var _subsystems: Dictionary[Script, EngineSubsystem] = {}
var _ordered_list: Array[EngineSubsystem] = []

func _enter_tree() -> void:
	if _instance != null and _instance != self:
		queue_free()
		return
	_instance = self

static func register_subsystem(subsystem_script: Script) -> EngineSubsystem:
	if _instance == null:
		return null
	if _instance._subsystems.has(subsystem_script):
		return _instance._subsystems[subsystem_script]
	var instance: EngineSubsystem = subsystem_script.new() as EngineSubsystem
	instance.name = StringName(subsystem_script.get_global_name())
	_instance.add_child(instance)
	_instance._subsystems[subsystem_script] = instance
	_instance._ordered_list.append(instance)
	instance.on_subsystem_init(_instance)
	return instance

static func get_subsystem(subsystem_script: Script) -> EngineSubsystem:
	if _instance == null:
		return null
	return _instance._subsystems.get(subsystem_script, null)

static func finalize_subsystem_bindings() -> void:
	if _instance == null:
		return
	for sub: EngineSubsystem in _instance._ordered_list:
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


================================================================================
# 02. TWO-TIER MEMORY ARCHITECTURE & SEGREGATED POOLS
**DOCUMENT ID:** `DOC-02` | **MODULE PATHS:** `res://source/engine/memory/`, `source/engine/rendering/`, `source/gameplay/combat/` | **DEPENDENCIES:** `DOC-01`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc quản lý bộ nhớ RAM theo tiêu chuẩn các game Mobile thế giới mở AAA (Genshin Impact, Zenless Zone Zero, Wuthering Waves) nhằm đảm bảo hoạt động ổn định trên cả thiết bị tầm trung RAM 4GB (giới hạn cấp phát OS ~1.2GB–1.5GB) lẫn thiết bị cao cấp RAM 12GB+, đồng thời cấm tuyệt đối việc cấp phát rác trong vòng lặp gameplay.

---

## 1. KIẾN TRÚC BỘ NHỚ 2 TẦNG (CHỐNG TRÀN RAM / OOM CRASH TRÊN MÁY 4GB)

Nếu nạp toàn bộ tài nguyên của cả lục địa rộng lớn vào RAM cùng một lúc khi mở ứng dụng, các thiết bị Android/iOS RAM 4GB sẽ bị hệ điều hành thu hồi tiến trình ngay lập tức (Out-Of-Memory Crash). Hệ thống bắt buộc chia tài nguyên làm **2 Tầng Bộ Nhớ** rõ ràng:

### 1.1. Tầng 1 — Bộ Nhớ Thường Trú (`Persistent Resident Memory` — Nạp 1 Lần Lúc Boot)
* **Thời điểm nạp:** Thực hiện duy nhất 1 lần tại màn hình khởi động (`BootScreen`).
* **Thời gian tồn tại:** Giữ cố định trên RAM từ lúc mở game cho đến khi người chơi thoát hẳn ứng dụng (`Graceful Shutdown`).
* **Thành phần bao gồm (~350MB – 450MB RAM):**
  * Toàn bộ mã nguồn Engine & Gameplay (`GameEngine` và các `EngineSubsystem`).
  * Bảng dữ liệu số học tĩnh (`DataRegistry` từ `schemas/*.json`) và chuỗi bản địa hóa (`.po` của ngôn ngữ đang chọn).
  * Mô hình, Rig, AnimationTree và trang bị của **Nhân vật chính (Player)**.
  * Hệ thống giao diện (`CombatHUD`, `CharacterInventoryOverlay`, `SettingsPanel`, Font chữ).
  * Toàn bộ Shaders đã biên dịch sẵn (`ShaderCacheSubsystem` / `PSOPrewarmer`).
  * **4 Bể Đối Tượng Chuyên Biệt** (`ActorPool`, `VFXPool`, `AudioPool`, `FloatingUIPool`).

### 1.2. Tầng 2 — Bộ Nhớ Phân Vùng Thế Giới (`Region / Zone Streaming Memory`)
* **Thời điểm nạp:** Nạp bất đồng bộ qua `ResourceLoader.load_threaded_request()` khi người chơi khởi đầu tại Vùng 1, hoặc khi người chơi di chuyển tới cổng chuyển Vùng (Region Boundary / Portal) sang Vùng 2, Vùng 3...
* **Thành phần bao gồm:**
  * Địa hình chi tiết, kiến trúc đặc thù, kết cấu (Texture) môi trường, thực vật (`MultiMesh`) và Boss đặc thù của riêng Vùng đó.
* **Quy Trình Chuyển Vùng An Toàn (Zero-Leak Region Transition):**
  1. Thu hồi toàn bộ thực thể đang hoạt động của Vùng cũ về các Pool.
  2. Gỡ bỏ Scene/Tài nguyên của Vùng cũ (`queue_free()` và xóa tham chiếu) -> Ép giải phóng bộ nhớ VRAM/RAM của Vùng cũ trước.
  3. Nạp tài nguyên Vùng mới vào RAM và biên dịch bổ sung Shader đặc thù (nếu có) trước khi mở màn hình cho người chơi điều khiển.

---

## 2. PHÂN LOẠI 4 BỂ ĐỐI TƯỢNG CHUYÊN BIỆT (SEGREGATED TYPED POOLS)

Tuyệt đối cấm dùng một bể tổng hợp chung cho mọi loại đối tượng. Hệ thống tách biệt 4 bể độc lập theo ngân sách phần cứng Mobile:

### 2.1. `ActorPool` (`res://source/gameplay/combat/actor_pool.gd`)
* **Đối tượng quản lý:** Thực thể quái vật chiến đấu (`CombatActor`) và Vật phẩm rơi (`LootDrop`).
* **Ngân sách cố định (Cấp phát lúc Boot):**
  * `MAX_ACTIVE_ENEMIES: int = 25`
  * `MAX_LOOT_DROPS: int = 35`
* **Giao diện tái sử dụng (`IPoolableActor`):**
  * `on_spawn_from_pool(config_data: Dictionary, spawn_pos: Vector3) -> void`: Nạp chỉ số từ `DataRegistry`, bật `CollisionShape3D`, đặt `visible = true`, chuyển `process_mode = PROCESS_MODE_INHERIT`.
  * `on_return_to_pool() -> void`: Xóa sạch trạng thái bất lợi (Status Effects), tắt va chạm, đặt `visible = false`, chuyển `process_mode = PROCESS_MODE_DISABLED`, đưa tọa độ về `Vector3(0.0, -500.0, 0.0)`.

### 2.2. `VFXPool` (`res://source/engine/rendering/vfx_pool.gd`)
* **Đối tượng quản lý:** Hiệu ứng hạt (`GPUParticles3D`), vệt chém vũ khí, vòng sóng va chạm.
* **Ngân sách động theo cấu hình `UserSettings.vfx_quality`:**
  * `OFF`: `0` (Chỉ giữ lại vạch cảnh báo đòn đánh nguy hiểm của Boss).
  * `LOW`: `15` instances.
  * `MEDIUM`: `30` instances.
  * `HIGH`: `45` instances.
* **Chính sách Ring-Buffer (Chống sập FPS khi giao tranh hỗn loạn):**
  * Sử dụng con trỏ vòng `_cursor = (_cursor + 1) % _capacity`. Khi toàn bộ bể đang chạy cùng lúc, tự động ngắt và tái sử dụng hiệu ứng cũ nhất thay vì tạo thêm Draw Call làm quá tải GPU Mobile.

### 2.3. `AudioPool` (`res://source/engine/core/audio_pool.gd`)
* **Đối tượng quản lý:** Kênh phát âm thanh 3D (`AudioStreamPlayer3D`).
* **Ngân sách cố định:** `MAX_AUDIO_CHANNELS: int = 20`.
* **Chính sách Priority Stealing:** Âm thanh của Player (chém, né, trúng đòn) luôn được ưu tiên tuyệt đối; nếu 20 kênh đều bận, hệ thống ghi đè lên kênh âm thanh nằm ở khoảng cách xa Camera nhất.

### 2.4. `FloatingUIPool` (`res://source/gameplay/interface/floating_ui_pool.gd`)
* **Đối tượng quản lý:** Nhãn 2D (`Label`) hiển thị số sát thương, hồi máu và chữ "Chí mạng" / "Phản đòn".
* **Ngân sách cố định:** `MAX_FLOATING_LABELS: int = 35` (vận hành theo cơ chế Ring-Buffer, tự ẩn sau `0.75s`).

---

## 3. KIỂM SOÁT NGÂN SÁCH BỘ NHỚ & TỰ ĐỘNG GIẢM TẢI (MEMORY & THERMAL GUARD)

* `MemorySubsystem` (`res://source/engine/memory/memory_subsystem.gd`) theo dõi định kỳ mỗi `5.0s` (không chạy mỗi frame để tránh tốn CPU):
  * Kiểm tra `OS.get_static_memory_usage()` và `Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED)`.
  * Nếu bật tùy chọn **Dynamic Resolution Scaling (DRS)** trong Settings và FPS trung bình giảm xuống dưới `85%` mục tiêu (do máy nóng hoặc giao tranh quá đông), tự động hạ tạm thời `Render Scale` xuống `10%` và phục hồi lại ngay khi nhiệt độ/FPS ổn định.


================================================================================
# 03. LOCAL LEVELDB PERSISTENCE & USER STORAGE ARCHITECTURE
**DOCUMENT ID:** `DOC-03` | **MODULE PATH:** `res://source/engine/storage/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hệ thống lưu trữ dữ liệu người chơi vận hành 100% cục bộ trên thiết bị di động (Zero-VPS / Zero-MySQL Cost), mô phỏng kiến trúc **LSM-Tree / LevelDB** (MemTable trên RAM + Write-Ahead Log ghi nối tiếp kèm mã kiểm tra toàn vẹn + Compacted ZSTD SSTable ghi nguyên tử). Nghiêm cấm lưu tiến trình bằng một tệp JSON khổng lồ duy nhất vì gây sụt khung hình (frame-drop) khi ghi và dễ hỏng toàn bộ file save nếu người chơi tắt ngang ứng dụng.

---

## 1. QUY HOẠCH THƯ MỤC BỘ NHỚ THIẾT BỊ (`user://`)

Mọi tệp tin sinh ra trên bộ nhớ nội bộ của Android/iOS phải được phân loại vào đúng 5 thư mục chuyên biệt dưới đây. Tuyệt đối cấm ghi tệp rác ra thư mục gốc `user://`:

```text
user://
├── saves/                                       [Dữ liệu tiến trình người chơi - Bảo vệ 3 lớp]
│   ├── slots_index.bin                          (Tóm tắt các Slot: Cấp độ, Vùng hiện tại, Thời gian chơi)
│   └── slot_0/
│       ├── profile.sst                          (Chỉ số nhân vật, trang bị, túi đồ, kỹ năng nén ZSTD)
│       ├── profile_backup.sst                   (Bản sao lưu an toàn của lần nén thành công liền trước)
│       ├── world_delta.sst                      (Biến động thế giới: rương đã mở, Boss đã hạ nén ZSTD)
│       ├── world_delta_backup.sst               (Bản sao lưu an toàn của thế giới)
│       └── active.wal                           (Nhật ký ghi nối tiếp thời gian thực + Checksum 32-bit)
│
├── patches/                                     [Cập nhật nóng từ CDN - Rolling Single File]
│   ├── manifest.json                            (Lưu patch_version hiện tại & mã SHA-256 chuẩn)
│   └── active_patch.pck                         (Duy nhất 1 gói vá tích lũy đã mã hóa AES-256)
│
├── config/                                      [Cài đặt cá nhân của người chơi]
│   └── preferences.cfg                          (Đồ họa, Culling Radius, Render Scale, Âm thanh, HUD)
│
├── cache/                                       [Bộ nhớ đệm tạm - An toàn để xóa khi dọn rác]
│   └── web_banners/                             (Hình ảnh sự kiện tải từ trang Web tĩnh)
│
└── logs/                                        [Nhật ký vận hành]
    └── session_latest.log                       (Ghi nhận cảnh báo/lỗi runtime để chẩn đoán)
```

---

## 2. KIẾN TRÚC LÕI `BinaryWalStorage` (`res://source/engine/storage/binary_wal_storage.gd`)

### 2.1. Cấu Trúc 3 Tầng Chống Mất Dữ Liệu
1. **Tầng 1 — `MemTable` (RAM `O(1)`):**
   * Lưu trữ cặp khóa-giá trị `_memtable: Dictionary[String, Variant]`. Mọi thao tác đọc dữ liệu trong lúc chơi diễn ra trực tiếp trên RAM với độ trễ `0ms`.
2. **Tầng 2 — `Write-Ahead Log` (`active.wal` — Ghi nối tiếp `< 0.15ms`):**
   * Ngay khi người chơi nhặt trang bị hiếm, cường hóa vũ khí, tiêu tiền hoặc hoàn thành nhiệm vụ, hệ thống gọi `put(key, value, true)`.
   * Bản ghi được đóng gói nhị phân và ghi nối tiếp (append) vào cuối `active.wal` theo định dạng khung (Frame Format):
     * `MAGIC_HEADER` (`4 bytes`: `0x47444C44`)
     * `PAYLOAD_SIZE` (`4 bytes`: độ dài mảng byte dữ liệu)
     * `CHECKSUM` (`4 bytes`: 32-bit đầu của băm SHA-256 tính qua `HashingContext`)
     * `PAYLOAD_BYTES` (`N bytes`: kết quả của `var_to_bytes({"k": key, "v": value})`)
   * **Lợi ích:** Nếu điện thoại hết pin sập nguồn đột ngột, mọi hành động cho đến mili-giây cuối cùng đều đã nằm an toàn trên chip nhớ Flash.
3. **Tầng 3 — `Compacted SSTable` (`*.sst` — Nén ZSTD & Atomic Rename):**
   * Được kích hoạt tại 3 thời điểm: **(1)** Khi nhận `NOTIFICATION_APPLICATION_PAUSED` (bấm Home/chuyển app), **(2)** Khi chuyển sang Vùng bản đồ mới, và **(3)** Khi nhấn nút Thoát Game (`Graceful Shutdown`).
   * **Quy trình ghi nguyên tử (Atomic Write):**
     1. Nén toàn bộ `_memtable` bằng `FileAccess.COMPRESSION_ZSTD` (giảm 70–85% dung lượng).
     2. Ghi dữ liệu nén ra tệp tạm `*.sst.tmp`, gọi `.flush()` ép ổ cứng ghi vật lý rồi gọi `.close()`.
     3. Đổi tên tệp `.sst` hiện tại thành `*_backup.sst`.
     4. Gọi `DirAccess.rename_absolute()` đổi tên `*.sst.tmp` thành `*.sst`. (Nếu sập nguồn giữa chừng, tệp gốc hoặc tệp backup vẫn nguyên vẹn 100%).
     5. Làm sạch tệp `active.wal`.

### 2.2. Quy Trình Phục Hồi Tự Động Khi Khởi Động (`open()`)
1. Kiểm tra và đọc tệp `*.sst` chính. Nếu tệp bị thiếu hoặc sai Checksum -> Tự động lùi về nạp `*_backup.sst`.
2. Mở `active.wal` và đọc tuần tự từng khung bản ghi. Với mỗi bản ghi khớp `MAGIC_HEADER` và `CHECKSUM`, cập nhật đè vào `_memtable`. Nếu gặp bản ghi cuối cùng bị cắt cụt do tắt ngang app, tự động bỏ qua bản ghi dở dang đó mà giữ nguyên toàn bộ dữ liệu hợp lệ phía trước.

---

## 3. LỚP DỊCH VỤ `SaveSubsystem` (`res://source/engine/storage/save_subsystem.gd`)

* Kế thừa từ `EngineSubsystem` (đăng ký trong `GameEngine`), quản lý 2 thực thể `BinaryWalStorage`:
  * **`_profile_store`:** Lưu trạng thái nhân vật (`level`, `exp`, `stats`, `equipped_items`, `inventory_slots`, `unlocked_skills`, `hud_custom_layout`).
  * **`_world_delta_store`:** Lưu các thay đổi vĩnh viễn của thế giới (`opened_chests`, `defeated_bosses`, `quest_flags`, `last_region_id`, `last_player_pos`).
* Cung cấp giao diện `ISaveable` cho các hệ thống Gameplay đăng ký lắng nghe tín hiệu đồng bộ trước khi nén dữ liệu (`checkpoint_flush()` và `finalize_and_close()`).


================================================================================
# 04. LIVE-OPS CDN HOT-UPDATE & LOCALIZATION PIPELINE
**DOCUMENT ID:** `DOC-04` | **MODULE PATHS:** `res://source/engine/live_ops/`, `source/gameplay/data/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hệ thống cập nhật nóng (Hot-Update) và cổng thông tin Web tĩnh vận hành trên hạ tầng **Cloudflare Pages + GitHub Pages** với chi phí bằng 0, tuân thủ 3 nguyên tắc vàng: **Fail-Safe (không bao giờ treo hoặc chặn game khi mất mạng, tắt tính năng hoặc thiếu file `.pck`)**, **Zero-Coupling (thay đổi tên miền Web hoặc Storage chỉ cần sửa 1 file JSON)**, và **Rolling Single File (luôn giữ duy nhất 1 file `.pck` trên máy người chơi)**.

---

## 1. HẠ TẦNG WEB TĨNH & HOT-UPDATE (`res://source/engine/live_ops/`)

### 1.1. Tách Biệt Cấu Hình Tuyệt Đối (`res://content/schemas/live_ops_config.json`)
Toàn bộ công tắc điều khiển và đường dẫn mạng của trò chơi được cô lập hoàn toàn vào một tệp JSON duy nhất. Khi nhà phát triển muốn tắt tính năng cập nhật nóng, đổi tên miền Cloudflare Pages, chuyển sang GitHub Pages, hoặc đổi kho lưu trữ file `.pck` (Cloudflare R2, AWS S3, GitHub Releases...), **chỉ cần chỉnh sửa tệp JSON này**, không đụng chạm bất kỳ dòng code nào:

```json
{
  "hot_update_enabled": true,
  "request_timeout_sec": 4.0,
  "primary_manifest_url": "https://pages.dev",
  "fallback_manifest_url": "https://github.io",
  "portal_home_url": "https://pages.dev",
  "portal_wiki_url": "https://pages.dev",
  "portal_guide_url": "https://pages.dev"
}
```

### 1.2. Cấu Trúc Tệp Điều Khiển Trên Web Tĩnh (`version.json`)
Tệp này đặt trên GitHub Repository và tự động deploy lên Cloudflare Pages / GitHub Pages:

```json
{
  "has_active_patch": true,
  "patch_version": 1,
  "patch_url": "https://pages.dev",
  "patch_sha256": "8f434346648f6b96df89dda901c5176b10a6d83961dd3c1ac88b59b2dc327aa4",
  "patch_size_bytes": 3845120
}
```

### 1.3. Quy Trình `LiveOpsSubsystem` (`res://source/engine/live_ops/live_ops_subsystem.gd`)
Kế thừa từ `EngineSubsystem`, thực thi quy trình 4 bước an toàn tuyệt đối lúc Boot:

1. **Kiểm Tra Công Tắc Dev (`hot_update_enabled`):**
   * Đọc `live_ops_config.json`. Nếu `hot_update_enabled == false` hoặc cả 2 URL manifest đều rỗng: Bỏ qua hoàn toàn bước kết nối mạng, chỉ xác thực và mount `user://patches/active_patch.pck` (nếu đã có từ trước), sau đó chuyển ngay sang pha Boot tiếp theo.
2. **Bảo Mật Chống Sửa File Cục Bộ (Tamper Detection):**
   * Trước khi mount `user://patches/active_patch.pck`, tính lại mã băm **SHA-256** qua `HashingContext` và đối chiếu với `user://patches/manifest.json`.
   * Nếu người chơi dùng công cụ ngoài tự ý chỉnh sửa dù chỉ 1 byte trong file `.pck`, mã SHA-256 sai lệch -> Hệ thống lập tức xóa file bị sửa đó và từ chối mount.
3. **Cơ Chế Fail-Safe (Không Bao Giờ Dừng Hoặc Treo Ứng Dụng):**
   * Gửi `HTTPRequest` tới `primary_manifest_url` với giới hạn `request_timeout_sec` (4 giây). Nếu lỗi hoặc quá giờ -> Tự động thử `fallback_manifest_url`.
   * **Xử lý mọi ngoại lệ:** Nếu thiết bị bật chế độ máy bay (Offline), lỗi HTTP (`404`, `500`, `503`), lỗi phân tích JSON, `has_active_patch == false`, `patch_url == ""`, hoặc file `.pck` trên server bị thiếu -> **TUYỆT ĐỐI KHÔNG chặn màn hình hay báo lỗi dừng game**. Hệ thống ghi log nhẹ (`"LiveOps: Offline or no patch available, proceeding with local assets"`) và tiếp tục khởi động bình thường.
4. **Cơ Chế Rolling Single File (Chống Phình Dung Lượng Bộ Nhớ):**
   * Trên CDN luôn đóng gói **1 bản vá tích lũy mới nhất (Cumulative Patch)** chứa toàn bộ cập nhật tính từ bản cài đặt gốc (biên dịch kèm khóa mã hóa AES-256).
   * Khi tải bản mới về tệp tạm `user://patches/download.tmp`: Xác thực SHA-256 khớp 100% -> Xóa sạch tệp `active_patch.pck` cũ -> Đổi tên `download.tmp` thành `active_patch.pck` -> Cập nhật `manifest.json` -> Gọi `ProjectSettings.load_resource_pack("user://patches/active_patch.pck", true)`.
   * Thư mục `user://patches/` trên máy người chơi **luôn chỉ tồn tại duy nhất 1 tệp `.pck`**, dung lượng không bao giờ tăng dần theo thời gian.

---

## 2. QUY TRÌNH DỮ LIỆU EXCEL -> JSON (`res://content/schemas/`)

1. **Tách Biệt Công Cụ Thiết Kế & Dữ Liệu Runtime:**
   * **PDF:** Chỉ dùng làm tài liệu thiết kế nội bộ (GDD, Wireframe UI/UX) cho con người đọc. Cấm đưa tệp `.pdf` vào gói cài đặt `res://`.
   * **Excel (`.xlsx`) / Google Sheets:** Dùng để Game Designer nhập thông số cân bằng (chỉ số vũ khí, chuỗi combo, tỷ lệ rơi đồ, máu quái).
   * **Build Pipeline Export:** Dữ liệu từ Excel được xuất ra định dạng **JSON chuẩn hóa** đặt trong `res://content/schemas/` (`items.json`, `skills.json`, `actors.json`, `quality_tiers.json`).
2. **Nạp O(1) Lúc Khởi Động (`CatalogSubsystem`):**
   * Tại màn hình Boot, `CatalogSubsystem` đọc toàn bộ tệp JSON một lần duy nhất, chuyển khóa ID sang kiểu `StringName` (`&"sword_01"`) và lưu trên RAM để đạt tốc độ truy xuất tức thì `O(1)`.

---

## 3. HỆ THỐNG ĐA NGÔN NGỮ 2 TẦNG CHUẨN STUDIO (`res://content/locales/`)

Để tránh sự bất tiện của file CSV chung dòng và không nhồi nhét văn bản dài vào JSON, hệ thống bản địa hóa được chia thành **2 tầng tách biệt**:

### 3.1. Tầng 1: Chuỗi Ngắn Dùng Chuẩn GNU Gettext (`.po`)
* **Phạm vi:** Nhãn nút bấm UI/HUD, thông báo hệ thống, tên ngắn gọn của vật phẩm, kỹ năng, quái vật.
* **Định dạng:** Tệp văn bản thuần **`.po`** đặt tại `res://content/locales/<lang>/strings/` (`ui_hud.po`, `catalog.po`). Biên tập viên có thể mở bằng Notepad hoặc sửa trực tiếp ngay trên giao diện Web của GitHub mà không cần cài phần mềm riêng:
  ```po
  msgid ""
  msgstr ""
  "Language: vi\n"
  "Content-Type: text/plain; charset=UTF-8\n"

  msgid "UI_BTN_ATTACK"
  msgstr "Tấn Công"

  msgid "ITEM_SWORD_ORIGIN_NAME"
  msgstr "Thanh Kiếm Khởi Nguyên"
  ```
* **Tối ưu RAM:** Lúc khởi động, `LocaleSubsystem` chỉ gọi `TranslationServer.add_translation()` cho đúng ngôn ngữ người chơi đang chọn (`vi` hoặc `en`), không nạp các ngôn ngữ khác vào bộ nhớ.

### 3.2. Tầng 2: Văn Bản Dài Dùng Tài Liệu Độc Lập (`.bbcode`)
* **Phạm vi:** Cốt truyện vật phẩm (Item Lore), truyền thuyết thế giới, nội dung thư từ, mô tả nhiệm vụ dài nhiều đoạn.
* **Định dạng:** Mỗi bài viết là một tệp văn bản thuần **`.bbcode`** riêng lẻ đặt tại `res://content/locales/<lang>/lore/` (ví dụ: `items/sword_origin.bbcode`). Người viết tự do xuống dòng và dùng thẻ định dạng của Godot (`[color=#FFD700]`, `[i]`, `[b]`).
* **Cơ chế On-Demand Zero-RAM:** Tuyệt đối không nạp trước các tệp `.bbcode` vào RAM lúc mở game. Chỉ khi người chơi bấm mở bảng xem chi tiết vật phẩm, `LocaleSubsystem.load_lore_document(lore_id)` mới đọc đúng tệp vài KB đó hiển thị lên `RichTextLabel`, và giải phóng khỏi bộ nhớ ngay khi đóng bảng.


================================================================================
# 05. MASTER GAME LOOP & DATA-DRIVEN ACTION COMBAT
**DOCUMENT ID:** `DOC-05` | **MODULE PATHS:** `res://source/gameplay/combat/`, `source/gameplay/actors/`, `source/gameplay/world/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`, `DOC-03`, `DOC-04`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hệ thống chiến đấu được thiết kế theo kiến trúc **Data-Driven Combat Graph** (tương đương Gameplay Ability System của Unreal Engine). Nghiêm cấm viết cứng (hardcode) số đòn đánh combo, thời gian hồi chiêu hay loại hiệu ứng bất lợi trong mã nguồn GDScript. Toàn bộ chuỗi combo (dù là 2-hit hay 5-hit), đỡ đòn/phản đòn (Block/Parry), khung hình bất tử (I-Frames) và trạng thái bất lợi đều phải đọc từ `skills.json` để có thể tái sử dụng nguyên vẹn lõi này cho bất kỳ tựa game Action-RPG nào tiếp theo.

---

## 1. LUỒNG THỰC THI VÒNG LẶP TRÒ CHƠI (`MASTER GAME LOOP`)

Trò chơi tách biệt **Tần số Mô phỏng Logic (`60Hz` cố định)** khỏi **Tần số Hiển thị (`30 / 60 / 90 / 120 FPS` + Physics Interpolation)** nhằm đảm bảo độ chính xác của va chạm Hitbox và chống nóng máy trên di động.

### 1.1. Trình Tự Xử Lý Trong Mỗi Khung Hình Vật Lý (`_physics_process(delta)` — `16.67ms`)
1. **Bước 1 — Đọc & Đệm Lệnh Cảm Ứng (`InputBufferQueue`):**
   * Thu thập vector điều hướng từ `TouchRig` và trạng thái các nút (`ATTACK`, `SKILL_1`, `SKILL_2`, `SKILL_3`, `DODGE`, `GUARD`).
   * Lưu thao tác bấm nút vào hàng đợi đệm có thời hạn **`0.15s` (`Input Buffer`)** để tự động kích hoạt ngay khung hình đầu tiên nhân vật thoát khỏi trạng thái khóa hoạt ảnh.
2. **Bước 2 — Điều Phối Khựng Va Chạm (`HitStopController`):**
   * Nếu bộ đếm `_hitstop_remaining > 0.0`, giảm dần theo thời gian thực (`delta`) và tạm đóng băng tiến trình hoạt ảnh của các bên đang va chạm để tạo cảm giác lực đánh nặng tay.
3. **Bước 3 — Cập Nhật Máy Trạng Thái Nhân Vật (`PlayerCombatFSM`):**
   * Xử lý chuyển đổi trạng thái dựa trên `InputBufferQueue`, Thể lực (`Stamina`), thời gian hồi chiêu (`Cooldowns`) và pha hiện tại của đòn đánh.
4. **Bước 4 — Cập Nhật Trí Tuệ Nhân Tạo Kẻ Địch (`EnemyAIScheduler`):**
   * Thực thi AI đầy đủ (`60Hz`) cho các quái vật nằm trong góc nhìn Camera (`VisibleOnScreenNotifier3D.is_on_screen() == true`).
   * Giảm tần suất cập nhật xuống **`5Hz`** cho các quái vật đang nằm ngoài góc nhìn / sau lưng Camera để tiết kiệm 65% tải CPU.
5. **Bước 5 — Giải Quyết Va Chạm Chiến Đấu (`CombatHitboxResolver`):**
   * Đối chiếu `Hitbox` đang kích hoạt với `Hurtbox` mục tiêu theo phe phái, áp dụng công thức sát thương, kiểm tra Đỡ/Phản đòn (Block/Parry) và kích hoạt Trạng thái bất lợi (Status Effects).
6. **Bước 6 — Cập Nhật Lưới Lọc Hiển Thị (`SpatialCullingSubsystem`):**
   * Kiểm tra tọa độ ô lưới `32.0m x 32.0m` của Player; bật/tắt hiển thị các cụm môi trường và thực thể khi di chuyển sang ô lưới mới.

---

## 2. HỆ THỐNG CHIẾN ĐẤU HƯỚNG DỮ LIỆU (`DATA-DRIVEN COMBAT SYSTEM`)

### 2.1. Đồ Thị Chuỗi Combo Không Code Chết (`Combo Graph` trong `skills.json`)
* Tuyệt đối không dùng câu lệnh `if combo_index == 1 ... elif combo_index == 2` trong code.
* Mỗi đòn đánh là một Node dữ liệu độc lập trong `skills.json` gồm các trường chuẩn:
  ```json
  {
    "atk_slash_01": {
      "next_combo_id": "atk_slash_02",
      "startup_sec": 0.12,
      "active_sec": 0.10,
      "recovery_sec": 0.25,
      "damage_mult": 1.0,
      "stamina_cost": 0.0,
      "vfx_id": "vfx_slash_white_01",
      "sfx_id": "sfx_sword_swing_01",
      "status_effect_id": ""
    },
    "atk_slash_02": {
      "next_combo_id": "",
      "startup_sec": 0.15,
      "active_sec": 0.12,
      "recovery_sec": 0.32,
      "damage_mult": 1.35,
      "stamina_cost": 0.0,
      "vfx_id": "vfx_slash_white_02",
      "sfx_id": "sfx_sword_swing_02",
      "status_effect_id": "status_armor_break"
    }
  }
  ```
* **Tính tái sử dụng:** Nếu dự án hiện tại cần 2 hit combo, `atk_slash_02` đặt `"next_combo_id": ""`. Nếu sang dự án game khác cần 5 hit combo, chỉ cần thêm `atk_slash_03` -> `04` -> `05` trong JSON mà không phải sửa một dòng code nào.

### 2.2. Hệ Thống Đỡ Đòn, Phản Đòn & Né (`Guard, Perfect Parry & Dodge I-Frames`)
1. **Đỡ Đòn Thường (`STATE_GUARD`):**
   * Khi giữ nút `GUARD`, nhân vật giơ vũ khí/khiên phòng thủ: giảm `70%` sát thương nhận vào và trừ lượng Thể lực (`Stamina`) tỷ lệ thuận với lực đánh của địch. Nếu cạn Thể lực sẽ rơi vào trạng thái phá thế (`STATE_STAGGER`).
2. **Phản Đòn Chuẩn Thời Điểm (`Perfect Parry`):**
   * Khi vừa bấm nút `GUARD` trong cửa sổ **`0.15s`** trước thời điểm `Hitbox` của địch chạm tới (`_guard_elapsed <= 0.15`):
   * Vô hiệu hóa **`100%` sát thương** và không mất Thể lực.
   * Kích hoạt `Hit-Stop` (`0.05s`), phát hiệu ứng tóe lửa vàng từ `VFXPool`, làm kẻ tấn công bị choáng (`STATE_STAGGER`) và chuyển nút Đánh thường thành đòn phản công chí mạng (`counter_skill_id`) trong `1.5s`.
3. **Né Tránh (`STATE_DODGE`):**
   * Lướt nhanh theo hướng Joystick trong `0.28s` (tốn `20 Stamina`), kích hoạt **Bất Tử Tạm Thời (`Invulnerability Frames`)** trong `0.22s` đầu tiên (bỏ qua mọi `Hitbox` va chạm).

### 2.3. Hệ Thống Trạng Thái Bất Lợi (`Modular Status Effect System`)
* Mọi hiệu ứng (`BURN` - Thiêu đốt, `FREEZE` - Đóng băng, `STUN` - Choáng, `POISON` - Trúng độc, `ARMOR_BREAK` - Phá giáp) được quản lý qua các đối tượng tái sử dụng `StatusEffectInstance` gắn trên `CombatActor`:
  * **`duration_sec`:** Tổng thời gian tồn tại của hiệu ứng.
  * **`tick_interval_sec`:** Chu kỳ kích hoạt sát thương định kỳ (ví dụ mỗi `1.0s` rút máu 1 lần đối với `BURN`/`POISON`).
  * **`stat_modifiers`:** Bảng điều chỉnh chỉ số động (ví dụ `FREEZE` giảm `50%` tốc độ di chuyển & tốc độ đánh; `ARMOR_BREAK` giảm `30%` phòng thủ).
  * **`stack_policy`:** Quy tắc xử lý khi dính trùng hiệu ứng (`REFRESH_DURATION` - làm mới thời gian, hoặc `STACK_INTENSITY` - cộng dồn tầng sát thương tối đa 5 tầng).

---

## 3. TRÍ TUỆ NHÂN TẠO KẺ ĐỊCH (`ENEMY AI FSM`) & HỆ THỐNG RƠI ĐỒ

1. **Máy Trạng Thái Quái Vật (`EnemyBrain`):**
   * `AI_IDLE_PATROL`: Đi tuần ngẫu nhiên quanh điểm neo (`spawn_anchor`) trong bán kính `8.0m`.
   * `AI_PURSUIT`: Phát hiện Player trong tầm nhìn (`14.0m`) -> Tiếp cận đến tầm đánh (`attack_range`). Nếu Player chạy xa hơn `24.0m` (`leash_radius`), ngừng đuổi, chạy về điểm neo và hồi đầy HP.
   * `AI_TELEGRAPH_ATTACK`: Trước khi tung đòn đánh nguy hiểm, bật tín hiệu cảnh báo nháy đỏ trên vũ khí trong `0.35s` để người chơi kịp quan sát và bấm nút Phản đòn (`Parry`) hoặc Né (`Dodge`).
2. **Vật Phẩm Rơi (`LootDrop`):**
   * Lấy từ `ActorPool`, tự động bật lực hút bay về phía Player khi khoảng cách `< 3.5m`. Khi chạm Player: cộng vào túi đồ trên RAM, ghi nối tiếp ngay 1 bản ghi vào `BinaryWalStorage` (`active.wal`), phát âm thanh từ `AudioPool` và trả về `ActorPool`.


================================================================================
# 06. 3-TIER SMART CULLING, MULTIMESH & MOBILE SHADERS
**DOCUMENT ID:** `DOC-06` | **MODULE PATHS:** `res://source/engine/spatial/`, `source/engine/rendering/`, `content/shaders/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc tối ưu hóa kết xuất (Rendering Optimization) cho GPU Mobile (Adreno, Mali, Apple GPU). Mọi thực thể, địa hình, thực vật và hiệu ứng phải vận hành qua **Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng (3-Tier Culling)** để không bao giờ lãng phí sức mạnh GPU/CPU vẽ các vật thể nằm sau lưng Camera hoặc bị che khuất sau núi/tường, kết hợp **Quản Lý MultiMesh Tự Động (GPU Instancing)** và **Biên Dịch Trước Shader (`PSOPrewarmer`)**.

---

## 1. HỆ THỐNG ẨN/HIỆN THÔNG MINH 3 TẦNG (3-TIER SMART CULLING)

Để tối đa hóa tốc độ khung hình trên thiết bị di động, hệ thống kết hợp đồng thời 3 lớp lọc hiển thị từ thô đến tinh:

### 1.1. Tầng 1 — Lọc Bán Kính Lưới Tọa Độ (`SpatialCullingSubsystem` — Ô lưới `32.0m x 32.0m`)
* **Bản Chất Chunk:** Ô lưới `32.0m x 32.0m` chỉ là vùng tọa độ ảo lọc Bật/Tắt hiển thị quanh Player, **tuyệt đối không phải là bản đồ `.tscn` chia nhỏ**.
* **Giới Hạn Bán Kính Động (`Dynamic Max Render Distance`):**
  * Giá trị tối thiểu: **`1` Chunk (`32m`)** dành cho thiết bị cấu hình yếu.
  * Giá trị tối đa: Tự động tính theo bán kính thực tế của Vùng bản đồ hiện tại (`ceil(region_radius / 32.0)`), với **ngưỡng trần an toàn phần cứng tối đa là `16` Chunks (`512m` bán kính / hơn `1km` đường kính)** để không bao giờ gây tràn RAM (OOM) trên điện thoại.
  * **HLOD Chân Trời (`Distant Landmark Proxy`):** Đối với các ngọn núi khổng lồ hoặc tháp cao nằm xa hơn `512m` (ngoài tầm của Chunk), sử dụng các mô hình siêu nhẹ (`HLOD` dưới 300 đa giác) luôn hiển thị ở đường chân trời để tạo cảm giác thế giới rộng vô tận mà không tốn RAM hay Draw Call.
* **Đồng Bộ Sương Mù (`EnvironmentFX`):** Tự động điều chỉnh `Environment.fog_depth_end = float(active_chunks) * 32.0` để che phủ mượt mà ranh giới bật/tắt hiển thị.

### 1.2. Tầng 2 — Tự Động Ẩn Vật Thể Nằm Sau Lưng Camera (`Frustum & Back-Camera Culling`)
* Ngoài việc GPU C++ tự bỏ qua các đa giác ngoài khung nhìn, các cụm đối tượng động, Props và Quái vật đều gắn **`VisibleOnScreenNotifier3D`** (kèm hộp bao `AABB` chuẩn xác).
* **Khi vật thể trượt ra sau lưng Camera hoặc ra khỏi mép màn hình (`screen_exited`):**
  * Tắt ngay cập nhật hoạt ảnh xương (`AnimationTree.active = false`).
  * Hạ tần suất cập nhật AI từ `60Hz` xuống **`5Hz`** (chỉ tính toán vị trí di chuyển cơ bản).
  * Tắt các hiệu ứng hạt phụ trợ trên người thực thể đó.
* **Khi vật thể quay lại khung hình (`screen_entered`):** Khôi phục ngay lập tức `AnimationTree.active = true` và AI `60Hz` ở khung hình hiện tại.

### 1.3. Tầng 3 — Tự Động Ẩn Vật Thể Bị Che Khuất Phía Trước (`Occlusion Culling`)
* Kích hoạt `rendering/occlusion_culling/use_occlusion_culling = true` trong `project.godot`.
* Lồng ghép các nút **`OccluderInstance3D`** (dùng hình khối đơn giản `BoxOccluder3D` / `PolygonOccluder3D`) bên trong các vách núi, tường thành, tòa nhà lớn.
* Khi một ngôi làng, rương báu hoặc đàn quái nằm phía sau ngọn núi hoặc bức tường (dù đang ở ngay phía trước hướng nhìn của Camera), GPU tự động loại bỏ 100% lệnh vẽ (Draw Calls) của chúng.

---

## 2. HỆ THỐNG QUẢN LÝ `MULTIMESH` TỰ ĐỘNG (`GPU INSTANCING`)

### 2.1. Rải Cảnh Quan & Địa Hình Tự Động (`ProceduralMultiMeshScatter`)
* Thay vì đặt hàng ngàn nút `MeshInstance3D` riêng lẻ, toàn bộ cây cối, bụi cỏ, đá vụn, chi tiết địa hình lặp lại được gom vào các **`MultiMeshInstance3D`** phân theo từng ô lưới `32.0m x 32.0m`.
* **Cơ Chế Sinh Tự Động Theo Quy Tắc:**
  * Đọc dữ liệu bề mặt địa hình (độ cao `Y` và vector pháp tuyến `Normal`).
  * Tự động phân bổ mật độ và loại vật thể: rải cỏ ở vùng đất bằng phẳng (`normal.y > 0.85`), rải đá vụn ở vách dốc (`normal.y <= 0.85`), tự động xoay ngẫu nhiên quanh trục `Y` và biến thiên kích thước (`0.8x` – `1.25x`).
  * Cho phép hiển thị hàng ngàn vật thể chỉ với **1 Draw Call duy nhất** cho mỗi loại Mesh.

### 2.2. Quản Lý Đàn Quái Vật Số Lượng Lớn Bằng `MultiMesh` (`SwarmMultiMeshController`)
* **Phân Tầng Thực Thể Chiến Đấu:**
  * **Quái tinh anh / Boss / Quái cận chiến gần Player (tối đa 25 con):** Sử dụng `CombatActor` từ `ActorPool` với Skeleton và Hitbox đầy đủ.
  * **Bầy sinh vật / Đàn quái số lượng lớn (50 – 200 con):** Sử dụng `MultiMeshInstance3D` kết hợp kỹ thuật **Vertex Animation Texture (VAT)** trong Shader. Toàn bộ chuyển động chạy, gầm, vung vuốt của hàng trăm con quái được tính toán trực tiếp trên GPU thông qua `instance_custom` data (`frame_offset`, `anim_state`), chỉ tốn **1 Draw Call duy nhất** trên toàn màn hình.

---

## 3. BIÊN DỊCH TRƯỚC SHADER (`PSOPrewarmer`) & 3 SHADERS MOBILE

### 3.1. `PSOPrewarmer` (`res://source/engine/rendering/pso_prewarmer.gd`)
* Tại màn hình khởi động (`BootScreen`), khởi tạo tạm các `QuadMesh` ẩn ngoài tầm nhìn (`Vector3(0.0, -500.0, 0.0)`), gán toàn bộ `Material` chứa `.gdshader` lên và render qua **2 khung hình** để ép GPU Driver biên dịch sẵn 100% mã máy Shader, loại bỏ hoàn toàn hiện tượng giật khung hình khi xuất chiêu lần đầu.

### 3.2. Đặc Tả 3 Shaders Cốt Lõi (`res://content/shaders/`)
1. **`toon_mobile.gdshader`:** Cel-shading 2 nấc (`smoothstep`) + Rim Light + `instance uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;` để nháy trắng từng thực thể khi trúng đòn mà không phá vỡ GPU Batching.
2. **`vegetation_wind.gdshader`:** Dịch chuyển đỉnh lá cây/cỏ ngay tại Vertex Shader bằng sóng `sin` kết hợp tham số toàn cục `global uniform float wind_strength;` và `global uniform vec2 wind_direction;`.
3. **`stylized_water.gdshader`:** Cuộn 2 lớp Normal Map chéo hướng kết hợp `DEPTH_TEXTURE` để tự động tạo dải bọt trắng tại mép bờ tiếp xúc với đá và địa hình, tuyệt đối không dùng SSR nặng máy.


================================================================================
# 07. MOBILE UI/UX, 3-TAB INVENTORY & FULL AAA SETTINGS
**DOCUMENT ID:** `DOC-07` | **MODULE PATH:** `res://source/gameplay/interface/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`, `DOC-04`, `DOC-05`, `DOC-06`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định chi tiết kiến trúc giao diện người dùng (UI/UX/HUD) đạt chuẩn thương mại Mobile 2026–2027 (kết hợp sự trực quan của **PUBG Mobile** và tính thẩm mỹ gọn gàng của **Genshin Impact / Zenless Zone Zero**). Nghiêm cấm làm giao diện sơ sài. Toàn bộ UI phải tự động co giãn theo vùng an toàn màn hình tai thỏ/nốt ruồi (`DisplayServer.get_display_safe_area()`).

---

## 1. GIAO DIỆN CHIẾN ĐẤU (`COMBAT HUD` & `TOUCH RIG`)

### 1.1. Bố Cục HUD Tối Giản Neo Viền (`combat_hud.tscn`)
* **Góc Trên Bên Trái (Cụm Sinh Lực & Trạng Thái):**
  * Thanh HP và Thể lực (`Stamina`) thiết kế dạng thanh mảnh sắc nét, có hiệu ứng tụt máu trễ (Delayed Damage Bar) màu đỏ cam.
  * Hàng biểu tượng Trạng thái bất lợi/Buff (`StatusEffectIcons`) tự động xếp ngang bên dưới thanh Thể lực kèm đồng hồ đếm ngược hình tròn.
* **Góc Trên Bên Phải (Cụm Điều Hướng & Hệ Thống):**
  * **Minimap Tròn:** Hiển thị địa hình thu nhỏ, chấm đỏ vị trí kẻ địch, biểu tượng rương/nhiệm vụ và nón góc nhìn của Camera.
  * **Thanh Nút Nhanh:** Nút mở **Balo 3-Tab** (phím tắt `Tab` / `B`), nút **Bản đồ lớn**, nút **Nhiệm vụ**, nút **Cài đặt (Settings)** và nút **Tạm dừng**.
* **Trung Tâm Màn Hình (`FloatingUIPool`):**
  * Hiển thị số sát thương bay lên, chữ *"CHÍ MẠNG"* / *"PHẢN ĐÒN"* / *"MIỄN NHIỄM"* sử dụng bể cấp phát tĩnh `35` nhãn 2D (`0` cấp phát rác).

### 1.2. Hệ Thống Điều Khiển Cảm Ứng (`touch_rig.gd`)
* **Nửa Trái Màn Hình — Joystick Đa Chế Độ (`Floating` / `Fixed`):**
  * Mặc định là **Floating** (chạm bất kỳ điểm nào ở nửa trái màn hình sẽ đặt tâm Joystick ngay dưới đầu ngón tay cái); hỗ trợ chuyển sang **Fixed** (cố định góc dưới trái) trong Settings.
  * Tích hợp tính năng **Tự Động Chạy Nhanh (Sprint Lock)** khi kéo ngón tay kịch lên trên và giữ 1 giây (chuẩn PUBG Mobile).
* **Nửa Phải Màn Hình — Cụm Nút Hành Động Hình Cánh Cung & Bàn Rê Camera:**
  * Nút **Đánh Thường (`ATTACK`)** kích thước lớn ở góc dưới cùng bên phải.
  * **3 Nút Kỹ Năng (`SKILL_1`, `SKILL_2`, `SKILL_3`)** + **1 Nút Né/Lướt (`DODGE`)** + **1 Nút Đỡ/Phản Đòn (`GUARD/PARRY`)** xếp theo đường cung công thái học quanh ngón cái phải.
  * Toàn bộ vùng trống phía trên cụm nút hành động đóng vai trò bàn rê cảm ứng đa điểm để vuốt xoay góc nhìn `ActionCamera` mượt mà ngay cả khi đang giữ nút đánh.

### 1.3. Thuật Toán Khóa Mục Tiêu Thông Minh (`Directional Auto Lock-on %`)
* Giải quyết triệt để lỗi "kẹt mục tiêu" khi có nhiều quái đứng cạnh nhau:
  * Tính điểm ưu tiên cho từng kẻ địch trong tầm đánh dựa trên **hướng ngón cái đang kéo trên Joystick** kết hợp khoảng cách:
    `Score = (dot(joystick_dir_3d, dir_to_enemy) * 0.7) + ((1.0 - dist / max_range) * 0.3)`
  * Áp dụng thanh trượt **Mức Độ Hỗ Trợ Lock-on (`0%` -> `100%`)**:
    * **`0%`:** Tắt hoàn toàn, nhân vật đánh thẳng theo hướng Joystick.
    * **`1% – 99%` (Mặc định `65%`):** Chỉ hỗ trợ xoay hướng đánh trong hình nón `±45°` phía trước hướng điều khiển. Nếu người chơi kéo Joystick quay ngược lại để bỏ chạy hoặc đổi mục tiêu bên cạnh, hệ thống nhả khóa ngay lập tức.
    * **`100%` (Hard Lock):** Khóa cứng mục tiêu và xoay Camera bám theo cho đến khi quái chết hoặc bấm nút chuyển mục tiêu.

---

## 2. MÀN HÌNH NHÂN VẬT & BALO 3-TAB CHUẨN PUBG MOBILE (`character_inventory_overlay.tscn`)

Mở bằng nút Balo trên HUD, thiết kế dạng cửa sổ toàn màn hình chia cột với **3 Tab chuyển đổi tức thì** ở thanh điều hướng:

1. **Tab 1 — Trang Bị & Nhân Vật (`Loadout & Character Stats`):**
   * **Trung Tâm:** Sân khấu 3D hiển thị trực tiếp mô hình nhân vật đang mặc vũ khí và giáp hiện tại, cho phép vuốt ngón tay xoay 360 độ.
   * **Hai Bên Nhân Vật:** 8 Ô Trang Bị (*Vũ khí chính, Vũ khí phụ, Mũ, Áo giáp, Găng tay, Giày, Nhẫn 1, Nhẫn 2*). Chạm vào ô trống tự động lọc các món đồ tương ứng.
   * **Cột Phải:** Bảng chỉ số chiến đấu (HP, Thể lực, Tấn công, Phòng thủ, Tỷ lệ Bạo kích, Sát thương Bạo kích, Kháng nguyên tố) kèm nút mở rộng xem toàn bộ chỉ số ẩn.
2. **Tab 2 — Balo / Kho Đồ (`Backpack & Storage`):**
   * **Bộ Lọc Nhanh:** *Tất cả / Vũ khí / Trang bị / Tiêu hao / Nguyên liệu*, kèm thanh hiển thị sức chứa (`45 / 100`).
   * **Lưới Vật Phẩm:** Hiển thị biểu tượng, khung viền màu theo độ hiếm (Trắng, Lục, Lam, Tím, Vàng) và số lượng.
   * **Khung Chi Tiết Bên Phải:** Tên món đồ (từ `.po`), chỉ số cộng thêm, cụm nút hành động (**Trang Bị / Sử Dụng / Cường Hóa / Vứt Bỏ**) và nút **Xem Truyền Thuyết (Lore)** (tải tệp `.bbcode` theo yêu cầu, đóng bảng là giải phóng RAM).
3. **Tab 3 — Kỹ Năng & Thiên Phú (`Skills & Mastery`):**
   * Danh sách toàn bộ kỹ năng chủ động và bị động, xem mô tả chi tiết, thời gian hồi chiêu, nâng cấp cấp độ kỹ năng và kéo thả gán vào 3 ô kỹ năng ngoài HUD.

---

## 3. FULL BỘ CÀI ĐẶT CHUẨN GENSHIN IMPACT + PUBG MOBILE (`settings_panel.tscn`)

Lưu toàn bộ vào `user://config/preferences.cfg` và áp dụng ngay lập tức khi thay đổi:

### Tab 1: Đồ Họa (`Graphics`)
1. **Cấu Hình Tổng Thể (`Quality Presets`):** *Mượt (Tiết kiệm pin) / Cân bằng / HD (Cao) / Cực đại / Tùy chỉnh*.
2. **Tốc Độ Khung Hình (`Frame Rate`):** `30 FPS` / `60 FPS` / `90 FPS` / `120 FPS` (tự động ẩn các mức vượt quá tần số quét tối đa của màn hình thiết bị).
3. **Độ Phân Giải 3D (`Render Scale`):** `60% (Thấp)` / `75% (Trung bình)` / `90% (Cao)` / `100% (Gốc)` (sử dụng `Viewport.SCALING_3D_MODE_BILINEAR`).
4. **Khử Răng Cưa (`Anti-Aliasing`):** `Tắt (Off)` / `FXAA` / `MSAA 2x` / `MSAA 4x`. *(Ghi chú: Cấm MSAA 8x vì không hỗ trợ/gây tràn Tile Memory trên GPU Mobile)*.
5. **Đổ Bóng (`Shadows`):** `Tắt (Off)` / `Thấp (1024)` / `Trung bình (2048)` / `Cao (4096)`.
6. **Khoảng Cách Hiển Thị Thế Giới (`Chunk Render Distance`):** Thanh trượt từ **`1` Chunk (`32m`)** đến **`Max World Chunks`** (tự động tính theo kích thước bản đồ hiện tại, trần an toàn tối đa **`16` Chunks = `512m` bán kính**). Cập nhật tức thì `SpatialCullingSubsystem` và khoảng cách sương mù.
7. **Chất Lượng Hiệu Ứng (`VFX Quality`):** `Tắt (Off)` / `Thấp (Low)` / `Trung bình (Medium)` / `Cao (High)` (điều chỉnh trực tiếp ngân sách của `VFXPool`).
8. **Độ Sáng Màn Hình (`Brightness`):** Thanh trượt `0.7` – `1.3`.
9. **Tự Động Giảm Độ Phân Giải Khi Nóng Máy (`Dynamic Resolution Scaling`):** `Bật / Tắt`.

### Tab 2: Điều Khiển & Chiến Đấu (`Controls & Combat`)
1. **Chế Độ Joystick:** *Tự do (Floating)* / *Cố định (Fixed)*.
2. **Độ Nhạy Xoay Camera (`Camera Sensitivity`):** Thanh trượt `20%` – `200%`.
3. **Mức Độ Hỗ Trợ Khóa Mục Tiêu (`Auto Lock-on Assist`):** Thanh trượt `0%` (Tắt) – `100%` (Khóa cứng), mặc định `65%`.
4. **Tốc Độ Xoay Camera Hỗ Trợ (`Combat Camera Assist Speed`):** Thanh trượt `0%` – `100%`.
5. **Tùy Chỉnh Bố Cục Nút HUD (`Customize Layout`):** Mở chế độ kéo thả vị trí, phóng to/thu nhỏ và chỉnh độ trong suốt của từng nút bấm trên màn hình (chuẩn PUBG Mobile).

### Tab 3: Âm Thanh (`Audio`)
1. **Âm Lượng Tổng (`Master Volume`):** `0% – 100%`.
2. **Nhạc Nền (`BGM Volume`):** `0% – 100%`.
3. **Hiệu Ứng Chiến Đấu (`SFX Volume`):** `0% – 100%`.
4. **Giọng Nói / Hội Thoại (`Voice Volume`):** `0% – 100%`.
5. **Âm Thanh Phản Hồi Giao Diện (`UI Click SFX`):** `Bật / Tắt`.

### Tab 4: Ngôn Ngữ & Hệ Thống (`Language & System`)
1. **Ngôn Ngữ Hiển Thị:** Tiếng Việt / English (tải lại tệp `.po` ngay lập tức).
2. **Quản Lý Dữ Liệu & Cập Nhật:** Hiển thị phiên bản Patch hiện tại, nút *Kiểm tra bản cập nhật*, nút *Dọn bộ nhớ đệm (`user://cache/`)*.
3. **Thoát Trò Chơi An Toàn (`Save & Exit Game`):** Kích hoạt quy trình lưu tuần tự 4 bước qua `PlatformSubsystem` và đóng ứng dụng.


================================================================================
# 08. PROJECT STRUCTURE, BUILD PIPELINE & AI EXECUTION WORKFLOW
**DOCUMENT ID:** `DOC-08` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **DEPENDENCIES:** `DOC-01` -> `DOC-07`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này cung cấp bản đồ cây thư mục đầy đủ nhất của dự án (`res://`), tệp cấu hình `project.godot` chuẩn xác (chỉ 1 Autoload `GameEngine` duy nhất), lộ trình xây dựng từng bước từ lõi ra ngoài (Bottom-Up Build Order 7 Milestones) và quy trình kiểm thử QA bắt buộc trước khi xuất bản lên Android/iOS.

---

## 1. BẢN ĐỒ CÂY THƯ MỤC ĐẦY ĐỦ CỦA DỰ ÁN (`res://`)

```text
res://
├── llms.txt                                     [Bản đồ chỉ mục gốc để AI quét toàn bộ Repo]
├── project.godot                                [Cấu hình chuẩn Mobile: 60Hz Physics, GLES3/Mobile, 1 Autoload]
├── .github/
│   └── workflows/
│       └── build-ai-context.yml                 [GitHub Action tự động gộp docs/0*.md -> AI_FULL_CONTEXT.md]
│
├── docs/                                        [BỘ 8 TÀI LIỆU KIẾN TRÚC CHUẨN STUDIO AAA]
│   ├── AI_FULL_CONTEXT.md                       (Tệp gộp tự động toàn bộ 8 tài liệu cho AI đọc 1 lần)
│   ├── 01_CORE_ENGINE_AND_SUBSYSTEMS.md         (1 Autoload GameEngine, EngineSubsystem, 60Hz Physics/120Hz Render)
│   ├── 02_MEMORY_ARCHITECTURE_AND_POOLS.md      (2 Tầng Bộ Nhớ chống OOM máy 4GB & 4 Bể đối tượng chuyên biệt)
│   ├── 03_LOCAL_LEVELDB_PERSISTENCE.md          (Lưu trữ cục bộ LevelDB: MemTable + WAL CRC32 + ZSTD & user://)
│   ├── 04_LIVEOPS_CDN_AND_LOCALIZATION.md       (Hot-Update Fail-Safe Cloudflare/GitHub & Đa ngôn ngữ .po/.bbcode)
│   ├── 05_GAMELOOP_AND_DATA_DRIVEN_COMBAT.md    (Master GameLoop, Combo Graph, Block/Parry, Status Effects & AI)
│   ├── 06_WORLD_CULLING_MULTIMESH_AND_SHADERS.md (Culling 3 tầng, Quản lý MultiMesh tự động, PSOPrewarmer & Shaders)
│   ├── 07_MOBILE_UI_UX_AND_FULL_SETTINGS.md     (Giao diện 2026-2027, Balo 3-Tab PUBG, Lock-on % & Full Settings)
│   └── 08_PROJECT_STRUCTURE_AND_BUILD_PIPELINE.md (Cây thư mục, project.godot, Lộ trình Build 7 Milestones & QA)
│
├── content/                                     [TẦNG 3: NỘI DUNG GAME, NGHỆ THUẬT & DỮ LIỆU TĨNH]
│   ├── art/
│   │   ├── characters/                          (Mesh, Skeleton, AnimationTree của Player & Mobs)
│   │   ├── environments/                        (Mesh địa hình liên tục, kiến trúc, đá, Occluders, HLOD)
│   │   ├── vegetation/                          (Mesh cây, cỏ tối ưu cho MultiMeshInstance3D)
│   │   ├── items/                               (Mesh vũ khí, vật phẩm rơi 3D, icon trang bị 2D)
│   │   └── liquids/                             (Normal map, texture mặt nước & dung nham)
│   ├── vfx/                                     (Particle textures, mesh trails, impact decals)
│   ├── shaders/
│   │   ├── toon_mobile.gdshader                 (Cel-shading 2 nấc + Rim Light + Instance Hit Flash)
│   │   ├── vegetation_wind.gdshader             (Vertex displacement gió theo global parameter)
│   │   └── stylized_water.gdshader              (Dual-layer normal scroll + depth shore foam)
│   ├── audio/                                   (BGM nén OGG, SFX chiến đấu nén WAV/OGG)
│   ├── fonts/                                   (Font chữ hỗ trợ đầy đủ tiếng Việt & đa ngôn ngữ)
│   ├── schemas/
│   │   ├── live_ops_config.json                 (Công tắc Bật/Tắt Hot-Update & URL Web/CDN tách biệt)
│   │   ├── items.json                           (Thông số vũ khí, trang bị, vật phẩm tiêu hao)
│   │   ├── skills.json                          (Combo Graph, Frame Data, Parry, VFX ID, Status Effect ID)
│   │   ├── status_effects.json                  (Định nghĩa Burn, Freeze, Stun, Poison, Armor Break)
│   │   ├── actors.json                          (Chỉ số HP, tốc độ, tầm nhìn AI, bảng tỷ lệ rơi đồ)
│   │   └── quality_tiers.json                   (Preset đồ họa: Mượt / Cân bằng / HD / Cực đại)
│   └── locales/
│       ├── vi/
│       │   ├── strings/
│       │   │   ├── ui_hud.po                    (Văn bản giao diện, nút bấm, cài đặt - viết thuần text)
│       │   │   └── catalog.po                   (Tên ngắn vật phẩm, kỹ năng, quái vật)
│       │   └── lore/                            (Văn bản dài load theo yêu cầu, không chiếm RAM)
│       │       ├── items/
│       │       │   └── sword_origin.bbcode
│       │       └── quests/
│       │           └── chapter_01.bbcode
│       └── en/
│           ├── strings/
│           │   ├── ui_hud.po
│           │   └── catalog.po
│           └── lore/
│               └── ...
│
└── source/                                      [MÃ NGUỒN PHÂN TÁCH ENGINE FRAMEWORK VS GAMEPLAY]
    ├── engine/                                  [TẦNG 1: CORE FRAMEWORK TÁI SỬ DỤNG 100%]
    │   ├── core/
    │   │   ├── game_engine.gd                   (Autoload DUY NHẤT: Quản lý vòng đời các EngineSubsystem)
    │   │   ├── engine_subsystem.gd              (Lớp cơ sở trừu tượng cho mọi hệ thống con)
    │   │   ├── signal_subsystem.gd              (Kênh tín hiệu nội bộ 0 cấp phát rác)
    │   │   ├── config_subsystem.gd              (Quản lý user://config/preferences.cfg & Graphics/Audio)
    │   │   ├── platform_subsystem.gd            (Xử lý Mobile Suspend khi ẩn app vs Graceful Shutdown)
    │   │   └── audio_pool.gd                    (Bể tái sử dụng AudioStreamPlayer3D & Priority Stealing)
    │   ├── memory/
    │   │   └── memory_subsystem.gd              (Giám sát RAM, chuyển Vùng an toàn & Dynamic Resolution)
    │   ├── storage/
    │   │   ├── binary_wal_storage.gd            (Lõi LevelDB: MemTable + WAL CRC32 + ZSTD Atomic Write)
    │   │   └── save_subsystem.gd                (Quản lý Profile & WorldDelta Save, Backup & khôi phục lỗi)
    │   ├── live_ops/
    │   │   ├── live_ops_subsystem.gd            (Fail-Safe Hot-Update: Tắt/bật được, Rolling Single .pck)
    │   │   └── portal_bridge.gd                 (Mở trang Giới thiệu/Wiki/Hướng dẫn từ URL trong config)
    │   ├── rendering/
    │   │   ├── pso_prewarmer.gd                 (Biên dịch trước 100% Shaders lúc Boot chống giật khung hình)
    │   │   ├── vfx_pool.gd                      (Bể tái sử dụng Particles/Trails với cơ chế Ring-Buffer)
    │   │   ├── environment_fx.gd                (Điều khiển gió, sóng nước, sương mù tầm xa)
    │   │   └── procedural_multimesh_scatter.gd  (Rải cây/cỏ/đá tự động vào MultiMeshInstance3D theo địa hình)
    │   └── spatial/
    │       └── spatial_culling_subsystem.gd     (Lưới tọa độ ảo 32x32m lọc Bật/Tắt hiển thị quanh Player)
    │
    ├── gameplay/                                [TẦNG 2: LÕI GAMEPLAY ACTION-RPG]
    │   ├── data/
    │   │   ├── catalog_subsystem.gd             (Kho dữ liệu tĩnh O(1) đọc từ schemas/*.json)
    │   │   └── locale_subsystem.gd              (Nạp .po vào TranslationServer & đọc .bbcode theo yêu cầu)
    │   ├── world/
    │   │   ├── world_state.gd                   (Nguồn chân lý duy nhất giữ toàn bộ trạng thái thế giới)
    │   │   └── region_01_valley.tscn            (Bản đồ vùng liên tục chứa Mesh, MultiMesh, Occluders, HLOD)
    │   ├── combat/
    │   │   ├── master_game_loop.gd              (Điều phối _physics_process 60Hz, Input Buffer, Hit-Stop)
    │   │   ├── combat_formulas.gd               (Công thức sát thương, chí mạng, giảm giáp - static func)
    │   │   ├── status_effect_instance.gd        (Đối tượng hiệu ứng bất lợi: Burn, Freeze, Stun, Poison)
    │   │   └── actor_pool.gd                    (Bể đối tượng chuyên biệt cho Quái vật & Vật phẩm rơi)
    │   ├── actors/
    │   │   ├── action_camera.gd                 (Camera góc nhìn thứ 3, Directional Lock-on %, SpringArm)
    │   │   ├── combat_actor.gd                  (FSM 6 trạng thái, Combo Graph, Block/Parry, Back-Camera Culling)
    │   │   ├── enemy_brain.gd                   (AI FSM: Patrol, Pursuit, Telegraph Attack, 5Hz off-screen)
    │   │   ├── swarm_multimesh_controller.gd    (Quản lý đàn quái số lượng lớn bằng GPU VAT MultiMesh)
    │   │   └── loot_drop.gd                     (Vật phẩm rơi tự hút về phía người chơi)
    │   ├── progression/
    │   │   └── player_progression_model.gd      (Chỉ số nhân vật, 8 ô trang bị, túi đồ, nâng cấp kỹ năng)
    │   └── interface/
    │       ├── boot_screen.tscn/.gd             (Màn hình Loading 6 pha nạp RAM & biên dịch Shader)
    │       ├── shutdown_screen.tscn/.gd         (Lớp phủ khóa màn hình chờ lưu xong khi thoát game)
    │       ├── combat_hud.tscn/.gd              (HUD Mobile 2026-2027: Minimap, HP mảnh, Nút hình quạt)
    │       ├── touch_rig.gd                     (Joystick Floating/Fixed, Sprint Lock & Bàn rê Camera)
    │       ├── floating_ui_pool.gd              (Bể tái sử dụng nhãn số sát thương 2D)
    │       ├── character_inventory_overlay.tscn/.gd (Màn hình Nhân vật & Balo 3-Tab chuẩn PUBG Mobile)
    │       ├── lore_reader_modal.tscn/.gd       (Khung đọc truyền thuyết .bbcode tải theo yêu cầu)
    │       └── settings_panel.tscn/.gd          (Full Bộ Cài Đặt 4 Tab chuẩn Genshin Impact + PUBG Mobile)
    │
    └── main.tscn/.gd                            [ĐIỂM KHỞI CHẠY DUY NHẤT CỦA TRÒ CHƠI]
```

---

## 2. TỆP CẤU HÌNH `project.godot` CHUẨN STUDIO AAA

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameEngine="*res://source/engine/core/game_engine.gd"

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6

[input_devices]
pointing/emulate_touch_from_mouse=true

[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
common/physics_interpolation=true

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
occlusion_culling/use_occlusion_culling=true
shadows/directional_shadow/size=2048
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

## 3. LỘ TRÌNH SINH CODE 7 MILESTONES (BOTTOM-UP BUILD ORDER)

AI phải triển khai mã nguồn theo đúng trình tự 7 giai đoạn từ tầng lõi dưới cùng lên tầng giao diện trên cùng:
1. Milestone 1 — Core Engine & Subsystems (source/engine/core/ & project.godot):
	• engine_subsystem.gd, game_engine.gd (Autoload duy nhất), signal_subsystem.gd, config_subsystem.gd, platform_subsystem.gd, audio_pool.gd, memory_subsystem.gd.
2. Milestone 2 — LevelDB Persistence & LiveOps CDN (source/engine/storage/ & live_ops/):
	• binary_wal_storage.gd, save_subsystem.gd, live_ops_subsystem.gd, portal_bridge.gd, cùng tệp mẫu live_ops_config.json.
3. Milestone 3 — 3-Tier Culling, MultiMesh & Mobile Shaders (source/engine/spatial/, rendering/ & content/shaders/):
	• toon_mobile.gdshader, vegetation_wind.gdshader, stylized_water.gdshader, pso_prewarmer.gd, vfx_pool.gd, environment_fx.gd, procedural_multimesh_scatter.gd, spatial_culling_subsystem.gd.
4. Milestone 4 — Data Catalog, 2-Tier Localization & World State (source/gameplay/data/ & world/):
	• catalog_subsystem.gd, locale_subsystem.gd, world_state.gd, cùng dữ liệu mẫu skills.json, items.json, actors.json, status_effects.json, ui_hud.po, sword_origin.bbcode.
5. Milestone 5 — Data-Driven Combat 60Hz & AI (source/gameplay/combat/ & actors/):
	• combat_formulas.gd, status_effect_instance.gd, master_game_loop.gd, actor_pool.gd, combat_actor.gd, enemy_brain.gd, swarm_multimesh_controller.gd, action_camera.gd, loot_drop.gd.
6. Milestone 6 — Character Progression & 3-Tab Inventory (source/gameplay/progression/ & interface/):
	• player_progression_model.gd, character_inventory_overlay.gd, lore_reader_modal.gd.
7. Milestone 7 — Combat HUD, Full Settings & Entry Point (source/gameplay/interface/ & main.gd):
	• boot_screen.gd, shutdown_screen.gd, floating_ui_pool.gd, touch_rig.gd, combat_hud.gd, settings_panel.gd, main.gd.

4. DANH SÁCH KIỂM THỬ NGHIỆM THU BẮT BUỘC (PRODUCTION QA CHECKLIST)

1. Kiểm tra 1 Autoload & Zero-Runtime-Allocation: Xác nhận trong project.godot chỉ có duy nhất GameEngine. Chạy Profiler trong lúc giao tranh 25 quái vật + 40 VFX; xác nhận Object Count không tăng sau màn hình BootScreen.
2. Kiểm tra RAM trên thiết bị 4GB & Chuyển Vùng: Xác nhận tổng RAM ổn định dưới 900MB, khi chuyển sang Vùng 2, bộ nhớ Vùng 1 được giải phóng sạch sẽ trước khi nạp Vùng 2.
3. Kiểm tra Culling 3 Tầng: Quay lưng Camera lại phía đàn quái và cảnh vật -> Xác nhận VisibleOnScreenNotifier3D hạ AI xuống 5Hz và tắt AnimationTree; đứng sau núi -> Xác nhận OccluderInstance3D cắt giảm Draw Calls.
4. Kiểm tra Vòng Đời Mobile: Nhấn nút Home -> Xác nhận game tạm dừng ngay, ghi Checkpoint Save xuống .sst, quay lại app tiếp tục ngay lập tức (0s loading). Nhấn Thoát Game -> Xác nhận ShutdownScreen khóa màn hình chạy đủ 4 bước rồi mới thoát ứng dụng.
5. Kiểm tra Chiến Đấu & Settings: Kiểm tra Combo Graph (thêm/bớt số hit chỉ bằng file JSON), Perfect Parry (0.15s), thanh trượt Auto Lock-on (0% -> 100%), thanh trượt Chunk Render Distance (1 -> Max World Chunks tối đa 16) và khử răng cưa (Off / FXAA / MSAA 2x / MSAA 4x).


