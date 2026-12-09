# GDD-04: MOBILE UI/UX (2026-2027), 3-TAB INVENTORY & FULL SETTINGS
**DOCUMENT ID:** `GDD-04` | **MODULE PATH:** `res://source/gameplay/interface/` | **DEPENDENCIES:** `TDD-01`, `TDD-02`, `TDD-04`, `GDD-01`, `GDD-02`, `GDD-03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Tài liệu này quy định chi tiết toàn bộ hệ thống giao diện người dùng (UI/UX/HUD) chuẩn thương mại Mobile hiện đại (kết hợp sự trực quan của **PUBG Mobile** và tính thẩm mỹ tinh gọn của **Genshin Impact / Zenless Zone Zero**). Toàn bộ giao diện phải tự động neo theo vùng an toàn màn hình tai thỏ/nốt ruồi (`DisplayServer.get_display_safe_area()`), và tuyệt đối không cấp phát rác khi hiển thị số sát thương hay bong bóng thoại.

---

## 1. GIAO DIỆN CHIẾN ĐẤU (`COMBAT HUD` & `TOUCH RIG`)

### 1.1. Bố Cục HUD Neo Viền Thông Minh (`combat_hud.tscn`)
* **Góc Trên Bên Trái (Cụm Sinh Lực & Trạng Thái):**
  * Thanh HP và Thể lực (`Stamina`) thiết kế dạng thanh mảnh sắc nét, tích hợp thanh tụt máu trễ (Delayed Damage Bar) màu đỏ cam.
  * Hàng biểu tượng Trạng thái bất lợi/Buff (`StatusEffectIcons`) xếp ngang bên dưới thanh Thể lực kèm đồng hồ đếm ngược hình tròn.
  * **Nút Chuyển Chế Độ Pet / Linh Sủng:** Nút nhỏ gắn dưới cụm sinh lực cho phép bấm chạm đổi nhanh giữa 3 trạng thái (*Chiến đấu / Hỗ trợ nhặt đồ / Thu hồi*).
* **Mép Trên Giữa Màn Hình (Thanh Máu Mục Tiêu Lớn — Top-Center Boss HUD):**
  * Chỉ xuất hiện khi giao tranh với **Boss / Tinh Anh (Elite)** hoặc khi người chơi bật **Khóa mục tiêu (`Target Lock-on`)**.
  * Hiển thị Tên Boss, Thanh HP lớn nhiều tầng, Thanh Phá Giáp (`Stagger Gauge`) và hàng biểu tượng Trạng thái bất lợi đang chịu (`Burn`, `Freeze`, `Stun`, `Armor Break`).
* **Góc Trên Bên Phải (Cụm Điều Hướng & Chức Năng Nhanh):**
  * **Minimap Tròn:** Xoay theo hướng Camera, hiển thị chấm đỏ kẻ địch, biểu tượng rương/nhiệm vụ và nón góc nhìn.
  * **Dãy Nút Hệ Thống Gọn Nhẹ:** Nút mở **Balo 3-Tab** (phím tắt `Tab` / `B`), nút **Bản đồ lớn**, nút **Cài đặt (`Settings`)**, nút **Vòng tròn Biểu cảm (`😊`)** và nút **Cổng Wiki/Hướng dẫn Web**.

### 1.2. Hệ Thống Thẻ Tên (`NameTags`), Thoại Nổi (`Speech Bubble`) & Biểu Cảm (`Radial Emote Wheel`)
1. **Quy Tắc Hiển Thị Thẻ Tên (`Screen-Projected Nameplates` — Chiếu 2D từ `FloatingUIPool`):**
   * **Quái thường:** Không treo thẻ tên hay icon trạng thái lên đầu; chỉ hiện một thanh máu siêu mảnh trên đầu trong **`3.0s` sau khi bị đánh trúng** rồi tự ẩn.
   * **Thẻ Tên (`NameTag`) chỉ dùng cho 3 đối tượng:** **(1)** NPC quan trọng & người giao nhiệm vụ (kèm dấu `!` / `?`), **(2)** Thú cưng/Linh sủng của người chơi (có thể Bật/Tắt trong Settings), và **(3)** Cổng dịch chuyển / Điểm tương tác thế giới.
2. **Bong Bóng Lời Thoại Nổi (`World Speech Bubble 💬`):**
   * Lấy từ `FloatingUIPool`, tự động bật lên phía trên đầu Boss khi chuyển giai đoạn/tung chiêu tối thượng (`2.5s`) hoặc phía trên đầu NPC khi người chơi đi ngang qua trong bán kính `6.0m`, giúp đọc lời thoại trực quan mà không phải nhìn khung chat nhỏ.
3. **Vòng Tròn Biểu Cảm (`Radial Emote Wheel`):**
   * Chạm nút `😊` cạnh Minimap sẽ bung ra vòng tròn `6` đến `8` ô biểu cảm (Vẫy tay, Cười, Ngồi thiền, Vuốt ve Pet, Khiêu khích...). Vuốt ngón tay về hướng ô nào và thả tay ra là nhân vật thực hiện ngay hoạt ảnh biểu cảm kèm bong bóng cảm xúc. Tự động hủy ngay lập tức nếu nhân vật di chuyển hoặc bị tấn công.

### 1.3. Điều Khiển Cảm Ứng (`touch_rig.gd`) & Thuật Toán Lock-on Thông Minh
* **Nửa Trái Màn Hình — Joystick Đa Chế Độ (`Floating` / `Fixed`):**
  * Hỗ trợ chuyển đổi giữa **Floating** (chạm đâu đặt tâm ở đó — mặc định) và **Fixed** (cố định góc dưới trái), tích hợp **Sprint Lock** (kéo kịch lên trên 1 giây để tự động chạy nhanh).
* **Nửa Phải Màn Hình — Cụm Nút Hành Động & Ngự Kiếm / Bay:**
  * Nút **Đánh Thường** lớn ở góc dưới; **3 Nút Kỹ Năng**, **1 Nút Kỹ Năng Di Chuyển (Lướt/Lăn)** và **1 Nút Đỡ/Phản Đòn (`Block/Parry`)** xếp hình cánh cung bao quanh.
  * **Nút Kích Hoạt Bay / Ngự Kiếm (`Flight Toggle`):** Nằm phía trên cụm kỹ năng; khi bấm vào sẽ chuyển cụm nút chiến đấu mặt đất sang cụm điều khiển bay (**Nút Tăng tốc `Boost`**, **Nút Hiệu chỉnh cân bằng Gyro `Calibrate`**, và **Nút Hạ cánh**).
* **Thuật Toán Khóa Mục Tiêu Định Hướng (`Directional Auto Lock-on %`):**
  * Tính điểm ưu tiên kết hợp hướng kéo Joystick và khoảng cách:
    `Score = (dot(joystick_dir_3d, dir_to_enemy) * 0.7) + ((1.0 - dist / max_range) * 0.3)`
  * Thanh trượt **Mức Độ Hỗ Trợ Lock-on (`0% -> 100%`, mặc định `65%`)**: Ở mức bán tự động (`1%–99%`), chỉ xoay góc đánh trong hình nón `±45°` phía trước hướng điều khiển; nếu người chơi kéo Joystick quay ngược lại để bỏ chạy hoặc đổi mục tiêu bên cạnh, hệ thống nhả khóa ngay lập tức.

---

## 2. MÀN HÌNH NHÂN VẬT & BALO 3-TAB CHUẨN PUBG MOBILE (`character_inventory_overlay.tscn`)

Mở bằng nút Balo trên HUD (hoặc phím `Tab` / `B`), thiết kế dạng cửa sổ chia cột trực quan với **3 Tab chuyển đổi tức thì**:

1. **Tab 1 — Trang Bị & Nhân Vật (`Loadout & Character Stats`):**
   * **Trung Tâm:** Sân khấu 3D hiển thị trực tiếp mô hình nhân vật đang mặc vũ khí và giáp hiện tại, cho phép vuốt ngón tay xoay 360 độ.
   * **Hai Bên Nhân Vật:** 8 Ô Trang Bị (*Vũ khí chính, Vũ khí phụ, Mũ, Áo giáp, Găng tay, Giày, Nhẫn 1, Nhẫn 2*) + **Ô Phương Tiện Bay / Pháp Khí** (`Mount Slot`).
   * **Cột Phải:** Bảng chỉ số chiến đấu tổng hợp (HP, Thể lực, Tấn công, Phòng thủ, Tỷ lệ Bạo kích, Sát thương Bạo kích, Kháng nguyên tố) kèm nút mở rộng xem toàn bộ chỉ số ẩn.
2. **Tab 2 — Balo / Kho Đồ (`Backpack & Storage`):**
   * **Bộ Lọc Nhanh:** *Tất cả / Vũ khí / Trang bị / Tiêu hao / Đan dược & Nguyên liệu*, kèm thanh hiển thị sức chứa (`45 / 100`).
   * **Lưới Vật Phẩm:** Hiển thị biểu tượng, khung viền màu theo độ hiếm (Trắng, Lục, Lam, Tím, Vàng) và số lượng.
   * **Khung Chi Tiết Bên Phải:** Tên món đồ (từ `.po`), chỉ số cộng thêm, cụm nút hành động (**Trang Bị / Sử Dụng / Cường Hóa / Vứt Bỏ**) và nút **Xem Truyền Thuyết (Lore)** (tải tệp `.bbcode` theo yêu cầu, đóng bảng là giải phóng RAM).
3. **Tab 3 — Linh Sủng, Huyết Mạch & Kỹ Năng (`Companions, Bloodline & Skills`):**
   * Quản lý danh sách **Thú Cưng / Linh Sủng**, giao diện khai mở **10 nút Huyết Mạch** và đột phá tiến hóa từ Thú cưng lên Linh sủng chiến đấu.
   * Danh sách kỹ năng chủ động/bị động và kỹ năng di chuyển (`Dash/Roll/Blink`), cho phép nâng cấp và kéo thả gán vào các ô phím tắt ngoài HUD.

---

## 3. FULL BỘ CÀI ĐẶT CHUẨN GENSHIN IMPACT + PUBG MOBILE (`settings_panel.tscn`)

Lưu toàn bộ vào `user://config/preferences.cfg` qua `ConfigSubsystem` và áp dụng ngay lập tức khi thay đổi:

