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
# 06. SHADERS, VFX & MOBILE UI/UX ARCHITECTURE
**DOCUMENT ID:** `DOC-06` | **MODULE PATHS:** `res://content/shaders/`, `source/engine/rendering/`, `source/gameplay/interface/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`, `DOC-03`

> **MỤC TIÊU KIẾN TRÚC:** Tối ưu hóa tối đa hiệu năng đồ họa cho chip GPU di động (Adreno, Mali, Apple GPU) thông qua kỹ thuật biên dịch trước Shader (`PSOPrewarmer`), các thuật toán Shader siêu nhẹ không tốn băng thông bộ nhớ, kết hợp hệ thống giao diện người dùng (UI/UX/HUD) chuẩn mực thiết kế game hành động Mobile hiện đại (2026–2027).

---

## 1. HỆ THỐNG BIÊN DỊCH TRƯỚC SHADER (`PSOPrewarmer` — `res://source/engine/rendering/pso_prewarmer.gd`)

* **Vấn Đề Trên Mobile:** Khi một Shader xuất hiện lần đầu tiên trong trận đấu (ví dụ hiệu ứng nổ kỹ năng tối thượng), trình điều khiển đồ họa (Vulkan/GLES3) phải dừng luồng render từ `100ms` đến `300ms` để biên dịch mã nguồn Shader sang mã máy GPU, gây ra hiện tượng khựng khung hình (Shader Compilation Stutter).
* **Giải Pháp Chuẩn AAA (`PSOPrewarmer`):**
  1. Tại **Giai đoạn 5 của chuỗi Boot** (`BootScreen`), `PSOPrewarmer` nhận danh sách toàn bộ `Material` chứa `.gdshader` của nhân vật, quái vật, cây cối, mặt nước và toàn bộ hiệu ứng VFX.
  2. Khởi tạo tạm một cụm `QuadMesh` đặt tại tọa độ ngoài tầm nhìn camera (`Vector3(0.0, -500.0, 0.0)`), gán lần lượt từng `Material` lên các Mesh này.
  3. Chờ đúng **2 khung hình render (`await get_tree().process_frame` x2)** để ép GPU Driver biên dịch 100% Pipeline State Objects (PSO) vào bộ nhớ đệm đồ họa.
  4. Xóa cụm `QuadMesh` tạm ngay lập tức. Từ giây phút vào game, mọi chiêu thức đều đạt tốc độ khung hình mượt mà tuyệt đối ngay lần tung chiêu đầu tiên.

---

## 2. ĐẶC TẢ 3 SHADERS CỐT LÕI TỐI ƯU MOBILE (`res://content/shaders/`)

Mọi Shader trong dự án đều khai báo `render_mode cull_back, diffuse_toon, specular_toon;` (hoặc `unshaded` cho VFX) và tuyệt đối không dùng các kỹ thuật nặng trên Mobile như Screen-Space Reflection (SSR), Subsurface Scattering hay Volumetric Fog.

### 2.1. `toon_mobile.gdshader` (Nhân Vật, Quái Vật & Trang Bị)
* **Thuật toán:**
  * Tính toán ánh sáng Cel-Shading 2 nấc sắc nét bằng hàm `smoothstep(0.45, 0.55, NdotL)` để tạo khối rõ ràng trên màn hình điện thoại nhỏ.
  * Tích hợp hiệu ứng viền sáng **Rim Light** (`pow(1.0 - max(dot(NORMAL, VIEW), 0.0), 3.0)`) giúp nhân vật luôn nổi bật khỏi nền địa hình.
  * Tích hợp biến `instance uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;` cho phép từng thực thể nháy sáng trắng độc lập khi trúng đòn mà vẫn giữ nguyên khả năng gộp Draw Call (GPU Instancing/Batching).

