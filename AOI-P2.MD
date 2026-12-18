Dưới đây là **BẢN 2 (`DOC-02`)** — Đặc tả Toàn bộ Mã nguồn (`.gd`, `.gdshader`, `.gdshaderinc`), Hợp đồng Lớp, Pure DI, Shaders và Kiểm thử.

> **HƯỚNG DẪN SỬ DỤNG CHO MỌI AI AGENT:**
> * Khi viết code cho bất kỳ module nào, hãy đối chiếu **đúng đường dẫn** từ `DOC-01` và **đúng `class_name`, `extends`, chữ ký hàm, Event DTO, Global Shader Uniform và Signal** trong `DOC-02` dưới đây.
> * Mọi mã nguồn do các AI khác nhau viết ở các phiên chat độc lập sẽ **khớp 100%** nếu tuân thủ nguyên vẹn giao diện công khai (Public Contracts) bên dưới.

---

# TÀI LIỆU THIẾT KẾ GỐC — BẢN 2 (`DOC-02`)
## DỰ ÁN: AOIVERSE (Godot Engine `4.8-stable` | Jolt Physics)
### Chủ đề: Đặc tả Toàn bộ Mã nguồn, Interfaces, Capability Components, Pure DI & Shaders

---

## MỤC 1 — QUY CHUẨN MÃ NGUỒN BẮT BUỘC (TOÀN DỰ ÁN)

### 1.1. Khuôn mẫu Chuẩn cho Mọi File `.gd`
1. **Đầu file:** Thứ tự cố định: `@tool` *(nếu là tool)* → `class_name <TênChuẩn>` → `extends <LớpCha>` → Hằng số (`const`) → Tín hiệu (`signal`) → Biến xuất (`@export`) → Biến nội bộ có kiểu tường minh → Hàm vòng đời (`_init`, `_ready`, `_physics_process`, `_process`) → Phương thức công khai → Phương thức riêng tư (`_...`).
2. **Định kiểu Tuyệt đối (Rule 10):** Mọi tham số, biến thành viên và giá trị trả về đều **bắt buộc ghi kiểu tường minh** (`func deal_damage(payload: DamagePayload) -> Result:`). Không bỏ qua giá trị trả về của các hàm trả về `Result` (cờ `RETURN_VALUE_DISCARDED = Error` sẽ chặn ngay lúc phân tích cú pháp).
3. **Cấm gọi Singleton `App` từ Layer 2 (`domain/`):** Không được viết `App.event_bus` hay `get_node("/root/App")` trong `domain/`. Mọi phụ thuộc đi qua hàm khởi tạo `_init(...)` hoặc `configure(...)` do `application/session/assembly.gd` tiêm vào.
4. **Truy vấn Vật lý Không Cấp phát (Godot 4.8):** Mọi truy vấn tia/hình khối chạy trong `_physics_process` hoặc combat **bắt buộc** dùng API `*_into` của `PhysicsDirectSpaceState3D` [3.1.8, 6.1.5] với đối tượng kết quả tạo sẵn một lần khi khởi tạo.
5. **Chống Lỗi Chia sẻ Tham chiếu (Deep Freeze & Typed JSON):** Mọi cấu trúc đọc từ JSON phải đi qua `JsonCoercion`; mọi `Dictionary`/`Array` dữ liệu tĩnh phải đóng băng đệ quy bằng `Freeze.deep_freeze()`.

### 1.2. Bảng Hằng số Lớp Vật lý (`PhysicsLayers` — Khóa cứng 32 Bit)
Định nghĩa tại `domain/kernel/definitions/physics_layers.gd` để mọi module `combat`, `camera`, `world`, `player`, `artificial_intelligence` dùng chung:

```gdscript
class_name PhysicsLayers
extends RefCounted

const BIT_WORLD_STATIC: int          = 1 << 0   # Layer 1: Địa hình, tường, sàn tĩnh
const BIT_WORLD_OCCLUDER: int        = 1 << 1   # Layer 2: Mái nhà, cột đá che Camera
const BIT_WORLD_INTERACTABLE: int    = 1 << 2   # Layer 3: Rương, bia đá, NPC, điểm thu thập
const BIT_WATER_VOLUME: int          = 1 << 3   # Layer 4: Mặt nước, vùng bơi
const BIT_HAZARD_VOLUME: int         = 1 << 4   # Layer 5: Độc chướng, dung nham, bẫy trận pháp
const BIT_PLAYER_BODY: int           = 1 << 5   # Layer 6: CharacterBody3D người chơi
const BIT_ENEMY_BODY: int            = 1 << 6   # Layer 7: CharacterBody3D quái vật
const BIT_NPC_BODY: int              = 1 << 7   # Layer 8: Nhân vật phụ không chiến đấu
const BIT_PLAYER_HURTBOX: int        = 1 << 8   # Layer 9: Vùng nhận sát thương người chơi
const BIT_ENEMY_HURTBOX: int         = 1 << 9   # Layer 10: Vùng nhận sát thương quái
const BIT_PORTAL_TRIGGER: int        = 1 << 10  # Layer 11: Cổng dịch chuyển Cell/Vùng
const BIT_ENVIRONMENT_SENSOR: int    = 1 << 11  # Layer 12: Vùng mái hiên / hang động (che mưa)
const BIT_PROJECTILE_PLAYER: int     = 1 << 12  # Layer 13: Kiếm khí, đạn phép người chơi
const BIT_PROJECTILE_ENEMY: int      = 1 << 13  # Layer 14: Đạn phép quái vật
const BIT_AREA_TRIGGER: int          = 1 << 14  # Layer 15: Vùng kích hoạt cốt truyện / Boss
const BIT_RAGDOLL_DEBRIS: int        = 1 << 15  # Layer 16: Mảnh vỡ vật lý thuần trang trí

const MASK_CAMERA_COLLISION: int     = BIT_WORLD_STATIC | BIT_WORLD_OCCLUDER
const MASK_AI_LINE_OF_SIGHT: int     = BIT_WORLD_STATIC | BIT_WORLD_OCCLUDER
const MASK_MOVEMENT_SOLID: int       = BIT_WORLD_STATIC | BIT_WORLD_OCCLUDER | BIT_ENEMY_BODY | BIT_NPC_BODY
```

### 1.3. Danh sách Toàn bộ Biến Shader Toàn cục (`g_*` Global Shader Uniforms)
Khai báo trong `project.godot` (chi tiết cấu hình ở `DOC-03`) và đồng bộ qua `RenderingServer.global_shader_parameter_set(...)`:

