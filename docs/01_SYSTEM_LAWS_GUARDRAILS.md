# 01. SYSTEM LAWS & GUARDRAILS (LUẬT THÉP & CHỐT CHẶN KỸ THUẬT)
**DOCUMENT ID:** `DOC-01` | **ENGINE:** Godot 4.7.2 Stable (GDScript 2.0) | **TARGET:** Android & iOS (Mobile Renderer)

> **CHỈ THỊ BẮT BUỘC CHO AI:** Đây là tài liệu luật tối cao của dự án. Mọi tệp mã nguồn, cấu trúc dữ liệu, cảnh (Scene) và tài nguyên sinh ra trong dự án này **BẮT BUỘC** tuân thủ 100% các quy tắc dưới đây. Bất kỳ dòng code nào vi phạm dù chỉ 1 điều đều bị coi là lỗi nghiêm trọng (Critical Defect) và phải viết lại ngay lập tức.

---

## 1. CÁC LỆNH CẤM TUYỆT ĐỐI (ZERO-TOLERANCE PROHIBITIONS)

1. **CẤM PC, Dedicated Server & Multiplayer/Co-op:**
   * Dự án này là **100% Pure Offline Singleplayer Mobile Action-RPG**.
   * **CẤM** tạo `dedicated.tscn`, `client.tscn`, cấu hình export Windows/Linux/macOS, hoặc bất kỳ mã nguồn nào liên quan đến `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer`, `MultiplayerSpawner`, `MultiplayerSynchronizer`, hay RPC mạng.
   * Game phải chạy mượt mà 100% khi thiết bị bật chế độ máy bay (Offline hoàn toàn).
