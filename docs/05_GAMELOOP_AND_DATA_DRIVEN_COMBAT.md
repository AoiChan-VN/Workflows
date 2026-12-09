# 05. MASTER GAME LOOP & DATA-DRIVEN ACTION COMBAT
**DOCUMENT ID:** `DOC-05` | **MODULE PATHS:** `res://source/gameplay/combat/`, `source/gameplay/actors/`, `source/gameplay/world/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`, `DOC-03`, `DOC-04`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hệ thống chiến đấu được thiết kế theo kiến trúc **Data-Driven Combat Graph** (tương đương Gameplay Ability System của Unreal Engine). Nghiêm cấm viết cứng (hardcode) số đòn đánh combo, thời gian hồi chiêu hay loại hiệu ứng bất lợi trong mã nguồn GDScript. Toàn bộ chuỗi combo (dù là 2-hit hay 5-hit), đỡ đòn/phản đòn (Block/Parry), khung hình bất tử (I-Frames) và trạng thái bất lợi đều phải đọc từ `skills.json` để có thể tái sử dụng nguyên vẹn lõi này cho bất kỳ tựa game Action-RPG nào tiếp theo.

---

## 1. LUỒNG THỰC THI VÒNG LẶP TRÒ CHƠI (`MASTER GAME LOOP`)

Trò chơi tách biệt **Tần số Mô phỏng Logic (`60Hz` cố định)** khỏi **Tần số Hiển thị (`30 / 60 / 90 / 120 FPS` + Physics Interpolation)** nhằm đảm bảo độ chính xác của va chạm Hitbox và chống nóng máy trên di động.

### 1.1. Trình Tự Xử Lý Trong Mỗi Khung Hình Vật Lý (`_physics_process(delta)` — `16.67ms`)
1. **Bước 1 — Đọc & Đệm Lệnh Cảm Ứng (`InputBufferQueue`):**
   * Thu thập vector điều hướng từ `TouchRig` và trạng thái các nút (`ATTACK`, `SKILL_1`, `SKILL_2`, `SKILL_3`, `DODGE`, `GUARD`).
   * Lưu thao tác bấm nút vào hàng đợi đệm có thời hạn **`0.15s` (`Input Buffer`)** để tự động kích hoạt ngay khung hình đầu tiên nhân vật thoát khỏi trạng thái khóa hoạt ảnh.
2. **Bước 2 — Điều Phối Khựng Va Chạm (`HitStopController`):**
   * Nếu bộ đếm `_hitstop_remaining > 0.0`, giảm dần theo thời gian thực (`delta`) và tạm đóng băng tiến trình hoạt ảnh của các bên đang va chạm để tạo cảm giác lực đánh nặng tay.
3. **Bước 3 — Cập Nhật Máy Trạng Thái Nhân Vật (`PlayerCombatFSM`):**
   * Xử lý chuyển đổi trạng thái dựa trên `InputBufferQueue`, Thể lực (`Stamina`), thời gian hồi chiêu (`Cooldowns`) và pha hiện tại của đòn đánh.
4. **Bước 4 — Cập Nhật Trí Tuệ Nhân Tạo Kẻ Địch (`EnemyAIScheduler`):**
   * Thực thi AI đầy đủ (`60Hz`) cho các quái vật nằm trong góc nhìn Camera (`VisibleOnScreenNotifier3D.is_on_screen() == true`).
   * Giảm tần suất cập nhật xuống **`5Hz`** cho các quái vật đang nằm ngoài góc nhìn / sau lưng Camera để tiết kiệm 65% tải CPU.
5. **Bước 5 — Giải Quyết Va Chạm Chiến Đấu (`CombatHitboxResolver`):**
   * Đối chiếu `Hitbox` đang kích hoạt với `Hurtbox` mục tiêu theo phe phái, áp dụng công thức sát thương, kiểm tra Đỡ/Phản đòn (Block/Parry) và kích hoạt Trạng thái bất lợi (Status Effects).
6. **Bước 6 — Cập Nhật Lưới Lọc Hiển Thị (`SpatialCullingSubsystem`):**
   * Kiểm tra tọa độ ô lưới `32.0m x 32.0m` của Player; bật/tắt hiển thị các cụm môi trường và thực thể khi di chuyển sang ô lưới mới.

---

## 2. HỆ THỐNG CHIẾN ĐẤU HƯỚNG DỮ LIỆU (`DATA-DRIVEN COMBAT SYSTEM`)

### 2.1. Đồ Thị Chuỗi Combo Không Code Chết (`Combo Graph` trong `skills.json`)
* Tuyệt đối không dùng câu lệnh `if combo_index == 1 ... elif combo_index == 2` trong code.
* Mỗi đòn đánh là một Node dữ liệu độc lập trong `skills.json` gồm các trường chuẩn:
  ```json
  {
    "atk_slash_01": {
      "next_combo_id": "atk_slash_02",
      "startup_sec": 0.12,
      "active_sec": 0.10,
      "recovery_sec": 0.25,
      "damage_mult": 1.0,
      "stamina_cost": 0.0,
      "vfx_id": "vfx_slash_white_01",
      "sfx_id": "sfx_sword_swing_01",
      "status_effect_id": ""
    },
    "atk_slash_02": {
      "next_combo_id": "",
      "startup_sec": 0.15,
      "active_sec": 0.12,
      "recovery_sec": 0.32,
      "damage_mult": 1.35,
      "stamina_cost": 0.0,
      "vfx_id": "vfx_slash_white_02",
      "sfx_id": "sfx_sword_swing_02",
      "status_effect_id": "status_armor_break"
    }
  }
  ```