### 2.2. `vegetation_wind.gdshader` (Cây Cối & Thảm Cỏ `MultiMeshInstance3D`)
* **Thuật toán:**
  * Sử dụng tham số toàn cục `global uniform float wind_strength;` và `global uniform vec2 wind_direction;` được điều khiển tập trung bởi `EnvironmentFX`.
  * Dịch chuyển đỉnh (`VERTEX`) ngay tại tầng **Vertex Shader** theo sóng hình sin kết hợp tọa độ thế giới của từng gốc cây:
    `float sway = sin(TIME * 2.5 + NODE_POSITION_WORLD.x * 0.5 + NODE_POSITION_WORLD.z * 0.5) * wind_strength * (1.0 - UV.y);`
  * Cho phép hiển thị hàng ngàn ngọn cỏ và tán cây đung đưa theo gió chỉ tiêu tốn **1 Draw Call duy nhất**, không sử dụng xương (Skeleton) hay vật lý.

### 2.3. `stylized_water.gdshader` (Sông, Hồ & Bờ Biển)
* **Thuật toán:**
  * Cuộn 2 lớp kết cấu Normal Map theo 2 hướng chéo nhau (`TIME * vec2(0.03, 0.02)` và `TIME * vec2(-0.02, 0.03)`) để tạo bề mặt sóng lấp lánh.
  * Sử dụng `DEPTH_TEXTURE` tính khoảng cách từ mặt nước xuống đáy để vẽ dải bọt trắng tự nhiên tại các đường bờ tiếp xúc với đá và đất liền.

---

## 3. KIẾN TRÚC GIAO DIỆN MOBILE HIỆN ĐẠI 2026–2027 (`res://source/gameplay/interface/`)

Giao diện được thiết kế theo nguyên tắc **Edge-Anchored Minimalism** (Neo sát viền màn hình, tối đa hóa diện tích quan sát không gian 3D ở trung tâm, hỗ trợ tự động vùng khuyết màn hình tai thỏ/nốt ruồi qua `DisplayServer.get_display_safe_area()`).

### 3.1. Màn Hình Hệ Thống (`BootScreen` & `ShutdownScreen`)
* **`boot_screen.tscn/.gd`:** Hiển thị logo trò chơi, thanh tiến trình mượt mà và dòng trạng thái chi tiết cho từng pha nạp vào RAM (`Kiểm tra cập nhật -> Nạp dữ liệu -> Biên dịch Shaders -> Khởi tạo bộ nhớ thế giới`).
* **`shutdown_screen.tscn/.gd`:** Lớp phủ bán trong suốt chặn 100% thao tác cảm ứng (`mouse_filter = MOUSE_FILTER_STOP`) kèm biểu tượng xoay và thanh tiến trình 4 bước khi người chơi nhấn Thoát Game, đảm bảo người chơi không tắt ngang ứng dụng trong lúc đang nén và lưu file save.

### 3.2. Giao Diện Chiến Đấu (`combat_hud.tscn/.gd` & `touch_rig.gd`)
* **Cụm Thông Tin Trên Trái:** Thanh HP và Thể lực thiết kế dạng thanh mảnh hiện đại (Slender Bar), tự động rung nhẹ khi chịu sát thương lớn, đi kèm hàng biểu tượng trạng thái (Buff/Debuff).
* **Cụm Điều Hướng Trên Phải:** Minimap hình tròn gọn nhẹ xoay theo hướng Camera, bên cạnh là dãy nút truy cập nhanh (Túi đồ, Nhiệm vụ, Cài đặt, Cổng Wiki Web).
* **Hệ Thống Cảm Ứng `TouchRig` (`touch_rig.gd`):**
  * **Nửa trái màn hình (Vùng di chuyển):** **Dynamic Floating Joystick** — chạm bất kỳ điểm nào ở nửa trái sẽ đặt tâm Joystick ngay tại điểm chạm đầu tiên, giúp ngón cái trái luôn ở tư thế thoải mái nhất.
  * **Nửa phải màn hình (Vùng chiến đấu & Camera):**
    * Cụm nút hành động bố trí theo **đường cung công thái học của ngón cái phải**: Nút Đánh thường kích thước lớn ở góc dưới cùng; 3 nút Kỹ năng chủ động và 1 nút Né/Lướt xếp hình cánh cung bao quanh.
    * Toàn bộ vùng trống phía trên cụm nút kỹ năng đóng vai trò bàn rê cảm ứng đa điểm để vuốt xoay góc nhìn `ActionCamera` mượt mà ngay cả khi đang giữ nút đánh.