### Tab 1: Đồ Họa (`Graphics`)
1. **Cấu Hình Tổng Thể (`Quality Presets`):** *Mượt (Tiết kiệm pin) / Cân bằng / HD (Cao) / Cực đại / Tùy chỉnh*.
2. **Tốc Độ Khung Hình (`Frame Rate`):** `30 FPS` / `60 FPS` / `90 FPS` / `120 FPS` (tự động ẩn các mức vượt quá tần số quét tối đa của màn hình thiết bị).
3. **Độ Phân Giải 3D (`Render Scale`):** `60% (Thấp)` / `75% (Trung bình)` / `90% (Cao)` / `100% (Gốc)` (sử dụng `Viewport.SCALING_3D_MODE_BILINEAR`).
4. **Khử Răng Cưa (`Anti-Aliasing`):** `Tắt (Off)` / `FXAA` / `MSAA 2x` / `MSAA 4x`. *(Cấm MSAA 8x vì không hỗ trợ/gây tràn Tile Memory trên GPU Mobile)*.
5. **Đổ Bóng (`Shadows`):** `Tắt (Off)` / `Thấp (1024)` / `Trung bình (2048)` / `Cao (4096)`.
6. **Khoảng Cách Hiển Thị Thế Giới (`Chunk Render Distance`):** Thanh trượt từ **`1` Chunk (`32m`)** đến **`Max World Chunks`** (tự động tính theo kích thước bản đồ hiện tại, trần an toàn tối đa **`16` Chunks = `512m` bán kính**). Cập nhật tức thì `SpatialCullingSubsystem` và khoảng cách sương mù.
7. **Chất Lượng Hiệu Ứng (`VFX Quality`):** `Tắt (Off)` / `Thấp (Low)` / `Trung bình (Medium)` / `Cao (High)` (điều chỉnh trực tiếp ngân sách của `VFXPool`; khi `Off` vẫn giữ vạch cảnh báo đòn đánh đỏ của Boss).
8. **Hiển Thị Thẻ Tên Thú Cưng (`Show Companion NameTag`):** `Bật / Tắt`.
9. **Độ Sáng Màn Hình (`Brightness`):** Thanh trượt `0.7` – `1.3`.
10. **Tự Động Giảm Độ Phân Giải Khi Nóng Máy (`Dynamic Resolution Scaling`):** `Bật / Tắt`.