| Tên Biến Global Uniform | Kiểu | Giá trị Mặc định | Module Cập nhật |
| :--- | :--- | :--- | :--- |
| `g_world_origin_offset` | `vec3` | `vec3(0.0, 0.0, 0.0)` | `domain/systems/world/origin_shifting.gd` (`M-28`) |
| `g_wind_direction` | `vec3` | `vec3(1.0, 0.0, 0.3)` | `domain/systems/environment/weather_director.gd` (`M-37`) |
| `g_wind_strength` | `float` | `0.35` | `domain/systems/environment/weather_director.gd` (`M-37`) |
| `g_world_wetness` | `float` | `0.0` | `domain/systems/environment/weather_director.gd` (`M-37`) |
| `g_time_of_day` | `float` | `0.35` *(0.0–1.0)* | `domain/systems/environment/time_cycle.gd` (`M-37`) |
| `g_shader_quality_tier` | `int` | `1` *(0=Low, 1=Medium, 2=High)* | `application/settings.gd` (`M-41`) |
| `g_enable_real_ssr` | `bool` | `false` *(Chỉ true trên Forward+)* | `application/settings.gd` (`M-41`) |
| `g_enable_volumetric_fog`| `bool` | `false` *(Chỉ true trên Forward+)* | `application/settings.gd` (`M-41`) |
| `g_player_world_position`| `vec3` | `vec3(0.0, 0.0, 0.0)` | `domain/systems/player/controller.gd` (`M-29`) |

---

## MỤC 2 — ĐẶC TẢ TẦNG 1: `foundation/` (`M-16` → `M-19`)

### 2.1. `foundation/application_host.gd` *(Autoload Duy nhất: `App`)*
* `class_name ApplicationHost` / `extends Node`
* **Vai trò:** Composition Root giữ các dịch vụ nền tảng sống suốt vòng đời ứng dụng. **Cấm chứa logic gameplay.**
* **Thuộc tính công khai:**
  * `var logger: PlatformLogger`
  * `var save_storage: SaveStorage`
  * `var data_store: DataStore`
  * `var asset_loader: AssetLoader`
  * `var clock: MultiChannelClock`
  * `var telemetry: TelemetryProbe`
  * `var event_bus: TypedEventBus`
  * `var active_session: Node` *(Chứa `SessionRunner` khi đang chơi)*
* **Phương thức:**
  * `func boot_core_services() -> Result`
  * `func mount_developer_overlay_if_debug() -> void` *(Dùng `OS.is_debug_build()` + `ResourceLoader.exists("res://tools/developer_overlay/debug_panel.tscn")` + `load()` động — tuyệt đối không `preload()`)*
  * `func _notification(what: int) -> void` *(Chuyển tiếp `NOTIFICATION_APPLICATION_PAUSED`, `NOTIFICATION_APPLICATION_RESUMED`, `NOTIFICATION_WM_CLOSE_REQUEST` sang Lifecycle Handler)*

### 2.2. `foundation/interfaces/` (`M-16`)
Toàn bộ dùng từ khóa `@abstract` (Godot 4.5+) [2.3.2]:
1. **`foundation/interfaces/poolable.gd`** → `@abstract class Poolable extends RefCounted`
   * `@abstract func on_pool_acquire() -> void`
   * `@abstract func on_pool_release() -> void`
   * `@abstract func get_pool_node() -> Node`
2. **`foundation/interfaces/resettable.gd`** → `@abstract class Resettable extends RefCounted`
   * `@abstract func reset_state() -> void`
3. **`foundation/interfaces/logger.gd`** → `@abstract class PlatformLogger extends RefCounted`
   * `@abstract func log_info(channel: StringName, message: String) -> void`
   * `@abstract func log_warning(channel: StringName, message: String) -> void`
   * `@abstract func log_error(channel: StringName, message: String, context: Dictionary = {}) -> void`
4. **`foundation/interfaces/crash_reporter.gd`** → `@abstract class CrashReporter extends RefCounted`
   * `@abstract func capture_exception(code: StringName, message: String, metadata: Dictionary = {}) -> void`
   * `@abstract func set_user_breadcrumb(category: StringName, detail: String) -> void`
5. **`foundation/interfaces/cloud_storage.gd`** → `@abstract class CloudStorage extends RefCounted`
   * `@abstract func upload_slot(slot_id: String, payload: PackedByteArray) -> Result`
   * `@abstract func download_slot(slot_id: String) -> Result`
6. **`foundation/interfaces/store_billing.gd`** → `@abstract class StoreBilling extends RefCounted`
   * `@abstract func query_products(product_ids: PackedStringArray) -> Result`
   * `@abstract func purchase_product(product_id: String) -> Result`
7. **`foundation/interfaces/analytics_provider.gd`** → `@abstract class AnalyticsProvider extends RefCounted`
   * `@abstract func track_event(event_name: StringName, properties: Dictionary = {}) -> void`
   * `@abstract func request_user_data_deletion() -> Result`

### 2.3. `foundation/patterns/` (`M-17`)
1. **`foundation/patterns/result.gd`** → `class_name Result extends RefCounted`
   * `enum ErrorCode { NONE = 0, INVALID_ARGUMENT = 1, NOT_FOUND = 2, IO_FAILURE = 3, CORRUPTED_DATA = 4, SIGNATURE_INVALID = 5, SCHEMA_MISMATCH = 6, UNSUPPORTED_PLATFORM = 7, TIMEOUT = 8, BUDGET_EXCEEDED = 9 }`
   * `var error_code: ErrorCode`, `var error_message: String`, `var value: Variant`
   * `static func ok(payload: Variant = null) -> Result`
   * `static func fail(code: ErrorCode, message: String) -> Result`
   * `func is_ok() -> bool`, `func is_err() -> bool`
2. **`foundation/patterns/event_bus.gd`** → `class_name TypedEventBus extends RefCounted`
   * `func subscribe(event_id: StringName, listener: Callable) -> int` *(Trả về subscription token)*
   * `func unsubscribe(token: int) -> void`
   * `func publish(event_id: StringName, event_payload: DomainEventBase) -> void`
   * `func flush_deferred() -> void`
   * `func clear_all_subscribers() -> void`
   * `func get_subscriber_count() -> int` *(Dùng cho Session Teardown Gate)*
3. **`foundation/patterns/object_pool.gd`** → `class_name ObjectPool extends RefCounted`
   * `enum ExhaustionPolicy { RETURN_NULL = 0, EXPAND_CAPPED = 1, STEAL_OLDEST = 2 }`
   * `func initialize_pool(pool_key: StringName, factory: Callable, initial_count: int, max_count: int, policy: ExhaustionPolicy) -> void`
   * `func acquire(pool_key: StringName) -> Poolable`
   * `func release(pool_key: StringName, handle: Poolable) -> void`
   * `func release_all_active() -> void`
   * `func get_active_count(pool_key: StringName) -> int`