### 3.3. Bảng Cài Đặt Đa Tầng (`settings_panel.tscn/.gd`)
Chia làm **3 Tab rõ ràng**, lưu trực tiếp vào `UserSettings` (`user://config/preferences.cfg`):
1. **Tab Đồ Họa (Graphics):**
   * **Cấu hình nhanh (Presets):** *Tiết kiệm pin (30 FPS) / Cân bằng / Mượt (60 FPS) / Cực đại*.
   * **Khoảng cách tải hiển thị thế giới (`Chunk Render Distance`):** Thanh trượt từ `2` đến `8` Chunks (hiển thị trực quan bán kính từ `64m` đến `256m` và mức tiêu thụ GPU ước tính). Khi kéo thanh trượt, phát tín hiệu `GameplayEvents.render_distance_changed` để `WorldCullingGrid` và sương mù cập nhật ngay lập tức.
   * **Độ phân giải 3D (`Render Scale`):** Thanh trượt từ `60%` đến `100%` (`Viewport.SCALING_3D_MODE_BILINEAR`).
   * **Chất lượng Bóng đổ & Hiệu ứng:** Tắt / Thấp / Cao.
2. **Tab Âm Thanh (Audio):**
   * Thanh trượt độc lập cho Âm lượng Tổng (Master), Nhạc nền (BGM), Hiệu ứng âm thanh (SFX).
3. **Tab Điều Khiển (Controls):**
   * Thanh trượt Độ nhạy xoay Camera (`0.5x` đến `2.0x`).
   * Công tắc Bật/Tắt Tự động khóa mục tiêu gần nhất (`Auto Lock-on`).


================================================================================
# 07. PROJECT STRUCTURE, BUILD PIPELINE & AI EXECUTION WORKFLOW
**DOCUMENT ID:** `DOC-07` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **DEPENDENCIES:** `DOC-01` -> `DOC-06`

> **MỤC TIÊU KIẾN TRÚC:** Cung cấp bản đồ cây thư mục đầy đủ nhất của toàn bộ dự án (`res://`), tệp cấu hình `project.godot` chuẩn xác, lộ trình xây dựng từng bước từ lõi ra ngoài (Bottom-Up Build Order) để AI triển khai mã nguồn không bao giờ mắc lỗi phụ thuộc vòng, cùng quy trình kiểm thử và đóng gói xuất bản Android/iOS.

---

## 1. BẢN ĐỒ CÂY THƯ MỤC ĐẦY ĐỦ CỦA DỰ ÁN (`res://`)

