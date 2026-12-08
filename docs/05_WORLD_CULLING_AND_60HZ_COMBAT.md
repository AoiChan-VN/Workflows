# 05. WORLD CULLING GRID & 60HZ ACTION COMBAT
**DOCUMENT ID:** `DOC-05` | **MODULE PATHS:** `res://source/engine/spatial/`, `source/gameplay/world/`, `source/gameplay/combat/`, `source/gameplay/actors/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`, `DOC-03`

> **MỤC TIÊU KIẾN TRÚC:** Xây dựng thế giới mở liền mạch dưới dạng một thực thể dữ liệu thống nhất (`WorldState`) kết hợp hệ thống lọc hiển thị theo lưới tọa độ ảo (`WorldCullingGrid` 32m x 32m) giúp tối ưu GPU/CPU Mobile mà tuyệt đối không chia nhỏ thế giới thành các file `.tscn` rời rạc, đồng thời thiết lập vòng lặp chiến đấu hành động tốc độ cao cố định **60Hz** với **Input Buffering** và **Hit-Stop**.

---

## 1. BẢN CHẤT THẾ GIỚI & LƯỚI LỌC HIỂN THỊ (`WorldState` & `WorldCullingGrid`)

### 1.1. Thế Giới Thống Nhất (`res://source/gameplay/world/world_state.gd`)
* **Nguồn Chân Lý Duy Nhất (Single Source of Truth):**
  * Toàn bộ thế giới là một thực thể dữ liệu liên tục và duy nhất nằm trên RAM, lưu giữ trạng thái sống/chết của thực thể, vị trí Player, rương báu đã mở, Boss đã hạ, vật phẩm đang nằm trên đất.
  * Cảnh 3D của thế giới (`res://source/gameplay/world/world_scene.tscn`) là một bản đồ liên tục duy nhất chứa địa hình nền, kiến trúc, thực vật (`MultiMeshInstance3D`), và mặt nước (`MeshInstance3D`).
  * Toàn bộ tài nguyên của `WorldScene` được nạp **1 lần duy nhất** lúc khởi động tại `BootScreen`.

### 1.2. Lưới Lọc Hiển Thị Không Gian (`res://source/engine/spatial/world_culling_grid.gd`)
* **Định Nghĩa Chính Xác Về Chunk:**
  * **Chunk (`32.0m x 32.0m`) KHÔNG PHẢI là bản đồ nhỏ, KHÔNG PHẢI file `.tscn`, và KHÔNG CÓ QUYỀN thay đổi dữ liệu thế giới.**
  * Chunk chỉ là các **ô lưới không gian ảo (`Vector2i(chunk_x, chunk_z)`)** đóng vai trò bộ lọc Bật/Tắt hiển thị (Spatial Visibility Culling) xung quanh vị trí của Player.
* **Cơ Chế Vận Hành 3 Bước:**
  1. **Đăng Ký Tham Chiếu Lúc Khởi Tạo (`register_visual(node, world_pos)`):**
     * Các cụm đối tượng hiển thị trong `WorldScene` (nhóm cây, cụm đá, kiến trúc, thực thể quái vật) được tính tọa độ ô lưới `Vector2i(floori(x / 32.0), floori(z / 32.0))` và đưa tham chiếu vào bảng băm `_buckets: Dictionary[Vector2i, Array]`.
  2. **Lọc Hiển Thị Theo Bán Kính (`update_culling_window(player_pos, render_radius, force)`):**
     * Tham số `render_radius` lấy trực tiếp từ thanh trượt **Render Distance (`2` đến `8` Chunks)** trong Menu Settings.
     * Tính tập hợp các ô lưới nằm trong hình tròn bán kính `render_radius` quanh Player theo công thức: `(dx * dx + dz * dz) <= (render_radius * render_radius + 1)`.
     * **Ô lưới ra khỏi vùng nhìn:** Đặt `visible = false` và `process_mode = Node.PROCESS_MODE_DISABLED` (ngừng render GPU và ngừng chạy script cập nhật khung hình, nhưng vẫn giữ nguyên dữ liệu trên RAM).
     * **Ô lưới bước vào vùng nhìn:** Đặt `visible = true` và `process_mode = Node.PROCESS_MODE_INHERIT`.
  3. **Đồng Bộ Sương Mù Tầm Xa (`EnvironmentFX`):**
     * Tự động cập nhật `Environment.fog_depth_end = float(render_radius) * 32.0` và `fog_depth_begin = fog_depth_end * 0.65` để che phủ ranh giới bật/tắt hiển thị một cách mượt mà, tự nhiên trên màn hình điện thoại.

---

## 2. MÔ PHỎNG CHIẾN ĐẤU HÀNH ĐỘNG 60HZ (`res://source/gameplay/combat/`)

