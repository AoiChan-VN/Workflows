# TDD-01: CORE ENGINE ARCHITECTURE & SUBSYSTEM FRAMEWORK
**DOCUMENT ID:** `TDD-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)
**MODULE PATH:** `res://source/engine/core/` | **REUSABILITY:** 100% Game-Agnostic Core Framework

> **CHỈ THỊ BẮT BUỘC CHO AI:** Toàn bộ thư mục `res://source/engine/` là **Hạ tầng Engine lõi tái sử dụng 100%** (tương đương kiến trúc `UGameInstance` + `UGameInstanceSubsystem` của Unreal Engine). Tầng này **TUYỆT ĐỐI KHÔNG ĐƯỢC PHÉP** chứa bất kỳ logic, tên biến hay dữ liệu đặc thù nào của trò chơi hiện tại (không tên chiêu thức, không tên quái vật, không logic túi đồ hay hệ thống bay). Khi sao chép `res://source/engine/` sang một dự án game mới, toàn bộ hạ tầng này phải biên dịch và chạy ngay lập tức mà không cần sửa đổi.

---

## 1. TỆP CẤU HÌNH `project.godot` CHUẨN PRODUCTION MOBILE

AI phải khởi tạo tệp `res://project.godot` với chính xác các tham số tối ưu phần cứng di động và bật sẵn các cờ quan trọng (`physics_interpolation`, `use_occlusion_culling`, `shader_globals`, và **duy nhất 1 Autoload `GameEngine`**):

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
sensors/enable_gyroscope=true
sensors/enable_accelerometer=true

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

---

## 2. LUẬT THÉP KỸ THUẬT & CHỐT CHẶN BIÊN DỊCH GODOT 4.7.2

Mọi tệp mã nguồn `.gd` trong toàn bộ dự án (cả `engine/` và `gameplay/`) phải tuân thủ 8 luật thép sau để vượt qua trình biên dịch Godot 4.7.2 với **0 Errors & 0 Warnings**:

1. **100% Pure Offline Singleplayer Mobile:**
   * Cấm tạo `dedicated.tscn`, cấm cấu hình export Windows/Linux/macOS, cấm dùng `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer` hay bất kỳ RPC mạng nào. Game vận hành 100% độc lập kể cả khi bật chế độ máy bay.
2. **Nghiêm Cấm Lạm Dụng Autoload:**
   * Duy nhất `GameEngine` được phép nằm trong `[autoload]`. Mọi hệ thống con đều kế thừa `EngineSubsystem` và đăng ký qua `GameEngine.register_subsystem()`.
3. **Zero-Runtime-Allocation (Cấm cấp phát rác lúc đang chơi):**
   * Tuyệt đối cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` bên trong vòng lặp gameplay (`_process`, `_physics_process`, hệ thống chiến đấu, AI, nhặt đồ, di chuyển). Mọi đối tượng động phải lấy từ các bể chuyên biệt (`Pools`).
4. **100% Static Typing (Định kiểu tĩnh tuyệt đối):**
   * Mọi biến cục bộ, biến thành viên, tham số và kiểu trả về phải khai báo tường minh kiểu dữ liệu (`var items: Array[Dictionary] = []`, `var lookup: Dictionary[StringName, Variant] = {}`).
   * Mọi ID tra cứu (kỹ năng, vật phẩm, VFX, âm thanh, loài sinh vật) bắt buộc dùng `StringName` (`&"id_name"`) để so sánh địa chỉ bộ nhớ `O(1)`.
5. **Chống Lỗi Chia Số Nguyên (`INTEGER_DIVISION`):**
   * Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tính tỷ lệ/phần trăm.
6. **Hashing Chuẩn Godot 4.7.2:**
   * Bắt buộc sử dụng `HashingContext` (`HASH_SHA256` hoặc `HASH_MD5`) + `.hex_encode()`, cấm gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
7. **An Toàn Vector3 & `Basis.looking_at()`:**
   * Luôn kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at(dir, Vector3.UP)`.
