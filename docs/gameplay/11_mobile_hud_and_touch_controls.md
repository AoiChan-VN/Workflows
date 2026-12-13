# Gameplay 11: Mobile HUD, TouchPad, Directional Lock-on & Floating UI

**Document ID:** `GDD-11`  
**Module Paths:** `res://source/gameplay/ui/combat_hud.gd`, `touch_pad.gd`, `floating_ui_pool.gd`, `emote_wheel.gd`  
**Dependencies:** `STD-03`, `ENG-02`, `ENG-04`, `ENG-06`

---

## 1. Bố Cục HUD Neo Viền & Safe Area (`DisplayServer.get_display_safe_area()`)

* Toàn bộ root panel của `CombatHud` lắng nghe `SignalSubsystem.ui_safe_area_updated` để tự động co giãn lề tránh tai thỏ/nốt ruồi trên mọi tỷ lệ màn hình Android & iOS.
* **Góc Trên Trái:** Thanh HP + Stamina (Delayed Damage Bar dùng `create_tween()`), hàng `StatusEffectIcons`, nút chuyển nhanh 3 chế độ Pet.
* **Mép Trên Giữa:** Thanh máu Boss / Mục tiêu khóa + Stagger Gauge + Status Icons.
* **Góc Trên Phải:** Minimap tròn xoay theo `ActionCamera` + dãy nút gọn mở `InventoryView`, Bản đồ lớn, `SettingsView`, `EmoteWheel`, Cổng Wiki (`LiveOpsSubsystem`).

---

## 2. `TouchPad` & Thuật Toán Khóa Mục Tiêu Định Hướng

* **Nửa Trái:** Joystick `Floating` hoặc `Fixed` (tùy chọn trong `ConfigSubsystem`), tích hợp **Sprint Lock** khi kéo kịch lên trên `1.0s`.
* **Nửa Phải:** Đánh thường, 3 Kỹ năng, 1 Lướt/Lăn, 1 Đỡ/Parry và nút Bay (`TAKE_OFF` / `BOOST` / `CALIBRATE` / `LAND`).
* **Công Thức Directional Auto Lock-on (`lock_on_assist_percent`):**
  ```gdscript
  var score: float = (joystick_dir_3d.dot(dir_to_enemy) * 0.7) + ((1.0 - dist / max_range) * 0.3)
  ```
  Ở mức bán tự động (`1%–99%`), chỉ hỗ trợ xoay hướng đánh trong hình nón `±45°`; kéo Joystick ngược hướng sẽ nhả khóa tức thì.

---

## 3. `FloatingUiPool` & `EmoteWheel`

* **`FloatingUiPool`:** Cấp phát tĩnh `35` nhãn số sát thương, `20` thanh máu quái thường (chỉ hiện `3.0s` sau khi trúng đòn), và `8` bong bóng thoại nổi `SpeechBubble` (`2.5s` cho Boss / `6.0m` khi đi ngang NPC).
* **NameTag:** Chỉ hiện cho NPC nhiệm vụ (`!`/`?`), Pet/Linh sủng (tùy chọn bật/tắt trong `SettingsView`) và Cổng dịch chuyển.
* **`EmoteWheel`:** Vòng tròn 6–8 biểu cảm chạm-vuốt-thả; tự đóng ngay nếu nhân vật di chuyển hoặc trúng đòn.
