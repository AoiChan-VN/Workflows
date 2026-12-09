# GDD-02: DATA-DRIVEN COMBAT, SPECIES TAXONOMY & ENEMY AI
**DOCUMENT ID:** `GDD-02` | **MODULE PATHS:** `res://source/gameplay/combat/`, `source/gameplay/actors/` | **DEPENDENCIES:** `TDD-01`, `TDD-02`, `TDD-03`, `GDD-01`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Toàn bộ hệ thống chiến đấu và quái vật phải tuân thủ kiến trúc **Data-Driven & Component-Based**. Nghiêm cấm viết cứng (hardcode) số hit combo, logic đỡ đòn hay hành vi bay của quái trong mã nguồn. Mọi sinh vật bắt buộc phân loại theo **Loài (`SpeciesType`) & Miền Vận Động (`LocomotionDomain`)** để ngăn chặn tuyệt đối việc quái vật hệ đất tự ý bay lên trời.

---

## 1. HỆ THỐNG CHIẾN ĐẤU HƯỚNG DỮ LIỆU (`DATA-DRIVEN COMBAT`)

### 1.1. Đồ Thị Chuỗi Combo Không Code Chết (`Combo Graph` trong `skills.json`)
* Tuyệt đối không dùng câu lệnh `if combo_index == 1 ... elif combo_index == 2` trong code.
* Mỗi đòn đánh là một Node dữ liệu độc lập trong `skills.json` liên kết qua khóa `next_combo_id` và `counter_skill_id`:
  ```json
  {
    "atk_01": {
      "next_combo_id": "atk_02",
      "startup_sec": 0.12,
      "active_sec": 0.10,
      "recovery_sec": 0.24,
      "damage_mult": 1.0,
      "stamina_cost": 0.0,
      "vfx_id": "vfx_slash_01",
      "sfx_id": "sfx_swing_01",
      "apply_status_id": ""
    },
    "atk_02": {
      "next_combo_id": "",
      "startup_sec": 0.15,
      "active_sec": 0.12,
      "recovery_sec": 0.30,
      "damage_mult": 1.35,
      "stamina_cost": 0.0,
      "vfx_id": "vfx_slash_02",
      "sfx_id": "sfx_swing_02",
      "apply_status_id": "status_armor_break"
    }
  }
  ```
* **Tính tái sử dụng:** Đổi sang game mới cần 3, 5 hay 8 hit combo chỉ việc thêm dòng vào `skills.json` mà không cần sửa mã nguồn chiến đấu.

### 1.2. Đỡ Đòn, Phản Đòn Chuẩn Thời Điểm (`Block & Perfect Parry`) & Bộ Đệm Lệnh (`Input Buffer`)
1. **Input Buffering (`0.15s`):** Ghi nhận thao tác bấm nút trong `150ms` cuối của đòn đánh hiện tại để tự động thi triển ngay khung hình đầu tiên nhân vật thoát khỏi pha thu chiêu.
2. **Đỡ Đòn Thường (`STATE_GUARD`):** Giữ nút phòng thủ để giảm `70%` sát thương nhận vào và trừ Thể lực (`Stamina`) tỷ lệ thuận với lực đánh của địch. Cạn Thể lực sẽ bị phá thế (`STATE_STAGGER`).
3. **Phản Đòn Chuẩn Thời Điểm (`Perfect Parry — 0.15s`):**
   * Bấm nút Phòng thủ trong vòng `0.15s` trước khi `Hitbox` của địch chạm vào `Hurtbox`.
   * Vô hiệu hóa **`100%` sát thương**, không mất Thể lực, kích hoạt **Hit-Stop (`0.05s`)**, phát tia lửa vàng từ `VFXPool`, làm kẻ địch bị choáng (`STATE_STAGGER`) và mở khóa đòn phản công (`counter_skill_id`) trong `1.5s`.

### 1.3. Hiển Thị Trạng Thái Bất Lợi Kép (`Status Effects` — Toàn Thân + Biểu Tượng)
Mọi hiệu ứng bất lợi (`BURN`, `FREEZE`, `STUN`, `POISON`, `ARMOR_BREAK`) vận hành qua đối tượng tái sử dụng `StatusEffectInstance` và hiển thị trực quan bằng **2 lớp**:
* **Lớp 1 — Hiệu ứng Toàn thân (`Shader & Socket VFX`):**
  * `STUN` (Choáng): Gắn hiệu ứng vòng sao/vòng sáng xoay tròn từ `VFXPool` vào `HeadTopSocket` trên đỉnh đầu + nhân vật/Boss gục người xuống.
  * `FREEZE` (Đóng băng): Bật `set_instance_shader_parameter(&"freeze_amount", 1.0)` phủ băng tinh thể toàn thân và khóa tạm thời `AnimationTree`.
  * `BURN` / `POISON` (Thiêu đốt / Trúng độc): Gắn hạt lửa/khói độc từ `VFXPool` vào `ChestSocket` giữa thân.
