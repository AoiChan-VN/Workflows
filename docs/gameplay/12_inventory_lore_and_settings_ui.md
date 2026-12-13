# Gameplay 12: 3-Tab Inventory, On-Demand Lore & `gl_compatibility` Settings UI

**Document ID:** `GDD-12`  
**Module Paths:** `res://source/gameplay/ui/inventory_view.gd`, `lore_modal.gd`, `settings_view.gd`, `shader_pack_modal.gd`, `debug_profiler_hud.gd`  
**Dependencies:** `ENG-03`, `ENG-04`, `ENG-12`, `ENG-13`, `GDD-02`, `GDD-10`

---

## 1. Balo 3-Tab (`InventoryView`) & `LoreModal`

1. **Tab 1 — Trang Bị & Nhân Vật:** Sân khấu 3D xoay 360° + 8 Ô Trang Bị + Ô Phương Tiện Bay + Bảng chỉ số tổng hợp từ `PlayerModel.computed_stats`.
2. **Tab 2 — Balo / Kho Đồ:** Lọc theo loại vật phẩm, lưới ô màu theo độ hiếm, nút Trang Bị / Sử Dụng / Cường Hóa / Vứt Bỏ và nút mở `LoreModal` (gọi `LocaleSubsystem.load_lore_bbcode()` và giải phóng chuỗi ngay khi đóng).
3. **Tab 3 — Linh Sủng, Huyết Mạch & Kỹ Năng:** Khai mở 10 nút `BloodlineTrait`, đột phá phẩm chất và gán kỹ năng ra `CombatHud`.

---

## 2. Bảng Cài Đặt Đầy Đủ (`SettingsView` — Tối Ưu `gl_compatibility`)

Mọi thay đổi lưu ngay vào `user://config/preferences.enc` (đã mã hóa AES-256 + HMAC-SHA256 qua `ConfigSubsystem`):

### Tab 1: Đồ Họa (`Graphics` — GLES3 / ANGLE)
* **Quality Presets:** *Mượt / Cân bằng / HD / Cực đại / Tùy chỉnh*.
* **Frame Rate:** `30 / 60 / 90 / 120 FPS` (tự ẩn mức vượt quá `DisplayServer.screen_get_refresh_rate()`).
* **Render Scale:** `60% / 75% / 90% / 100%` (`Viewport.SCALING_3D_MODE_BILINEAR`).
* **Anti-Aliasing:** `Off / MSAA 2x` (cảnh báo & tự tắt `use_depth_foam` trên nước khi bật MSAA để tránh Tile-Based GPU resolve stall).
* **Shadows:** `Off / Low (1024) / Med (2048) / High (4096)`.
* **Chunk Render Distance:** `1 -> 16` Chunks (`512m`).
* **VFX Quality:** `Off / Low / Medium / High` (`VfxPool` co giãn `0 / 15 / 30 / 45`).
* **Show Companion NameTag / Brightness (`0.7–1.3`) / Dynamic Resolution Scaling (DRS)**.
* **Gói Shader Cộng Đồng:** Mở `ShaderPackModal`.

### Tab 2: Điều Khiển, Chiến Đấu & Cảm Biến
* Joystick `Floating / Fixed`, `Camera Sensitivity (20%–200%)`, `Auto Lock-on Assist (0%–100%)`, `Combat Camera Assist Speed`, `Flight Gyroscope` + `Sensitivity`, `Customize HUD Layout` (kéo thả vị trí/độ mờ nút).

### Tab 3: Âm Thanh (`AudioServer` Buses)
* `Master`, `BGM`, `SFX`, `Voice` (`0%–100%`) và `UI Click SFX` (`Bật/Tắt`).

### Tab 4: Ngôn Ngữ & Hệ Thống
* Ngôn ngữ (`vi` / `en`), Cổng Web (`LiveOpsSubsystem.open_portal_page()`), Kiểm tra cập nhật thủ công, Dọn `user://cache/`, và nút **Save & Exit Game** (`PlatformSubsystem.request_graceful_shutdown()`).

---

## 3. `DebugProfilerHud` (Chỉ Bật Trong Bản Debug)
* Theo dõi FPS thực tế, Frame Time (`ms`), Static RAM (`MB`), số Draw Calls từ `RenderingServer.get_rendering_info()`, và số thực thể đang hoạt động trong 5 Pools.
