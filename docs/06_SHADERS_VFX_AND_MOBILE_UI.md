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