* **Lớp 2 — Biểu tượng Icon 2D:** Chỉ hiển thị hàng icon đếm ngược dưới thanh máu Boss/Mục tiêu đang khóa ở mép trên màn hình; không treo nhiều icon lên đầu quái thường để giữ màn hình sạch sẽ.

---

## 2. PHÂN LOẠI SINH VẬT & QUÁI VẬT THEO LOÀI (`SPECIES TAXONOMY`)

Để ngăn chặn tuyệt đối việc AI lập trình sai khiến quái vật hệ đất tự ý bay lên trời, mọi sinh vật trong `species.json` bắt buộc khai báo `locomotion_domain` và danh sách `capabilities`:

| Mã Loài (`SpeciesType`) | Miền Vận Động (`LocomotionDomain`) | Quy Tắc Vật Lý & Năng Lực Bắt Buộc |
| :--- | :--- | :--- |
| **`BEAST` / `HUMANOID` / `CONSTRUCT`** *(Thú, Nhân hình, Golem)* | `TERRESTRIAL` *(Mặt đất)* | Bắt buộc chịu trọng lực mặt đất (`is_on_floor()`), cấm gắn `FlightCapabilityComponent`, dừng lại trước vách vực sâu. |
| **`AVIAN` / `DRAGON` / `SKY_SPIRIT`** *(Chim ưng, Rồng, Yêu linh cánh)* | `AERIAL` *(Phi hành)* | Được phép gắn `FlightCapabilityComponent`, tuần tra ở độ cao `preferred_altitude`, chỉ hạ cánh khi bị dính trạng thái `STUN` hoặc `FREEZE`. |
| **`AQUATIC` / `AMPHIBIAN`** *(Thủy tộc, Lưỡng cư)* | `AMPHIBIOUS` *(Lưỡng cư)* | Di chuyển bình thường cả trên cạn lẫn dưới vùng mặt nước (`stylized_water`) mà không bị giảm tốc độ. |
| **`WRAITH` / `ELEMENTAL`** *(Hồn ma, Tinh linh)* | `ETHEREAL` *(Phi vật thể)* | Lơ lửng cố định cách mặt đất `0.8m` (`hover_offset`), miễn nhiễm bẫy mặt đất nhưng bị giới hạn độ cao theo địa hình. |

---

## 3. TRÍ TUỆ NHÂN TẠO KẺ ĐỊCH (`ENEMY AI FSM`) & THOẠI NỔI (`COMBAT BARKS`)

1. **Máy Trạng Thái Quái Vật (`EnemyBrain`):**
   * `AI_PATROL`: Tuần tra quanh điểm neo (`spawn_anchor`) trong bán kính `8.0m`.
   * `AI_PURSUIT`: Phát hiện Player trong tầm nhìn (`14.0m`) -> Tiếp cận đến tầm đánh. Nếu Player rời xa quá `24.0m` (`leash_radius`), ngừng đuổi, quay về vị trí cũ và hồi đầy HP.
   * `AI_TELEGRAPH`: Bật cảnh báo nháy đỏ trên vũ khí trước `0.35s` khi tung đòn nguy hiểm để người chơi kịp quan sát và bấm Phản đòn (`Parry`) hoặc di chuyển né tránh.
   * **Tối ưu CPU ngoài góc nhìn:** Khi `VisibleOnScreenNotifier3D` báo ra khỏi khung hình (sau lưng Camera), giảm tần suất cập nhật AI từ `60Hz` xuống **`5Hz`**.
2. **Bong Bóng Thoại Nổi Giữa Trận (`World Speech Bubble 💬`):**
   * Khi Boss chuyển giai đoạn (Phase 2), tung chiêu tối thượng hoặc bị phá giáp, lấy 1 `SpeechBubble` từ `FloatingUIPool` hiển thị ngay phía trên đầu Boss trong `2.5s` để người chơi nắm diễn biến mà không cần nhìn khung chat góc màn hình.