8. **Chống Trùng Tên Thuộc Tính Node & Chuẩn Mobile Renderer:**
   * Không đặt tên biến cục bộ là `name`, `position`, `rotation`, `scale`, `visible`, `owner` trong lớp kế thừa `Node`.
   * Chỉ sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode=0`) cho thanh trượt Render Scale; cấm dùng MSAA 8x, FSR2 hay MetalFX trên Mobile Renderer.

---

## 3. KIẾN TRÚC `GameEngine` & `EngineSubsystem` (`res://source/engine/core/`)

### 3.1. Quy Chuẩn Đặt Tên & Tách Biệt Giao Tiếp
* Tất cả hệ thống con kế thừa từ `EngineSubsystem` đều có vòng đời 3 pha đồng bộ:
  1. `on_subsystem_init(engine: GameEngine) -> void`: Khởi tạo cấu trúc nội bộ, mở kết nối ổ đĩa, cấp phát bộ nhớ tĩnh.
  2. `on_subsystem_ready() -> void`: Đăng ký lắng nghe tín hiệu từ `SignalSubsystem` sau khi toàn bộ các Subsystem khác đã được khởi tạo xong.
  3. `on_subsystem_shutdown() -> void`: Xả dữ liệu lần cuối xuống đĩa và giải phóng bộ nhớ theo thứ tự ngược lại (`LIFO` — hệ thống khởi tạo sau cùng sẽ tắt đầu tiên).

### 3.2. Chuỗi Khởi Động 6 Pha Tại `BootScreen` (`boot_sequence`)
Khi `res://source/main.tscn` chạy lên, `GameEngine` điều phối quá trình nạp 100% tài nguyên thường trú vào RAM qua **6 pha tuần tự**, phát tín hiệu `boot_progress_changed(percent: float, status_key: StringName)` để cập nhật thanh tiến trình trên UI:

* **Pha 1 (`0% -> 15%`) — `ConfigSubsystem` & `SignalSubsystem`:**
  * Nạp `user://config/preferences.cfg` qua `ConfigFile`. Nếu chưa tồn tại, tự động khảo sát phần cứng thiết bị (tần số quét màn hình `DisplayServer.screen_get_refresh_rate()`, số nhân CPU `OS.get_processor_count()`) để thiết lập Preset tối ưu.
* **Pha 2 (`15% -> 35%`) — `LiveOpsSubsystem` (Fail-Safe CDN):**
  * Kiểm tra cờ `hot_update_enabled` trong `live_ops_config.json`. Nếu bật và có kết nối mạng, đối chiếu `version.json` trên Cloudflare Pages / GitHub Pages, tải và mount `user://patches/active_patch.pck`. Nếu Offline hoặc tắt tính năng -> Bỏ qua trong `< 5ms`, tuyệt đối không chặn game.
* **Pha 3 (`35% -> 50%`) — `SaveSubsystem` (LevelDB WAL + ZSTD):**
  * Mở `BinaryWalStorage` tại `user://saves/slot_0/`, nạp `profile.sst` & `world_delta.sst`, chạy lại (`Replay`) nhật ký `active.wal` để phục hồi tiến trình đến mili-giây cuối cùng.
* **Pha 4 (`50% -> 65%`) — `CatalogSubsystem` & `LocaleSubsystem`:**
  * Nạp 100% tệp JSON thông số cân bằng (`items`, `skills`, `species`, `actors`, `mounts`, `status_effects`) vào bộ nhớ `O(1)`.
  * Nạp tệp chuỗi ngắn (`.po`) của ngôn ngữ đang chọn vào `TranslationServer` C++.
* **Pha 5 (`65% -> 80%`) — `ShaderCacheSubsystem` (`PSOPrewarmer`):**
  * Gắn toàn bộ `Material` chứa `.gdshader` lên các `QuadMesh` ẩn và render qua 2 khung hình để ép GPU Driver biên dịch sẵn 100% mã máy Shader.
* **Pha 6 (`80% -> 100%`) — Cấp Phát Tĩnh 5 Bể Đối Tượng Chuyên Biệt:**
  * Cấp phát theo từng mẻ (batch) mỗi khung hình để UI không bị đứng hình: `ActorPool`, `CompanionPool`, `VFXPool`, `AudioPool`, `FloatingUIPool`.
  * Sau khi đạt `100%`, gọi `GameEngine.finalize_subsystem_bindings()` và mở khóa giao diện người chơi.