4. **`foundation/patterns/finite_state_machine.gd`** → `class_name FiniteStateMachine extends RefCounted`
   * `func register_state(state_id: StringName, state_node: EntityStateBase) -> void`
   * `func change_state(next_state_id: StringName, context: Dictionary = {}) -> bool`
   * `func physics_tick(delta: float) -> void`
   * `func process_tick(delta: float) -> void`
   * `func get_current_state_id() -> StringName`

### 2.4. `foundation/services/` (`M-18`)
1. **`foundation/services/save_storage.gd`** → `class_name SaveStorage extends RefCounted`
   * `func write_atomic_async(relative_path: String, data_bytes: PackedByteArray, backup_generations: int = 2) -> int` *(Trả về task ID của `WorkerThreadPool`)*
   * `func write_atomic_sync_emergency(relative_path: String, data_bytes: PackedByteArray, timeout_ms: int = 1500) -> Result` *(Đợi các luồng nền đang chạy hoàn tất trong giới hạn `timeout_ms` rồi ghi vào `.tmp`, gọi `flush()`, kiểm tra lại kích thước và đổi tên nguyên tử sang đích nhằm chống mất dữ liệu khi iOS/Android tắt tiến trình)*
   * `func read_verified(relative_path: String) -> Result` *(Kiểm tra Header + Checksum CRC32/SHA-256; nếu lỗi tự lùi về `.bak1` / `.bak2`)*
   * `func move_to_quarantine(relative_path: String, reason: String) -> Result`
2. **`foundation/services/data_store.gd`** → `class_name DataStore extends RefCounted`
   * `func load_json_frozen(resource_path: String) -> Result` *(Nạp JSON, chạy `Freeze.deep_freeze()`, cache theo path)*
   * `func load_csv_table(resource_path: String) -> Result`
3. **`foundation/services/asset_loader.gd`** → `class_name AssetLoader extends RefCounted`
   * `func load_sync(resource_path: String) -> Result`
   * `func request_threaded(resource_path: String, use_sub_threads: bool = true) -> Result`
   * `func poll_threaded_status(resource_path: String) -> Dictionary` *(Trả về `{status: int, progress: float, resource: Resource}`)*
   * `func load_resource_pack_async(pack_path: String, replace_files: bool = false) -> int` *(Chạy qua `WorkerThreadPool` tránh treo giao diện trên Android)* [7.2.2]
4. **`foundation/services/pool_adapter.gd`** → `class_name PoolVisualAdapter extends Poolable`
   * Bọc các Scene `.tscn` thuần Layer 0 (`assets/visual_effects/*`) không gắn script.
   * Trong `on_pool_acquire()`: bật `visible = true`, đặt lại vị trí, gọi `GPUParticles3D.restart()`, bật `Trail3D.emitting = true` sau khi đã gán vị trí mới.
   * Trong `on_pool_release()`: tắt `emitting`, gọi **`Trail3D.clear_points()`** (tránh kéo vệt dài ngang bản đồ khi bị `STEAL_OLDEST`) [3.1.8], tắt mọi `OmniLight3D` đính kèm, đặt `visible = false`.
5. **`foundation/services/telemetry_probe.gd`** → `class_name TelemetryProbe extends RefCounted`
   * `func sample_frame_metrics(delta: float) -> void`
   * `func get_thermal_pressure_level() -> int` *(0=Normal, 1=Warm, 2=Critical — phát hiện sụt FPS kéo dài hoặc API OS)*
   * `func get_memory_snapshot_mb() -> Dictionary`
6. **`foundation/services/platform_adapters.gd`** → `class_name PlatformAdapters extends RefCounted`
   * Cung cấp các bản cài đặt mặc định (Null/Local Debug) và bản gắn kết thật (`SentryCrashReporter`, `PlayStoreBilling`, `AppleStoreBilling`, `CloudSaveBridge`) thông qua `capabilities`.

### 2.5. `foundation/utilities/` (`M-19`)
1. **`foundation/utilities/multi_channel_clock.gd`** → `class_name MultiChannelClock extends RefCounted`
   * `var simulation_scale: float = 1.0`
   * `var is_paused: bool = false`
   * `func get_simulation_delta(raw_delta: float) -> float`
   * `func get_unscaled_delta(raw_delta: float) -> float`
   * `func trigger_local_hitstop(entity_id: int, duration_seconds: float, time_scale: float = 0.05) -> void`
   * `func get_entity_delta(entity_id: int, raw_delta: float) -> float`
   * `func reset_all() -> void`
2. **`foundation/utilities/random_generator.gd`** → `class_name SeededRandomGenerator extends RefCounted`
   * Hỗ trợ tách luồng hạt giống (Loot Stream, Combat Crit Stream, World Stream) bằng `RandomNumberGenerator`.
3. **`foundation/utilities/json_coercion.gd`** → `class_name JsonCoercion extends RefCounted`
   * `static func get_int(dict: Dictionary, key: String, default_value: int = 0) -> int` *(Ép kiểu an toàn từ `float` do JSON sinh ra sang `int`)*
   * `static func get_float(dict: Dictionary, key: String, default_value: float = 0.0) -> float`
   * `static func get_bool(dict: Dictionary, key: String, default_value: bool = false) -> bool`
   * `static func get_string(dict: Dictionary, key: String, default_value: String = "") -> String`
   * `static func get_vector3(dict: Dictionary, key: String, default_value: Vector3 = Vector3.ZERO) -> Vector3`
   * `static func get_string_array(dict: Dictionary, key: String) -> PackedStringArray`
4. **`foundation/utilities/validation.gd`** → `class_name ValidationHelpers extends RefCounted`
   * Hàm kiểm tra phạm vi số, chuỗi ID hợp lệ `[a-z0-9_]+`, tổng trọng số xác suất.
5. **`foundation/utilities/freeze.gd`** → `class_name Freeze extends RefCounted`
   * `static func deep_freeze(target: Variant) -> Variant` *(Đệ quy gọi `make_read_only()` xuống toàn bộ `Dictionary` và `Array` lồng nhau)*
6. **`foundation/utilities/safe_area.gd`** → `class_name SafeAreaInsets extends RefCounted`
   * `static func get_safe_margins_px() -> Rect2i` *(Đọc `DisplayServer.get_display_safe_area()` xử lý tai thỏ / đục lỗ trên Mobile)*