### Tab 2: Điều Khiển, Chiến Đấu & Cảm Biến (`Controls, Combat & Gyro`)
1. **Chế Độ Joystick:** *Tự do (Floating)* / *Cố định (Fixed)*.
2. **Độ Nhạy Xoay Camera (`Camera Sensitivity`):** Thanh trượt `20%` – `200%`.
3. **Mức Độ Hỗ Trợ Khóa Mục Tiêu (`Auto Lock-on Assist`):** Thanh trượt `0%` (Tắt) – `100%` (Khóa cứng), mặc định `65%`.
4. **Tốc Độ Xoay Camera Hỗ Trợ (`Combat Camera Assist Speed`):** Thanh trượt `0%` – `100%`.
5. **Điều Khiển Bay Bằng Cảm Biến Con Quay (`Flight Gyroscope`):** `Bật / Tắt` (tự động tắt nếu máy không có cảm biến Gyro) + Thanh trượt **Độ Nhạy Gyro Khi Bay (`20%` – `200%`)**.
6. **Tùy Chỉnh Bố Cục Nút HUD (`Customize Layout`):** Mở chế độ kéo thả vị trí, phóng to/thu nhỏ và chỉnh độ trong suốt của từng nút bấm trên màn hình (chuẩn PUBG Mobile).

