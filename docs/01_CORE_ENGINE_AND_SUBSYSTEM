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
