# GDD-04: MOBILE UI/UX (2026-2027), 3-TAB INVENTORY & FULL SETTINGS
**DOCUMENT ID:** `GDD-04` | **MODULE PATHS:** `res://source/gameplay/ui/` | **DEPENDENCIES:** `STD-00`, `TDD-01..04`, `GDD-01..03`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Toàn bộ giao diện đặt tại `res://source/gameplay/ui/`, tự động neo theo vùng an toàn màn hình tai thỏ/nốt ruồi qua `SignalSubsystem.ui_safe_area_updated` (`DisplayServer.get_display_safe_area()`), và tuyệt đối không cấp phát rác khi hiện số sát thương hay bong bóng thoại (`FloatingUiPool`).

---

## 1. GIAO DIỆN CHIẾN ĐẤU (`CombatHud` & `TouchPad`)

### 1.1. Bố Cục HUD Neo Viền Thông Minh (`res://source/gameplay/ui/combat_hud.tscn/.gd`)
* **Góc Trên Bên Trái:** Thanh HP + Stamina (Delayed Damage Bar), hàng `StatusEffectIcons`, nút chuyển nhanh 3 chế độ Pet.
* **Mép Trên Giữa Màn Hình:** Boss/Target Lock-on HUD (Tên, HP nhiều tầng, Stagger Gauge, Status Icons).
* **Góc Trên Bên Phải:** Minimap tròn xoay theo Camera + Dãy nút gọn nhẹ mở `InventoryView`, Bản đồ lớn, `SettingsView`, `EmoteWheel` (`😊`), và Cổng Wiki Web (`LiveOpsSubsystem.open_portal_page()`).

### 1.2. Thẻ Tên (`NameTags`), Thoại Nổi (`SpeechBubble`) & Biểu Cảm (`EmoteWheel`)
1. **Quy Tắc Thẻ Tên (`FloatingUiPool` — `res://source/gameplay/ui/floating_ui_pool.gd`):**
   * Quái thường chỉ hiện thanh máu siêu mảnh trên đầu trong **`3.0s` sau khi bị đánh**.
   * `NameTag` chỉ dùng cho: **(1)** NPC nhiệm vụ (`!` / `?`), **(2)** Thú cưng/Linh sủng (tùy chọn bật/tắt trong `SettingsView`), và **(3)** Cổng dịch chuyển / Điểm tương tác.
2. **Bong Bóng Lời Thoại Nổi (`SpeechBubble`):** Hiện trên đầu Boss (`2.5s`) hoặc NPC khi đi ngang (`6.0m`).
3. **Vòng Tròn Biểu Cảm (`EmoteWheel` — `res://source/gameplay/ui/emote_wheel.tscn/.gd`):** `6–8` ô biểu cảm chạm-vuốt-thả; tự hủy ngay khi nhân vật di chuyển hoặc bị tấn công.

### 1.3. Điều Khiển Cảm Ứng (`TouchPad` — `res://source/gameplay/ui/touch_pad.gd`) & Lock-on
* **Nửa Trái:** Joystick `Floating` / `Fixed` tích hợp **Sprint Lock** (kéo kịch lên trên 1s).
* **Nửa Phải:** Nút Đánh Thường, 3 Nút Kỹ Năng, 1 Lướt/Lăn, 1 Đỡ/Parry và nút Chuyển chế độ Bay (đổi sang `Boost`, `Calibrate`, `Hạ cánh`).
* **Thuật Toán Khóa Mục Tiêu Định Hướng (`Directional Auto Lock-on %`):**
  `Score = (dot(joystick_dir_3d, dir_to_enemy) * 0.7) + ((1.0 - dist / max_range) * 0.3)`
  Ở mức bán tự động (`1%–99%`), chỉ xoay hướng đánh trong hình nón `±45°`; kéo Joystick quay ngược lại sẽ nhả khóa tức thì.

---

## 2. BALO 3-TAB (`InventoryView` — `res://source/gameplay/ui/inventory_view.tscn/.gd`)

