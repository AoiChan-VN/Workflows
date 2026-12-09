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