---

## MỤC 3 — ĐẶC TẢ TẦNG 2K: `domain/kernel/` (`M-20` → `M-23`)

### 3.1. `domain/kernel/definitions/` (`M-20`)
*(Lưu ý: Không lặp từ `definition` trong tên file, nhưng `class_name` giữ rõ hậu tố `Definition`)*:
* `physics_layers.gd` → `class_name PhysicsLayers` (đã định nghĩa tại Mục 1.2)
* `combat.gd` → `class_name CombatDefinition` (cấu hình I-Frame, Hitstop mặc định, hệ số chí mạng, suy giảm Poise)
* `skill.gd` → `class_name SkillDefinition` (ID, loại đòn, chi phí Linh lực, hồi chiêu, hệ số sát thương, tên animation, ID hiệu ứng, ID đạn phép)
* `item.gd` → `class_name ItemDefinition` (ID, loại vật phẩm, độ hiếm, max stack, danh sách `StatModifier`, giá mua/bán)
* `realm.gd` → `class_name RealmDefinition` (Luyện Khí → Trúc Cơ → Kim Đan → Nguyên Anh..., yêu cầu Linh khí, tỷ lệ thành công độ kiếp, chỉ số thưởng)
* `status_effect.gd` → `class_name StatusEffectDefinition` (độc, thiêu đốt, đóng băng, hộ thuẫn, thời gian, quy tắc cộng dồn)
* `enemy.gd` → `class_name EnemyDefinition` (chỉ số gốc, ID gói hành vi AI, bảng rơi đồ, đường dẫn prefab Layer 0)
* `quest.gd` → `class_name QuestDefinition` (điều kiện tiên quyết, danh sách mục tiêu, phần thưởng)
* `economy.gd` → `class_name EconomyDefinition` (công thức luyện đan/rèn khí, tỷ giá cửa hàng)
* `cultivation.gd` → `class_name CultivationDefinition` (tốc độ tụ linh theo khu vực, đan dược hỗ trợ)
* `region.gd` → `class_name RegionDefinition` (tọa độ Cell, kích thước Cell, đường dẫn scene tĩnh Layer 0, bảng thời tiết)
* *(Mỗi class trên đều cung cấp `static func from_dictionary(raw: Dictionary) -> Result` dùng `JsonCoercion` để bảo đảm Strict Static Typing).*

### 3.2. `domain/kernel/interfaces/` (`M-21` — Capability Component Bases)
Mọi thực thể mang nhiều năng lực gắn các Node/Adapter kế thừa từ các lớp `@abstract` sau (để không cần đa kế thừa) [2.3.2, 5.1.3]:
1. **`damageable.gd`** → `@abstract class DamageReceiverComponent extends Node`
   * `@abstract func apply_damage(payload: DamagePayload) -> DamageOutcome`
   * `@abstract func is_alive() -> bool`
   * `@abstract func get_faction() -> StringName`
2. **`stat_source.gd`** → `@abstract class StatSourceProvider extends RefCounted`
   * `@abstract func collect_modifiers(target_block: StatBlock) -> void`
3. **`interactable.gd`** → `@abstract class InteractableSensor extends Area3D`
   * `@abstract func can_interact(actor: Node3D) -> bool`
   * `@abstract func get_prompt_key() -> StringName`
   * `@abstract func execute_interact(actor: Node3D) -> Result`
4. **`persistent.gd`** → `@abstract class PersistenceParticipant extends RefCounted`
   * `@abstract func get_persistence_key() -> StringName`
   * `@abstract func serialize_state() -> Dictionary`
   * `@abstract func deserialize_state(raw_state: Dictionary) -> Result`
5. **`targetable.gd`** → `@abstract class TargetableAnchor extends Node3D`
   * `@abstract func get_lock_on_world_position() -> Vector3`
   * `@abstract func is_target_valid() -> bool`
   * `@abstract func get_target_priority() -> float`

### 3.3. `domain/kernel/value_objects/` (`M-22`)
1. **`damage_payload.gd`** → `class_name DamagePayload extends RefCounted`
   * `var attacker_entity_id: int`, `var skill_id: StringName`, `var base_power: float`, `var element: StringName`, `var hit_world_position: Vector3`, `var knockback_impulse: Vector3`, `var is_critical: bool`, `var poise_damage: float`
   * Kèm `DamageOutcome` (`final_damage: float`, `was_blocked: bool`, `was_lethal: bool`, `shield_absorbed: float`).
2. **`world_position.gd`** → `class_name WorldPosition extends RefCounted`
   * `var cell_coordinates: Vector2i`
   * `var local_offset: Vector3`
   * `func to_true_world(cell_size: float) -> Vector3`
   * `static func from_current_scene(scene_pos: Vector3, origin_offset: Vector3, cell_size: float) -> WorldPosition`
3. **`stat_snapshot.gd`** → `class_name StatSnapshot extends RefCounted`
   * Chứa giá trị cuối bất biến sau tính toán (`max_health`, `max_qi`, `attack_power`, `defense`, `crit_rate`, `crit_damage`, `move_speed`, `resistance_fire`, ...).
4. **`skill_cast_request.gd`** → `class_name SkillCastRequest extends RefCounted`
   * `var caster_id: int`, `var skill_id: StringName`, `var target_entity_id: int`, `var aim_direction: Vector3`

### 3.4. `domain/kernel/events/` (`M-23`)
* **`base.gd`** → `@abstract class DomainEventBase extends RefCounted` (`var timestamp_msec: int`, `var source_id: int`)
* **`catalog.gd`** → `class_name DomainEventNames extends RefCounted` (Chứa toàn bộ hằng `StringName` khóa cứng để không gõ sai chuỗi giữa các AI):
  * `const HIT_LANDED: StringName = &"combat.hit_landed"`
  * `const ENTITY_DIED: StringName = &"combat.entity_died"`
  * `const REALM_BREAKTHROUGH: StringName = &"cultivation.realm_breakthrough"`
  * `const QUEST_PROGRESSED: StringName = &"quest.progressed"`
  * `const REGION_CHANGED: StringName = &"world.region_changed"`
  * `const CELL_LOADED: StringName = &"world.cell_loaded"`
  * `const CELL_UNLOADING: StringName = &"world.cell_unloading"`
  * `const ORIGIN_SHIFTED: StringName = &"world.origin_shifted"`
  * `const ENVIRONMENT_EXPOSURE: StringName = &"environment.exposure_changed"`
  * `const ITEM_COLLECTED: StringName = &"inventory.item_collected"`
  * `const CURRENCY_CHANGED: StringName = &"economy.currency_changed"`
  * `const SKILL_CAST_STARTED: StringName = &"combat.skill_cast_started"`