1. **Tab 1 — Trang Bị & Nhân Vật:** Sân khấu 3D xoay 360° + 8 Ô Trang Bị + Ô Phương Tiện Bay + Bảng chỉ số tổng hợp.
2. **Tab 2 — Balo / Kho Đồ:** Lọc nhanh, lưới vật phẩm theo màu độ hiếm, nút Trang Bị/Sử Dụng/Cường Hóa/Vứt Bỏ và nút mở **`LoreModal`** (`res://source/gameplay/ui/lore_modal.tscn/.gd`) nạp `.bbcode` theo yêu cầu.
3. **Tab 3 — Linh Sủng, Huyết Mạch & Kỹ Năng:** Khai mở 10 nút `BloodlineTrait`, đột phá tiến hóa, và gán kỹ năng ra HUD.

---

## 3. FULL BỘ CÀI ĐẶT (`SettingsView` — `res://source/gameplay/ui/settings_view.tscn/.gd`)

Lưu toàn bộ qua `ConfigSubsystem` (`user://config/preferences.cfg`) và áp dụng ngay lập tức:

### Tab 1: Đồ Họa (`Graphics`)
1. **Quality Presets:** *Mượt / Cân bằng / HD / Cực đại / Tùy chỉnh*.
2. **Frame Rate:** `30` / `60` / `90` / `120 FPS` (lọc theo `DisplayServer.screen_get_refresh_rate()`).
3. **Render Scale:** `60%` / `75%` / `90%` / `100%` (`Viewport.SCALING_3D_MODE_BILINEAR`).
4. **Anti-Aliasing:** `Off` / `FXAA` / `MSAA 2x` / `MSAA 4x` (cấm MSAA 8x; tự tắt `use_depth_foam` trên nước khi bật MSAA để tránh resolve tile memory).
5. **Shadows:** `Off` / `Low (1024)` / `Med (2048)` / `High (4096)`.
6. **Chunk Render Distance:** `1` -> `Max World Chunks` (trần phần cứng `16` Chunks = `512m`).
7. **VFX Quality:** `Off` / `Low` / `Medium` / `High` (điều chỉnh ngân sách `VfxPool`).
8. **Show Companion NameTag:** `Bật / Tắt`.
9. **Brightness:** `0.7 – 1.3`.
10. **Dynamic Resolution Scaling (DRS):** `Bật / Tắt`.
11. **Gói Shader Cộng Đồng:** Nút mở **`ShaderPackModal`** (`res://source/gameplay/ui/shader_pack_modal.tscn/.gd`).

### Tab 2: Điều Khiển, Chiến Đấu & Cảm Biến (`Controls, Combat & Gyro`)
1. **Chế Độ Joystick:** `Floating` / `Fixed`.
2. **Camera Sensitivity:** `20% – 200%`.
3. **Auto Lock-on Assist:** `0% – 100%` (mặc định `65%`).
4. **Combat Camera Assist Speed:** `0% – 100%`.
5. **Flight Gyroscope:** `Bật / Tắt` + Độ nhạy `20% – 200%`.
6. **Customize HUD Layout:** Kéo thả vị trí, tỷ lệ và độ mờ các nút trên HUD.

### Tab 3: Âm Thanh (`Audio`)
1. **Master Volume**, **BGM Volume**, **SFX Volume**, **Voice Volume** (`0% – 100%`) và **UI Click SFX** (`Bật / Tắt`) — áp dụng trực tiếp vào `AudioServer` Buses.

### Tab 4: Ngôn Ngữ & Hệ Thống (`Language & System`)
1. **Ngôn Ngữ:** Tiếng Việt / English (nạp lại `.po` vào `TranslationServer`).
2. **Cổng Thông Tin Web:** Trang Chủ, Wiki, Hướng Dẫn (`LiveOpsSubsystem`).
3. **Dữ Liệu & Cập Nhật:** Phiên bản Patch, kiểm tra Patch thủ công, dọn `user://cache/`.
4. **Thoát Trò Chơi An Toàn (`Save & Exit Game`):** Gọi `PlatformSubsystem.request_graceful_shutdown()`.