```text
res://
├── llms.txt                                     [Bản đồ chỉ mục gốc để AI quét toàn bộ Repo]
├── project.godot                                [Cấu hình chuẩn Mobile: 60Hz, GLES3/Mobile, Landscape]
├── .github/
│   └── workflows/
│       └── build-ai-context.yml                 [GitHub Action tự động gộp docs/*.md -> AI_FULL_CONTEXT.md]
│
├── docs/                                        [BỘ TÀI LIỆU KIẾN TRÚC CHUẨN STUDIO AAA]
│   ├── AI_FULL_CONTEXT.md                       (Tệp gộp tự động toàn bộ 7 tài liệu cho AI đọc 1 lần)
│   ├── 01_SYSTEM_LAWS_AND_GUARDRAILS.md         (Luật thép kỹ thuật, lệnh cấm & chốt chặn Godot 4.7.2)
│   ├── 02_ENGINE_KERNEL_AND_LIFECYCLE.md        (GameInstance, Boot Pre-Allocation & PlatformLifecycle)
│   ├── 03_MEMORY_POOLS_AND_PERSISTENCE.md       (4 Bể đối tượng chuyên biệt, LevelDB WAL/ZSTD & user://)
│   ├── 04_LIVEOPS_CDN_AND_LOCALIZATION.md       (Hot-Update Fail-Safe Cloudflare/GitHub & Đa ngôn ngữ 2 tầng)
│   ├── 05_WORLD_CULLING_AND_60HZ_COMBAT.md      (WorldCullingGrid 32x32m, WorldState & Chiến đấu 60Hz)
│   ├── 06_SHADERS_VFX_AND_MOBILE_UI.md          (PSOPrewarmer, 3 Shaders Mobile & Giao diện 2026-2027)
│   └── 07_PROJECT_STRUCTURE_AND_BUILD_PIPELINE.md (Cấu trúc thư mục, project.godot & Quy trình Build)
│
├── content/                                     [TẦNG 3: TÀI NGUYÊN NGHỆ THUẬT & DỮ LIỆU TĨNH]
│   ├── art/
│   │   ├── characters/                          (Mesh, Skeleton, AnimationTree của Player & Mobs)
│   │   ├── environments/                        (Mesh địa hình liên tục, kiến trúc, đá, props)
│   │   ├── vegetation/                          (Mesh cây, cỏ tối ưu cho MultiMeshInstance3D)
│   │   ├── items/                               (Mesh vũ khí, vật phẩm rơi 3D, icon trang bị 2D)
│   │   └── liquids/                             (Normal map, texture mặt nước & dung nham)
│   ├── vfx/                                     (Particle textures, mesh trails, impact decals)
│   ├── shaders/
│   │   ├── toon_mobile.gdshader                 (Cel-shading 2 nấc + Rim Light + Hit Flash)
│   │   ├── vegetation_wind.gdshader             (Vertex displacement gió theo global parameter)
│   │   └── stylized_water.gdshader              (Dual-layer normal scroll + depth shore foam)
│   ├── audio/                                   (BGM nén OGG, SFX chiến đấu nén WAV/OGG)
│   ├── fonts/                                   (Font chữ hỗ trợ đầy đủ tiếng Việt & đa ngôn ngữ)
│   ├── schemas/
│   │   ├── live_ops_config.json                 (Công tắc Bật/Tắt Hot-Update & URL Web/CDN tách biệt)
│   │   ├── items.json                           (Thông số vũ khí, giáp, vật phẩm tiêu hao)
│   │   ├── skills.json                          (Frame data, sát thương, hồi chiêu, VFX ID)
│   │   ├── actors.json                          (Chỉ số HP, tốc độ, tầm nhìn AI của quái)
│   │   └── quality_tiers.json                   (Preset đồ họa: Tiết kiệm pin / Cân bằng / Mượt / Cực đại)
│   └── locales/
│       ├── vi/
│       │   ├── strings/
│       │   │   ├── ui_hud.po                    (Văn bản giao diện, nút bấm, thông báo - viết thuần text)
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
└── source/                                      [MÃ NGUỒN PHÂN TÁCH LÕI ENGINE VS LÕI GAMEPLAY]
    ├── engine/                                  [TẦNG 1: HẠ TẦNG ENGINE DÙNG CHUNG]
    │   ├── core/
    │   │   ├── game_instance.gd                 (Autoload: Thực thể trung tâm điều phối Boot & Subsystems)
    │   │   ├── platform_lifecycle.gd            (Autoload: Xử lý Suspend khi ẩn app vs Graceful Shutdown)
    │   │   ├── gameplay_events.gd               (Autoload: Kênh tín hiệu nội bộ 0 cấp phát rác)
    │   │   ├── user_settings.gd                 (Autoload: Lưu/Nạp cấu hình Graphics, Culling, Audio)
    │   │   └── audio_pool.gd                    (Bể tái sử dụng AudioStreamPlayer3D & SFX)
    │   ├── storage/
    │   │   ├── binary_wal_storage.gd            (Lõi lưu trữ MemTable + WAL CRC32 + ZSTD Atomic Write)
    │   │   └── save_repository.gd               (Quản lý đọc/ghi Slot Save, Backup & khôi phục lỗi)
    │   ├── live_ops/
    │   │   ├── patch_downloader.gd              (Fail-Safe Hot-Update: Tắt/bật được, không treo khi thiếu link)
    │   │   └── portal_bridge.gd                 (Mở trang Giới thiệu/Wiki/Hướng dẫn từ URL trong config)
    │   ├── rendering/
    │   │   ├── pso_prewarmer.gd                 (Biên dịch trước 100% Shaders lúc Boot chống giật khung hình)
    │   │   ├── vfx_pool.gd                      (Bể tái sử dụng Particles/Trails với cơ chế Ring-Buffer)
    │   │   └── environment_fx.gd                (Điều khiển tham số gió, sóng nước, sương mù tầm xa)
    │   └── spatial/
    │       └── world_culling_grid.gd            (Lưới tọa độ ảo 32x32m lọc Bật/Tắt hiển thị quanh Player)
    │
    ├── gameplay/                                [TẦNG 2: LÕI GAMEPLAY ACTION-RPG 60Hz]
    │   ├── data/
    │   │   ├── data_registry.gd                 (Autoload: Kho dữ liệu tĩnh O(1) đọc từ schemas/*.json)
    │   │   └── locale_service.gd                (Nạp .po vào TranslationServer & đọc .bbcode theo yêu cầu)
    │   ├── world/
    │   │   ├── world_state.gd                   (Nguồn chân lý duy nhất giữ toàn bộ trạng thái thế giới)
    │   │   └── world_scene.tscn                 (Bản đồ thế giới liên tục duy nhất chứa Mesh & MultiMesh)
    │   ├── combat/
    │   │   ├── combat_clock.gd                  (Vòng lặp 60Hz cố định, Hit-Stop, Input Buffer 150ms)
    │   │   ├── combat_formulas.gd               (Công thức sát thương, chí mạng, kháng cự - static func)
    │   │   └── actor_pool.gd                    (Bể đối tượng chuyên biệt cho Quái vật & Vật phẩm rơi)
    │   ├── actors/
    │   │   ├── action_camera.gd                 (Camera hành động góc nhìn thứ 3, Lock-on, chống xuyên tường)
    │   │   ├── combat_actor.gd                  (Lớp nền nhân vật/quái: Sockets vũ khí, Hit-flash, State)
    │   │   └── loot_drop.gd                     (Vật phẩm rơi tự hút về phía người chơi)
    │   └── interface/
    │       ├── boot_screen.tscn/.gd             (Màn hình Loading nạp toàn bộ RAM & biên dịch Shader)
    │       ├── shutdown_screen.tscn/.gd         (Lớp phủ khóa màn hình chờ lưu xong khi thoát game)
    │       ├── combat_hud.tscn/.gd              (HUD Mobile 2026-2027: Minimap, HP mảnh, Nút hình quạt)
    │       ├── touch_rig.gd                     (Dynamic Floating Joystick & Vuốt xoay Camera mượt)
    │       ├── floating_ui_pool.gd              (Bể tái sử dụng nhãn số sát thương 2D)
    │       └── settings_panel.tscn/.gd          (Cài đặt Đồ họa, Bán kính Culling 2-8, Âm thanh, Điều khiển)
    │
    └── main.tscn/.gd                            [ĐIỂM KHỞI CHẠY DUY NHẤT CỦA TRÒ CHƠI]
```