* **Các lớp DTO tương ứng:** `hit_landed.gd` (`HitLandedEvent`), `entity_died.gd` (`EntityDiedEvent`), `realm_breakthrough.gd` (`RealmBreakthroughEvent`), `quest_progressed.gd` (`QuestProgressedEvent`), `region_changed.gd` (`RegionChangedEvent`), `environment_exposure.gd` (`EnvironmentExposureEvent`), `item_collected.gd` (`ItemCollectedEvent`), `currency_changed.gd` (`CurrencyChangedEvent`).

---

## MỤC 4 — ĐẶC TẢ TẦNG 2A & 2B: `domain/systems/` (`M-24` → `M-40`)

### 4.1. Bậc 2A (`M-24` → `M-28`)
1. **`attributes/` (`M-24`):**
   * `modifier.gd` → `class_name StatModifier` (`stat_key`, `operation`: `FLAT` / `PERCENT_ADD` / `PERCENT_MULT`, `value`, `source_tag`, `duration`)
   * `stat_block.gd` → `class_name StatBlock` (chỉ số gốc + danh sách modifier đang có hiệu lực + cờ bẩn `is_dirty`)
   * `calculator.gd` → `class_name StatCalculator` (`func compute_snapshot(block: StatBlock) -> StatSnapshot` — chỉ tính lại khi `is_dirty == true`).
2. **`locomotion/` (`M-25`):**
   * `motor.gd` → `class_name CharacterMotor extends RefCounted` (tính vận tốc dựa trên trọng lực, độ dốc sàn, tăng tốc/giảm tốc mượt)
   * `root_motion_driver.gd` → `class_name RootMotionDriver extends RefCounted` (trích xuất root motion từ `AnimationTree` cho chiêu thức chém lướt)
   * `water_traversal.gd` → `class_name WaterTraversal extends RefCounted` (chuyển sang bơi/lội khi chạm `PhysicsLayers.BIT_WATER_VOLUME`).
3. **`combat/` (`M-26`):**
   * `damage_math.gd` → `class_name DamageMath` *(Thuần toán học, chạy không cần SceneTree)*: `static func calculate_final_damage(payload: DamagePayload, attacker_stats: StatSnapshot, defender_stats: StatSnapshot, random_roll: float) -> DamageOutcome`
   * `pipeline.gd` → `class_name CombatPipeline` (nhận va chạm từ Hitbox, khóa lặp hit trong 1 đòn, kiểm tra I-Frame, tính `DamageMath`, trừ khiên/HP qua `DamageReceiverComponent`, kích hoạt Hitstop cục bộ và phát `HitLandedEvent`)
   * `health.gd` → `class_name HealthComponent extends DamageReceiverComponent`
   * `resource_pool.gd` → `class_name ResourcePool` (quản lý Linh lực `qi` và Thể lực `stamina`, hồi phục theo giây, tiêu hao nguyên tử)
   * `hitbox.gd` → `class_name HitboxCaster extends Node3D` *(Dùng `PhysicsDirectSpaceState3D.intersect_shape_into()` với `PhysicsShapeQueryParameters3D` và kết quả pre-allocated [3.1.8, 6.1.5] — **0 heap allocation**)*
   * `hurtbox.gd` → `class_name HurtboxArea extends Area3D` (thuộc Layer `BIT_PLAYER_HURTBOX` / `BIT_ENEMY_HURTBOX`, trỏ về `HealthComponent`)
   * `skill_runner.gd` → `class_name SkillRunner` (chạy pha Chiêu thức: Windup → Active Hit Frames → Recovery + Combo Window)
   * `status_runner.gd` → `class_name StatusRunner` (tick các hiệu ứng Độc, Thiêu đốt, Choáng, Hộ thuẫn theo mảng cố định không tạo rác)
   * `projectile_runner.gd` → `class_name ProjectileRunner` *(Bậc 2A bổ sung)*: Quản lý đạn phép pooled di chuyển theo quỹ đạo thẳng/đuổi mục tiêu, kiểm tra va chạm mỗi tick bằng `cast_motion_into()` / `intersect_ray_into()` [3.1.8, 6.1.5], tự thu hồi vào `ObjectPool` khi trúng hoặc hết tầm.
   * `area_hazard.gd` → `class_name AreaHazardController` *(Bậc 2A bổ sung)*: Quản lý trận pháp / vùng sát thương AoE theo thời gian (DoT) bằng danh sách thực thể đang đứng bên trong không cấp phát.
   * `targeting.gd` → `class_name TargetingResolver` *(Bậc 2A bổ sung)*: Soft-Lock & Hard Lock-on sử dụng truy vấn không gian pre-allocated, ưu tiên mục tiêu trước mặt / gần nhất / đang bị tấn công.
   * `loadout.gd` → `class_name SkillLoadout` *(Bậc 2A bổ sung)*: Lưu danh sách kỹ năng đã mở khóa, 4–6 ô kỹ năng gán nút bấm và bộ đếm hồi chiêu (Cooldowns).
4. **`navigation/` (`M-27`):**
   * `region_baker.gd` → `class_name NavigationRegionController` (quản lý kích hoạt `NavigationRegion3D` theo Cell và hỗ trợ chuyển đổi tọa độ khi Origin Shift).
   * `agent_optimizer.gd` → `class_name NavigationAgentOptimizer` (giãn tần suất cập nhật đường đi theo khoảng cách tới người chơi để tiết kiệm CPU).
5. **`world/` (`M-28`):**
   * `cell_streamer.gd` → `class_name WorldCellStreamer` (nạp/xả scene tĩnh từ `assets/world_regions/` qua `AssetLoader.request_threaded()`, phát `CELL_LOADED` / `CELL_UNLOADING` để Layer 3 sinh/hủy thực thể).
   * `origin_shifting.gd` → `class_name FloatingOriginShifter` (khi người chơi vượt bán kính `512.0m`, thực hiện đủ 6 bước đồng bộ: cộng `origin_offset`, cập nhật `g_world_origin_offset`, dịch nút thế giới, chỉnh path AI, xóa/dịch `Trail3D`, và gọi **`reset_physics_interpolation()`** cho toàn bộ thực thể động + Camera).
   * `cell_state.gd` → `class_name WorldCellState` (lưu trạng thái đã mở rương, boss đã diệt, vật cản đã phá theo `CellCoordinates`).
   * `lod_proxy.gd` → `class_name DistanceLodProxy` (tắt bóng đổ/vật lý/animation chi tiết ở cự ly xa).