### Tab 3: Âm Thanh (`Audio`)
1. **Âm Lượng Tổng (`Master Volume`):** `0% – 100%`.
2. **Nhạc Nền (`BGM Volume`):** `0% – 100%`.
3. **Hiệu Ứng Chiến Đấu (`SFX Volume`):** `0% – 100%`.
4. **Giọng Nói / Lồng Tiếng (`Voice Volume`):** `0% – 100%`.
5. **Âm Thanh Phản Hồi Giao Diện (`UI Click SFX`):** `Bật / Tắt`.

### Tab 4: Ngôn Ngữ & Hệ Thống (`Language & System`)
1. **Ngôn Ngữ Hiển Thị:** Tiếng Việt / English (nạp lại tệp `.po` ngay lập tức).
2. **Cổng Thông Tin & Hỗ Trợ:** Nút mở Trang Chủ, Wiki Vật Phẩm, Hướng Dẫn Tân Thủ (đọc URL từ `live_ops_config.json`).
3. **Quản Lý Dữ Liệu & Cập Nhật:** Hiển thị phiên bản Patch hiện tại, nút *Kiểm tra bản cập nhật thủ công*, nút *Dọn bộ nhớ đệm (`user://cache/`)*.
4. **Thoát Trò Chơi An Toàn (`Save & Exit Game`):** Kích hoạt quy trình lưu tuần tự 4 bước qua `PlatformSubsystem` và đóng ứng dụng.