---

## 2. TỆP CẤU HÌNH `project.godot` CHUẨN XÁC

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")

[autoload]
GameplayEvents="*res://source/engine/core/gameplay_events.gd"
UserSettings="*res://source/engine/core/user_settings.gd"
DataRegistry="*res://source/gameplay/data/data_registry.gd"
PlatformLifecycle="*res://source/engine/core/platform_lifecycle.gd"
GameInstance="*res://source/engine/core/game_instance.gd"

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

[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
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

---

## 3. LỘ TRÌNH XÂY DỰNG DỰ ÁN THEO THỨ TỰ PHỤ THUỘC (AI BUILD ORDER)

Khi yêu cầu AI viết mã nguồn cho dự án, phải thực hiện lần lượt qua **6 Giai Đoạn (Milestones)** từ tầng dưới cùng lên tầng trên cùng để đảm bảo không bao giờ phát sinh lỗi tham chiếu chéo:

* **Milestone 1 — Hạ Tầng Lõi & Cấu Hình (`source/engine/core/` & `project.godot`):**
  * Sinh mã nguồn hoàn chỉnh cho `gameplay_events.gd`, `user_settings.gd`, `audio_pool.gd`, `platform_lifecycle.gd`, `game_instance.gd` và cấu hình `project.godot`.
* **Milestone 2 — Hệ Thống Lưu Trữ & Live-Ops (`source/engine/storage/` & `live_ops/`):**
  * Sinh mã nguồn cho `binary_wal_storage.gd`, `save_repository.gd`, `patch_downloader.gd`, `portal_bridge.gd` và tệp mẫu `live_ops_config.json`.
• Milestone 3 — Đồ Họa Mobile, Shaders & Lưới Culling (source/engine/rendering/, spatial/ & content/shaders/):
	• Viết 3 tệp .gdshader (toon_mobile, vegetation_wind, stylized_water), pso_prewarmer.gd, vfx_pool.gd, environment_fx.gd và world_culling_grid.gd.
• Milestone 4 — Dữ Liệu Tĩnh, Đa Ngôn Ngữ & Thế Giới (source/gameplay/data/ & world/):
	• Sinh mã nguồn cho data_registry.gd, locale_service.gd, world_state.gd cùng các tệp mẫu .json, .po và .bbcode.
• Milestone 5 — Chiến Đấu 60Hz & Thực Thể 3D (source/gameplay/combat/ & actors/):
	• Sinh mã nguồn cho combat_formulas.gd, combat_clock.gd, actor_pool.gd, combat_actor.gd, action_camera.gd và loot_drop.gd.
• Milestone 6 — Giao Diện Mobile 2026–2027 & Điểm Khởi Chạy (source/gameplay/interface/ & main.gd):
	• Sinh mã nguồn cho boot_screen.gd, shutdown_screen.gd, floating_ui_pool.gd, touch_rig.gd, combat_hud.gd, settings_panel.gd và main.gd.

## 4. DANH SÁCH KIỂM THỬ BẮT BUỘC TRƯỚC KHI XUẤT BẢN (QA CHECKLIST)

1. Kiểm tra Bộ nhớ (Zero-Runtime-Allocation Test): Mở Profiler của Godot, cho nhân vật chạy xuyên qua 10 ô lưới WorldCullingGrid và tung liên tục 50 đòn đánh kỹ năng; xác nhận số lượng Object Count và dung lượng Static Memory không tăng thêm sau khi kết thúc màn hình BootScreen.
2. Kiểm tra Vòng đời Mobile (Suspend vs Exit Test):
	• Nhấn nút Home khi đang giữa trận đánh -> Xác nhận game tạm dừng ngay, âm thanh tắt, tệp .sst được cập nhật trên đĩa, và khi mở lại game từ đa nhiệm thì tiếp tục chơi ngay lập tức với 0s loading.
	• Nhấn nút Thoát Game -> Xác nhận ShutdownScreen hiện thông báo khóa màn hình, thanh tiến trình chạy đủ 4 bước rồi mới đóng ứng dụng; mở lại game xác nhận dữ liệu nguyên vẹn 100%.
3. Kiểm tra Hot-Update Fail-Safe: Bật chế độ máy bay (tắt Wi-Fi/4G) rồi mở game -> Xác nhận game bỏ qua bước kiểm tra cập nhật trong dưới 0.1s và vào thẳng màn hình chính không báo lỗi.
4. Kiểm tra Thanh Trượt Render Distance (2 -> 8 Chunks): Kéo thanh trượt trong SettingsPanel -> Xác nhận tầm nhìn các cụm cây/đá/quái vật và sương mù thay đổi tức thì theo thời gian thực.