* **Tính tái sử dụng:** Nếu dự án hiện tại cần 2 hit combo, `atk_slash_02` đặt `"next_combo_id": ""`. Nếu sang dự án game khác cần 5 hit combo, chỉ cần thêm `atk_slash_03` -> `04` -> `05` trong JSON mà không phải sửa một dòng code nào.

### 2.2. Hệ Thống Đỡ Đòn, Phản Đòn & Né (`Guard, Perfect Parry & Dodge I-Frames`)
1. **Đỡ Đòn Thường (`STATE_GUARD`):**
   * Khi giữ nút `GUARD`, nhân vật giơ vũ khí/khiên phòng thủ: giảm `70%` sát thương nhận vào và trừ lượng Thể lực (`Stamina`) tỷ lệ thuận với lực đánh của địch. Nếu cạn Thể lực sẽ rơi vào trạng thái phá thế (`STATE_STAGGER`).
2. **Phản Đòn Chuẩn Thời Điểm (`Perfect Parry`):**
   * Khi vừa bấm nút `GUARD` trong cửa sổ **`0.15s`** trước thời điểm `Hitbox` của địch chạm tới (`_guard_elapsed <= 0.15`):
   * Vô hiệu hóa **`100%` sát thương** và không mất Thể lực.
   * Kích hoạt `Hit-Stop` (`0.05s`), phát hiệu ứng tóe lửa vàng từ `VFXPool`, làm kẻ tấn công bị choáng (`STATE_STAGGER`) và chuyển nút Đánh thường thành đòn phản công chí mạng (`counter_skill_id`) trong `1.5s`.
3. **Né Tránh (`STATE_DODGE`):**
   * Lướt nhanh theo hướng Joystick trong `0.28s` (tốn `20 Stamina`), kích hoạt **Bất Tử Tạm Thời (`Invulnerability Frames`)** trong `0.22s` đầu tiên (bỏ qua mọi `Hitbox` va chạm).

### 2.3. Hệ Thống Trạng Thái Bất Lợi (`Modular Status Effect System`)
* Mọi hiệu ứng (`BURN` - Thiêu đốt, `FREEZE` - Đóng băng, `STUN` - Choáng, `POISON` - Trúng độc, `ARMOR_BREAK` - Phá giáp) được quản lý qua các đối tượng tái sử dụng `StatusEffectInstance` gắn trên `CombatActor`:
  * **`duration_sec`:** Tổng thời gian tồn tại của hiệu ứng.
  * **`tick_interval_sec`:** Chu kỳ kích hoạt sát thương định kỳ (ví dụ mỗi `1.0s` rút máu 1 lần đối với `BURN`/`POISON`).
  * **`stat_modifiers`:** Bảng điều chỉnh chỉ số động (ví dụ `FREEZE` giảm `50%` tốc độ di chuyển & tốc độ đánh; `ARMOR_BREAK` giảm `30%` phòng thủ).
  * **`stack_policy`:** Quy tắc xử lý khi dính trùng hiệu ứng (`REFRESH_DURATION` - làm mới thời gian, hoặc `STACK_INTENSITY` - cộng dồn tầng sát thương tối đa 5 tầng).

---

## 3. TRÍ TUỆ NHÂN TẠO KẺ ĐỊCH (`ENEMY AI FSM`) & HỆ THỐNG RƠI ĐỒ

1. **Máy Trạng Thái Quái Vật (`EnemyBrain`):**
   * `AI_IDLE_PATROL`: Đi tuần ngẫu nhiên quanh điểm neo (`spawn_anchor`) trong bán kính `8.0m`.
   * `AI_PURSUIT`: Phát hiện Player trong tầm nhìn (`14.0m`) -> Tiếp cận đến tầm đánh (`attack_range`). Nếu Player chạy xa hơn `24.0m` (`leash_radius`), ngừng đuổi, chạy về điểm neo và hồi đầy HP.
   * `AI_TELEGRAPH_ATTACK`: Trước khi tung đòn đánh nguy hiểm, bật tín hiệu cảnh báo nháy đỏ trên vũ khí trong `0.35s` để người chơi kịp quan sát và bấm nút Phản đòn (`Parry`) hoặc Né (`Dodge`).
2. **Vật Phẩm Rơi (`LootDrop`):**
   * Lấy từ `ActorPool`, tự động bật lực hút bay về phía Player khi khoảng cách `< 3.5m`. Khi chạm Player: cộng vào túi đồ trên RAM, ghi nối tiếp ngay 1 bản ghi vào `BinaryWalStorage` (`active.wal`), phát âm thanh từ `AudioPool` và trả về `ActorPool`.