### 4.2. Bậc 2B (`M-29` → `M-40`) — *Cô lập Tuyệt đối, Không gọi ngang*
1. **`player/` (`M-29`):**
   * `controller.gd` → `class_name PlayerController extends CharacterBody3D` (kết nối `Motor`, `InputBuffer`, `FiniteStateMachine`, `SkillRunner`, `Loadout`, cập nhật `g_player_world_position`).
   * `input_buffer.gd` → `class_name ActionInputBuffer` (lưu lệnh né/đánh trước `150ms` để combo mượt).
   * `character_assembler.gd` → `class_name PlayerVisualAssembler` (gắn `assets/actors/hero/prefab.tscn` và nạp `AnimationLibrary` từ `assets/shared_libraries/humanoid_animations/` ở runtime).
   * `states/`: `base.gd` (`EntityStateBase`), `idle.gd`, `move.gd`, `attack.gd`, `dodge.gd`, `hurt.gd`, `dead.gd`.
2. **`camera/` (`M-30`):**
   * `rig.gd` → `class_name CameraRigController extends Node3D` (cập nhật mượt đồng bộ với `Physics Interpolation` của `Player`).
   * `offset_rig.gd` → `class_name CameraOffsetRig extends Node3D` (xử lý FOV kick, rung camera và offset vai).
   * `anti_clip.gd` → `class_name CameraAntiClip` (**Bắt buộc dùng 5 tia `intersect_ray_into()`** pre-allocated [3.1.8, 6.1.5] theo `MASK_CAMERA_COLLISION`).
   * `shake.gd` → `class_name CameraShakeTrauma` (cường độ rung nhân hệ số `0.0–1.0` từ Cài đặt của người chơi).
   * `occlusion.gd` → `class_name CameraOcclusionFader` (làm mờ vật cản chen giữa camera và nhân vật).
   * `modes/`: `base.gd` (`CameraModeBase`), `first_person.gd`, `third_person.gd`, `lock_on.gd`, `cinematic.gd`.
3. **`artificial_intelligence/` (`M-31`):**
   * `director.gd` → `class_name AiCombatDirector` (cấp phát tối đa `2–3` Attack Token đồng thời để quái không đánh hội đồng loạn xạ cùng lúc).
   * `perception.gd` → `class_name AiPerceptionSensor` (**Bắt buộc dùng `intersect_ray_into()`** kiểm tra tầm nhìn [3.1.8, 6.1.5]).
   * `controller.gd` → `class_name EnemyAiController extends CharacterBody3D`.
   * `behavior_tree.gd`, `blackboard.gd`, `utility_evaluator.gd` (chạy tick giãn nhịp theo khoảng cách).
4. **`cultivation/` (`M-32`):**
   * `progression.gd` → `class_name CultivationProgression` (tích lũy Linh khí theo thời gian / đan dược / vị trí linh mạch).
   * `breakthrough.gd` → `class_name RealmBreakthroughService` (tính xác suất độ kiếp, cộng `StatModifier` vĩnh viễn và phát `REALM_BREAKTHROUGH`).
5. **`inventory/` (`M-33`):**
   * `bag.gd` → `class_name InventoryBag` (thêm/xóa/tách/gộp ô đồ, hỗ trợ `PersistenceParticipant`).
   * `equipment.gd` → `class_name EquipmentSlots` (trang bị vũ khí, pháp bảo, áo giáp và xuất `StatSourceProvider` cho `StatBlock`).
   * `stack.gd` → `class_name ItemStack` (`item_id`, `quantity`, `enhancement_level`).
6. **`economy/` (`M-34`):**
   * `wallet.gd` → `class_name CurrencyWallet` (Linh thạch, Cống hiến tông môn, chống tràn số âm).
   * `shop.gd` → `class_name MerchantShop` (mua/bán vật phẩm theo bảng giá `EconomyDefinition`).
   * `crafting.gd` → `class_name AlchemyAndForging` (kiểm tra nguyên liệu -> trừ đồ -> tạo đan dược/trang bị).
7. **`quest/` (`M-35`):**
   * `tracker.gd` → `class_name QuestTracker` (lắng nghe `ENTITY_DIED`, `ITEM_COLLECTED`, `REGION_CHANGED` qua `EventBus` được tiêm vào).
   * `condition_evaluator.gd` → `class_name QuestConditionEvaluator`.
8. **`dialogue/` (`M-36`):**
   * `runner.gd` → `class_name DialogueRunner` (chạy nút hội thoại JSON, thực thi hành động giao nhiệm vụ / mở cửa hàng).
   * `flag_evaluator.gd` → `class_name WorldFlagEvaluator`.
9. **`environment/` (`M-37`):**
   * `time_cycle.gd` → `class_name WorldTimeCycle` (chạy chu kỳ Ngày/Đêm và đẩy `g_time_of_day`).
   * `weather_director.gd` → `class_name WeatherDirector` (nội suy `g_world_wetness`, `g_wind_direction`, `g_wind_strength`; phát `ENVIRONMENT_EXPOSURE` khi nhân vật chui vào vùng `BIT_ENVIRONMENT_SENSOR` có mái che).
10. **`audio/` (`M-38`):**
    * `music_player.gd` → `class_name MusicPlayer` (Crossfade 2 kênh BGM theo vùng và trạng thái chiến đấu).
    * `sound_effects_player.gd` → `class_name SoundEffectsPlayer` (cài đặt `min_retrigger_milliseconds` 40–60ms theo ID âm thanh và ngưỡng đa âm tối đa để không vỡ tiếng).
    * `spatial_emitter.gd` → `class_name SpatialAudioPool` (pool các `AudioStreamPlayer3D` ưu tiên theo khoảng cách).
11. **`visual_effects/` (`M-39`):**
    * `spawner.gd` → `class_name VisualEffectsSpawner` (gộp không gian `< 0.5m`, giới hạn ngân sách hiệu ứng mỗi khung hình, giới hạn `<= 2` `OmniLight3D` động toàn cảnh, dùng `PoolVisualAdapter`).
    * `camera_overlay.gd` → `class_name CameraOverlayEffects` (điều khiển hiệu ứng viền máu thấp, lóe sáng kiếm khí trên lớp `CanvasLayer`).
    * `depth_compositor.gd` → `class_name DepthVfxCompositor extends CompositorEffect` (chỉ hoạt động trên `Forward+`/`Mobile` cho hiệu ứng khúc xạ/sương mù đọc Depth Buffer).