2. **CẤM Cấp Phát Bộ Nhớ Lúc Đang Chơi (Zero-Runtime-Allocation):**
   * **CẤM** gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` bên trong vòng lặp gameplay (`_process`, `_physics_process`, hệ thống chiến đấu, hệ thống AI, hệ thống nhặt đồ, hệ thống di chuyển).
   * Toàn bộ tài nguyên, Shader và các bể đối tượng (Pools) phải được nạp và cấp phát **1 lần duy nhất** lúc khởi động (`BootScreen`). Trong trận chỉ được phép **Lấy từ Pool -> Bật (`visible = true`) -> Tắt (`visible = false`) -> Trả về Pool**.
3. **CẤM Chia Bản Đồ Thành Các File Chunk `.tscn`:**
   * **CẤM** thiết kế Chunk dưới dạng các mảnh địa hình `.tscn` riêng lẻ bị load/unload.
   * Thế giới là một thực thể dữ liệu thống nhất duy nhất (`WorldState`) và một bản đồ liên tục duy nhất (`world_scene.tscn`). **Chunk (`32.0m x 32.0m`) chỉ là các ô lưới tọa độ ảo (Spatial Visibility Cells)** dùng để lọc Bật/Tắt hiển thị quanh người chơi.
4. **CẤM Dùng Chung Một Bể Đối Tượng Tổng Hợp:**
   * **CẤM** nhét chung Quái vật, VFX, Âm thanh và UI vào cùng một mảng `Array[Node3D]`. Bắt buộc tách biệt 4 bể chuyên biệt (`ActorPool`, `VFXPool`, `AudioPool`, `FloatingUIPool`).
5. **CẤM Tắt Game Hoặc Giải Phóng RAM Khi Người Dùng Ẩn Ứng Dụng:**
   * Khi người dùng bấm nút Home, chuyển sang lướt web/xem phim, nghe điện thoại hoặc khóa màn hình (`NOTIFICATION_APPLICATION_PAUSED`), **CẤM** xóa Pool hay gọi `quit()`. Chỉ tạm dừng vòng lặp 60Hz, tắt tiếng và ghi Checkpoint Save an toàn, giữ nguyên 100% RAM để quay lại chơi tiếp ngay lập tức.
6. **CẤM Chạy Logic Chiến Đấu Ở Tần Số Thấp (20Hz):**
   * **CẤM** giảm tốc độ mô phỏng xuống 20 TPS. Vòng lặp chiến đấu bắt buộc chạy cố định ở **60Hz (`16.67ms/tick`)**.
7. **CẤM Thuê VPS / MySQL Cho Dữ Liệu Người Chơi:**
   * Toàn bộ tiến trình người chơi phải lưu cục bộ trên thiết bị bằng kiến trúc **LevelDB-style (`BinaryWalStorage`: MemTable + WAL CRC32 + ZSTD)**.
8. **CẤM Chặn/Dừng Ứng Dụng Khi Hot-Update Lỗi Hoặc Offline:**
   * Nếu tính năng Hot-Update bị tắt bởi Dev, hoặc thiết bị mất mạng, hoặc server chưa có file `.pck`, game **TUYỆT ĐỐI KHÔNG** được treo hay báo lỗi chặn người chơi vào game.

---

## 2. QUY TẮC ĐẶT TÊN & KIẾN TRÚC CHUẨN STUDIO AAA

1. **Đặt Tên Class & Autoload Chuẩn Game Engine:**
   * Sử dụng các định danh chuẩn mực của ngành phát triển game chuyên nghiệp:
     * `GameInstance` (Thực thể trung tâm điều phối vòng đời game và khởi tạo Subsystems).
     * `PlatformLifecycle` (Giao tiếp hệ điều hành Android/iOS: Suspend vs Graceful Shutdown).
     * `GameplayEvents` (Kênh phát/nhận sự kiện nội bộ phi tập trung).
     * `UserSettings` (Quản lý cấu hình phần cứng, đồ họa, bán kính culling, âm thanh).
     * `DataRegistry` (Kho tra cứu dữ liệu tĩnh `O(1)`).
   * **CẤM** đặt tên mang tính phần mềm hành chính như `AppKernel`, `AppLifecycle`, `StaticCatalog`, `Utils`, `Helper`.
2. **Quy Tắc Đặt Tên File & Biến (GDScript 2.0):**
   * Tên file 100% `snake_case.gd`, không lặp lại tên thư mục cha (ví dụ: trong `rendering/` đặt tên là `vfx_pool.gd`, không đặt `rendering_vfx_pool.gd`).
   * Tên lớp (`class_name`) viết dạng `PascalCase` khớp chính xác với tên file.
   * Hằng số (`const`) viết dạng `UPPER_SNAKE_CASE`.
   * Biến và hàm nội bộ (`private`) bắt đầu bằng dấu gạch dưới `_` (`_memtable`, `_compute_checksum()`).
   * Tất cả ID tra cứu (kỹ năng, vật phẩm, âm thanh, VFX) sử dụng kiểu `StringName` (`&"slash_heavy"`) để so sánh bằng con trỏ bộ nhớ `O(1)`.

---

## 3. CHỐT CHẶN KỸ THUẬT BIÊN DỊCH GODOT 4.7.2 (COMPILER & RUNTIME SAFETY)

Mọi tệp `.gd` sinh ra phải vượt qua trình biên dịch Godot 4.7.2 với **0 Lỗi (Errors)** và **0 Cảnh Báo (Warnings)**:

1. **100% Static Typing (Định Kiểu Tĩnh Tuyệt Đối):**
   * Mọi biến cục bộ, biến thành viên, tham số hàm và kiểu trả về đều phải ghi rõ kiểu dữ liệu:
     * Đúng: `var active_actors: Array[CombatActor] = []`
     * Sai: `var active_actors = []`
2. **Chống Lỗi Chia Số Nguyên (`INTEGER_DIVISION`):**
   * Luôn ép kiểu `float()` cho ít nhất một toán hạng trước khi thực hiện phép chia:
     * Đúng: `var ratio: float = float(current_hp) / float(max_hp)`
     * Sai: `var ratio: float = current_hp / max_hp`
3. **Băm Dữ Liệu (Hashing) Chuẩn Godot 4.7.2:**
   * Tuyệt đối không gọi `.md5_text()` hay `.sha256_text()` trực tiếp trên `PackedByteArray` (không tồn tại trong API Godot 4).
   * Bắt buộc khởi tạo `var ctx: HashingContext = HashingContext.new()`, gọi `ctx.start(HashingContext.HASH_SHA256)`, `ctx.update(bytes)`, và `ctx.finish().hex_encode()`.
4. **An Toàn Toán Học Vector3 & Basis:**
   * Trước khi gọi `Basis.looking_at(direction, Vector3.UP)`, bắt buộc kiểm tra độ dài vector và góc song song với trục `UP`:
     ```gdscript
     if direction.length_squared() > 0.001:
         var norm_dir: Vector3 = direction.normalized()
         if absf(norm_dir.dot(Vector3.UP)) < 0.98:
             target_basis = Basis.looking_at(norm_dir, Vector3.UP)
     ```
5. **Tránh Trùng Tên Thuộc Tính Lớp Cha (`Node` / `Node3D` / `Control`):**
   * Không đặt tên biến cục bộ là `name`, `position`, `rotation`, `scale`, `owner`, `process`, `visible` bên trong các lớp kế thừa từ `Node`.
6. **Chuẩn Renderer Di Động:**
   * Chỉ sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` cho tính năng chỉnh độ phân giải 3D (`Render Scale`). Cấm dùng FSR2 hay MetalFX để tránh crash trên các chip GPU Android tầm trung.