### 2.1. Đồng Hồ Chiến Đấu Cố Định 60Hz (`combat_clock.gd`)
* Vòng lặp chiến đấu chạy trong `_physics_process(delta)` với `physics/common/physics_ticks_per_second = 60` (`delta = 0.01667s`), loại bỏ hoàn toàn độ trễ thao tác của cơ chế 20Hz cũ.
* **Bộ Đệm Lệnh Đầu Vào (`Input Buffering — 0.15s`):**
  * Khi người chơi đang thực hiện hoạt ảnh chém hoặc lướt và bấm trước nút kỹ năng tiếp theo trong khoảng `150ms` cuối của đòn đánh hiện tại, lệnh đó được lưu vào `_buffered_action: StringName` kèm thời điểm bấm `_buffer_timestamp: float`.
  * Ngay khung hình đầu tiên nhân vật thoát khỏi trạng thái khóa hoạt ảnh (`Recovery Frame`), `CombatClock` tự động kích hoạt ngay đòn đánh trong bộ đệm, giúp chuỗi combo diễn ra mượt mà trên màn hình cảm ứng.
* **Hiệu Ứng Khựng Va Chạm (`Hit-Stop — 0.04s`):**
  * Khi đòn đánh chí mạng hoặc kỹ năng hạng nặng trúng mục tiêu, hệ thống giảm `Engine.time_scale = 0.05` trong `0.04s` thời gian thực (sử dụng `get_tree().create_timer(0.04, true, false, true)` để bỏ qua `time_scale`), tạo lực tác động đầm tay chuẩn game hành động AAA.

### 2.2. Công Thức Chiến Đấu Thuần Toán Học (`combat_formulas.gd`)
* Tập hợp các hàm tĩnh (`static func`) thuần dữ liệu, không phụ thuộc Node hay SceneTree:
  * Tính sát thương đầu ra: `final_dmg = maxf(1.0, (atk * skill_multiplier) * (100.0 / (100.0 + def)))`.
  * Tính bạo kích: So sánh xác suất `randf() < crit_rate` để nhân với `crit_damage` (mặc định `1.5x`).
  * Ép kiểu `float()` tuyệt đối trong mọi phép chia để tránh lỗi `INTEGER_DIVISION` của Godot 4.7.2.

---

## 3. KIẾN TRÚC THỰC THỂ 3D & CAMERA HÀNH ĐỘNG (`res://source/gameplay/actors/`)

### 3.1. Lớp Nền Thực Thể Chiến Đấu (`combat_actor.gd`)
* Dùng chung cho cả Nhân vật chính (`Player`) và Quái vật (`Mob` lấy từ `ActorPool`).
* **Máy Trạng Thái Hữu Hạn (Finite State Machine):**
  * `STATE_IDLE`: Đứng chờ / Hồi phục thể lực.
  * `STATE_MOVE`: Di chuyển theo vector điều hướng từ `TouchRig` hoặc AI.
  * `STATE_ATTACK`: Đang xuất chiêu (chia làm 3 pha rõ ràng: *Startup -> Active Hitbox -> Recovery*).
  * `STATE_DODGE`: Lướt né đòn kèm khung hình bất tử (`Invulnerability Frames — 0.25s`).
  * `STATE_STAGGER`: Bị choáng / đẩy lùi khi trúng đòn nặng.
  * `STATE_DEAD`: Hết HP -> Phát hiệu ứng tan biến từ `VFXPool` -> Rơi vật phẩm từ `ActorPool` -> Thu hồi về bể.
* **Phản Hồi Trúng Đòn Tối Ưu GPU:** Thay vì đổi Material hay tạo đèn nháy, chỉ cập nhật tham số `set_instance_shader_parameter(&"hit_flash", 1.0)` và giảm dần về `0.0` trong `0.12s` để giữ nguyên GPU Batching.

### 3.2. Camera Hành Động Di Động (`action_camera.gd`)
* Góc nhìn thứ 3 bám theo nhân vật bằng nội suy mượt (`lerpf` / `slerp`), hỗ trợ xoay tự do khi vuốt nửa phải màn hình cảm ứng.
* **Khóa Mục Tiêu Thông Minh (Soft & Hard Lock-on):** Tự động xoay nhẹ góc nhìn về phía kẻ địch gần nhất trong tầm đánh khi người chơi tung đòn (có thể bật/tắt trong `UserSettings`).
* **Chống Xuyên Tường (`SpringArm3D`):** Tự động thu ngắn khoảng cách Camera khi lưng nhân vật áp sát vách núi hoặc tường thành.

### 3.3. Vật Phẩm Rơi (`loot_drop.gd`)
* Lấy từ `ActorPool`, tự động bật lực hút bay về phía nhân vật khi khoảng cách nhỏ hơn `3.5m`.
* Khi chạm nhân vật: Cộng vật phẩm vào túi đồ trên RAM, ghi ngay 1 bản ghi nối tiếp vào `BinaryWalStorage` (`active.wal`), phát âm thanh từ `AudioPool` và trả `LootDrop` về `ActorPool`.