12. **`cinematics/` (`M-40`):**
    * `sequencer.gd` → `class_name CutsceneSequencer` (khóa input người chơi, chuyển Camera sang `CinematicCameraMode`, chạy chuỗi sự kiện và khôi phục trạng thái).

---

## MỤC 5 — ĐẶC TẢ SHADERS (`assets/shaders/` — `M-14`)

### 5.1. Bộ tệp Dùng chung (`assets/shaders/includes/`)
1. **`renderer_compat.gdshaderinc`:**
   * Dùng tiền xử lý `#if CURRENT_RENDERER == RENDERER_COMPATIBILITY` [3.2.1]:
     * Cung cấp `vec3 aoiverse_reconstruct_view_pos(vec2 screen_uv, float raw_depth, mat4 inv_proj)`: Trên `Compatibility` ánh xạ Z từ `[0,1]` sang `[-1,1]` [3.2.4, 3.2.6]; trên `Forward+`/`Mobile` giữ Reversed-Z Vulkan/Metal.
     * Cung cấp `vec3 aoiverse_tone_adapt(vec3 linear_color)`: Chuyển đổi cân bằng độ sáng khi `Compatibility` xuất ra bộ đệm sRGB LDR [3.2.6] nhằm bảo đảm lửa/kiếm khí không bị tối đen hoặc cháy trắng.
2. **`environment_globals.gdshaderinc`:**
   * Khai báo sẵn các `global uniform` từ Bảng Mục 1.3 (`g_world_origin_offset`, `g_wind_direction`, `g_wind_strength`, `g_world_wetness`, `g_time_of_day`).
   * Cung cấp hàm `vec3 aoiverse_true_world_pos(vec3 local_vertex, mat4 model_matrix)` trả về `(model_matrix * vec4(local_vertex, 1.0)).xyz + g_world_origin_offset` để hoa văn địa hình/nước không bao giờ bị nhảy vân khi dịch gốc tọa độ!
3. **`noise_math.gdshaderinc`:** Hàm Simplex/Voronoi/Anti-tiling nhẹ cho Mobile.

### 5.2. 7 Shaders Chính (`assets/shaders/`)
* `actor_master.gdshader`: Áo giáp, da, vải, phát sáng linh khí (Rim glow + Wetness darken + Dissolve khi quái chết).
* `world_terrain.gdshader`: Trộn 4 lớp vật liệu + Stochastic Anti-tiling dựa trên `aoiverse_true_world_pos` + bề mặt ướt khi mưa (`g_world_wetness`).
* `water_surface.gdshader`: Sóng kép + Phản chiếu (`#if CURRENT_RENDERER == RENDERER_FORWARD_PLUS` bật SSR nếu `g_enable_real_ssr`, còn `Mobile`/`Compatibility` dùng Cubemap/MatCap + Depth Foam chuẩn hóa qua `renderer_compat.gdshaderinc`).
* `foliage_wind.gdshader`: Lắc lư lá cỏ theo `g_wind_direction` & `g_wind_strength`, hỗ trợ Alpha Scissor (tránh Alpha Blend nặng overdraw trên Mobile).
* `sky_atmosphere.gdshader`: Bầu trời Ngày/Đêm theo `g_time_of_day` + Mây trôi.
* `particle_surface.gdshader`: Dành cho `GPUParticles3D` và `Trail3D` kiếm khí (Additive/Alpha, tương thích sRGB & Linear).
* `screen_overlay.gdshader`: Dành cho `camera_overlay.gd` (`shader_type canvas_item;`) làm mờ viền, giọt mưa bám ống kính, hiệu ứng tụ lực độ kiếp.

---

## MỤC 6 — ĐẶC TẢ TẦNG 3 & TẦNG 4 (`application/`, `user_interface/`, `bootstrap/`)

### 6.1. Tầng 3: `application/` (`M-41` → `M-45`)
* **Gốc `application/`:**
  * `flow.gd` (`class_name ApplicationFlow`): Máy trạng thái luồng ứng dụng (`BOOT` → `MAIN_MENU` → `LOADING` → `IN_GAME` ↔ `PAUSED`).
  * `input_router.gd` (`class_name InputRouter`): Phân luồng Keyboard/Mouse, Gamepad, Touch; tự phát tín hiệu `input_device_type_changed(device_type)` để UI tự đổi icon phím bấm.
  * `settings.gd` (`class_name UserSettingsService`): Lưu/đọc cấu hình người chơi (`quality_preset`, `target_fps`, `camera_shake_scale`, `touch_layout`, `language`, `volume_buses`); áp dụng quy tắc khóa FPS theo ước số tần số quét và kiểm soát `swappy_mode` [5.2.1, 5.2.3].
  * `lifecycle.gd` (`class_name ApplicationLifecycle`): Lắng nghe Pause/Resume/Quit; có bộ **debounce `300ms`** chống Android Vulkan bắn sự kiện Pause 2 lần [7.4.3], gọi `SaveCoordinator.flush_emergency_on_pause()`, và áp dụng lại `Engine.max_fps` sau Resume.
* **`application/session/` (`M-41`):**
  * `assembly.gd` (`class_name SessionAssembler`): Đọc toàn bộ `data/catalog` & `balance`, khởi tạo toàn bộ hệ thống Layer 2A & 2B, **tiêm `TypedEventBus`, `MultiChannelClock`, `ObjectPool`, `SeededRandomGenerator`**, gắn các Capability Component và đăng ký vào `CapabilityRegistry`.
  * `runner.gd` (`class_name SessionRunner extends Node`): Điều hành vòng lặp chạy phiên chơi và thực thi **Clean Teardown Gate** khi thoát ra Menu hoặc tải khe lưu khác (`Pause` → `Clear Combat & AI` → `Flush Save` → `Release ObjectPools` → `Unload Cells` → `Assert event_bus.get_subscriber_count() == baseline` → `Reset Clocks & Global Uniforms`).
  * `population.gd` (`class_name WorldPopulationCoordinator`): Lắng nghe `CELL_LOADED` và `CELL_UNLOADING` từ `WorldCellStreamer` (2A) để sinh/thu hồi Quái vật (2B), NPC (2B), Rương (3), và giữ trạng thái theo `WorldCellState`.
* **`application/coordinators/` (`M-42`):**
  * `loot.gd` (`LootCoordinator`), `rewards.gd` (`RewardsCoordinator`), `interact.gd` (`InteractionCoordinator`), `travel.gd` (`FastTravelCoordinator` — chuyển vùng đa Cell + màn hình Loading + dịch chuyển an toàn), `death_respawn.gd` (`DeathRespawnCoordinator` — xử lý hồi sinh tại điểm lưu, đặt lại aggro quái/boss).
* **`application/persistence/` (`M-43`):**
  * `coordinator.gd` (`SaveCoordinator`), `bundle.gd` (`SaveBundle` — gom toàn bộ `PersistenceParticipant` + `WorldPosition`), `migrator.gd` (`SaveSchemaMigrator` — nâng cấp định dạng phiên bản save cũ lên mới), `recovery.gd` (`QuarantineRecovery`).
* **`application/view_models/` (`M-44`) — Cầu nối Bắt buộc cho UI:**
  Mỗi ViewModel nhận `TypedEventBus` ở Layer 3, lắng nghe Event của Domain rồi phát `signal` thuần túy cho Layer 4 (`user_interface/`):
  * `heads_up_display.gd` (`HudViewModel`): `signal health_changed(current: float, maximum: float)`, `signal qi_changed(...)`, `signal realm_updated(realm_name: String)`, `signal cooldown_updated(slot_index: int, remaining: float)`, `signal interact_prompt_changed(visible: bool, label: String)`.
  * `inventory.gd` (`InventoryViewModel`), `cultivation.gd` (`CultivationViewModel`), `quest.gd` (`QuestViewModel`), `dialogue.gd` (`DialogueViewModel`), `shop_and_crafting.gd` (`ShopCraftingViewModel`), `world_map.gd` (`WorldMapViewModel`), `settings.gd` (`SettingsViewModel`).
* **`application/live_operations/` (`M-45`):**
  * `asset_packs.gd` (`AssetPackDownloader` — giao tiếp Plugin Native Android Play Asset Delivery v2 cho gói `on-demand` + gọi `load_resource_pack_async` [7.2.1, 7.2.2]), `patcher.gd` (`RemotePatcher` — kiểm tra chữ ký Ed25519 + SHA-256 trước khi nạp `.pck`), `remote_config.gd`, `privacy_account.gd` (`PrivacyAndAccountCompliance`).

### 6.2. Tầng 4: `bootstrap/` (`M-50`) & `user_interface/` (`M-46` → `M-49`)
* **`bootstrap/capabilities.gd`** → `class_name HardwareCapabilitiesProbe`:
  * Khởi chạy kiểm tra 2 nhánh: Nếu `RenderingServer.get_rendering_device() != null`, đọc VRAM/tên thiết bị Vulkan/Metal; nếu là `null` (`gl_compatibility`), đọc `get_video_adapter_name()`, tổng RAM và đối chiếu danh sách GPU hỗ trợ để trả về `CapabilityReport` (mở khóa Preset & cho biết máy có nâng lên `Mobile`/`Forward+` khi khởi động lại được hay không) [4.2.4, 4.2.7].
* **`bootstrap/warmup.gd`** → `class_name ShaderPipelineWarmup`:
  * Chạy từng lát thời gian (`time-sliced`, tối đa 1–2 material mỗi frame) qua danh sách toàn bộ Material/VFX lõi trên **cả 3 trình kết xuất** (`Forward+`, `Mobile`, `Compatibility`) trong màn hình Loading để ngăn khựng driver GPU trên Mobile [6.2.2, 6.2.8].
* **`bootstrap/entry.gd`**: Gắn trên `entry.tscn`, gọi `App.boot_core_services()`, chạy Probe & Warmup, nạp `ApplicationFlow`, gọi `App.mount_developer_overlay_if_debug()`.
* **`user_interface/` (`M-46` → `M-49`):**
  * Mỗi màn hình/bảng có `view.gd` (chỉ nhận tham chiếu tới `ViewModel` tương ứng từ `ApplicationFlow`, tuyệt đối không chạm vào `domain/`).
  * `screens/settings/touch_layout_editor.gd`: Cho phép kéo thả vị trí và chỉnh tỷ lệ kích thước các nút `widgets/touch_controls.gd`, lưu tọa độ về `UserSettingsService`.

---

## MỤC 7 — ĐẶC TẢ CÔNG CỤ & KIỂM THỬ (`tests/` & `tools/` — `M-51` → `M-54`)

1. **`tests/` (`M-51` — Chạy được hoàn toàn với `godot --headless`):**
   * `foundation/`: `pool_stress.gd` (test `STEAL_OLDEST` & `clear_points`), `result_and_bus.gd`, `json_coercion.gd`.
   * `data/`: `schema_validation.gd`, `cross_reference.gd`, `localization_glyphs.gd` (kiểm tra toàn bộ ký tự có dấu trong `vi.po` đều có trong Font).
   * `combat/`: `damage_math.gd`, `pipeline_zero_alloc.gd` (đo `Performance.get_monitor(Performance.MEMORY_STATIC)` và số lượng object trong vòng lặp 1000 hit), `projectile_pool.gd`.
   * `integration/`: `gameplay_loop.gd`, `persistence_atomic.gd` (giả lập hỏng file chính -> kiểm tra tự khôi phục `.bak1` -> kiểm tra cách ly file lỗi sang Quarantine), `origin_shifting.gd` (kiểm tra `WorldPosition` trước/sau dịch gốc).
   * `benchmarks/`: `combat_stress.gd`, `memory_soak.gd` (kiểm tra số Orphan Nodes `== 0`), `frame_pacing.gd`.
2. **`tools/` (`M-52` → `M-54` — Bị loại bỏ 100% lúc Export Release):**
   * `data_validator/command_line.gd`, `schema_checker.gd`, `cross_reference_checker.gd`: Kiểm tra 14 JSON Schemas, tham chiếu ID chéo, phát hiện vòng lặp trong Quest/Dialogue, kiểm tra ký tự Tiếng Việt. Trả mã thoát `0` (Pass) hoặc `!= 0` (Fail) cho CI.
   * `developer_overlay/debug_panel.gd`, `cheat_commands.gd`: Hiển thị FPS, RAM, Draw Calls, Cell hiện tại, nút bật/tắt bất tử/tăng cảnh giới. Chỉ được nạp động qua `App.mount_developer_overlay_if_debug()`.
   * `release_auditor/package_inspector.gd`, `elf_alignment_checker.gd`: Đọc trực tiếp file `.pck` và `.aab` sau khi export để khẳng định **0 tệp thuộc `tools/` hoặc `tests/`** bị đóng gói lọt, và toàn bộ `.so` bên trong `.aab` đạt chuẩn căn lề **16 KB ELF Alignment** [3.4.9].
   * `build_scripts/uid_sync.gd`, `ci_verify.gd`: Tự động quét và sinh `.uid` còn thiếu qua `godot --headless --import` trước khi chạy test hoặc commit.
