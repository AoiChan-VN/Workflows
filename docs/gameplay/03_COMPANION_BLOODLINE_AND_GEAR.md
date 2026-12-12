# GDD-03: UNIFIED COMPANION SYSTEM, BLOODLINE EVOLUTION & GEAR
**DOCUMENT ID:** `GDD-03` | **MODULE PATHS:** `res://source/gameplay/companions/`, `source/gameplay/progression/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `GDD-01`, `GDD-02`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Hệ thống **Thú Cưng (`Pet`)**, **Linh Sủng (`Spirit Beast`)** và **Pháp Khí (`Sacred Artifact`)** dùng chung một lõi phát triển **`BloodlineTrait`**. Tuyệt đối cấm dùng `NavigationAgent3D` cho Thú cưng/Linh sủng đi theo nhân vật; bắt buộc dùng **Rubber-Banding `FollowAnchor` + `Distance Warp`**.

---

## 1. HỆ THỐNG THÚ CƯNG & LINH SỦNG (`CompanionActor` + `CompanionPool`)

### 1.1. Phân Tầng Bậc Tiến Hóa (`CompanionTier`)
Thú cưng và Linh sủng dùng chung cấu trúc `CompanionActor` (`res://source/gameplay/companions/companion_actor.gd`) tái sử dụng từ `CompanionPool`:

1. **Bậc 1 — Thú Cưng (`TIER_PET` — Bạn Đồng Hành Phi Chiến Đấu):**
   * **Vai trò:** Đi theo bên cạnh nhân vật, **không có AI tấn công quái vật**.
   * **Tính năng:** Hào quang cộng chỉ số thụ động (`Passive Aura`) + tự động hút vật phẩm rơi (`LootDrop`) trong bán kính `10.0m`.
2. **Bậc 2 — Linh Sủng (`TIER_SPIRIT_BEAST` — Chiến Hữu Hỗ Trợ Chiến Đấu):**
   * **Điều kiện mở khóa:** Đột phá qua `BloodlineTrait`.
   * **Tính năng:** Đổi ngoại hình trưởng thành, kích hoạt AI hỗ trợ chiến đấu; nếu có `"can_fly": true` trong `res://data/schemas/companions.json` sẽ gắn `FlightAbility` để làm thú cưỡi bay 3D.

### 1.2. Thuật Toán Di Chuyển Rubber-Banding Steering (Cấm NavMesh)
* Bám theo điểm neo vô hình sau vai trái Player (`CompanionFollowAnchor`) bằng nội suy vận tốc mượt (`lerp()`).
* **Distance Warp:** Khoảng cách vượt `12.0m` lập tức phát VFX nhỏ từ `VfxPool` và dịch chuyển ngay về cạnh `CompanionFollowAnchor`.
* **3 Chế Độ Nhanh Trên HUD:** `MODE_COMBAT` / `MODE_SUPPORT` / `MODE_STOWED`.

---

## 2. HỆ THỐNG HUYẾT MẠCH & PHÁP KHÍ (`BloodlineTrait`)

* **`BloodlineTrait` (`res://source/gameplay/companions/bloodline_trait.gd`):** Dùng chung một cấu trúc cho cả Thú cưng/Linh sủng và Pháp khí:
  * **Kích Hoạt Nút Huyết Mạch (`Node 1 -> Node 10`):** Cộng dồn `%ATK`, `%CritRate`, `%ElementalDMG`.
  * **Đột Phá Phẩm Chất (`Ascension`):** Đủ 10 nút thì dùng Đan Dược Đột Phá nâng bậc (*Phàm Thú -> Linh Thú -> Thánh Thú -> Thần Thú*).

---

## 3. HỆ THỐNG TRANG BỊ 8 Ô, CHỈ SỐ & RƠI ĐỒ (`PlayerModel` & `LootDrop`)

### 3.1. `PlayerModel` (`res://source/gameplay/progression/player_model.gd`)
* Kế thừa `SaveableContract` (`CURRENT_SCHEMA_VERSION`, `serialize_state()`, `migrate_save_data()`).
* **8 Ô Trang Bị Chuẩn:** `MAIN_WEAPON`, `SUB_WEAPON`, `HELMET`, `ARMOR`, `GLOVES`, `BOOTS`, `ACCESSORY_1`, `ACCESSORY_2` + `Mount Slot`.
* Mỗi lần mặc/tháo trang bị hoặc nâng `BloodlineTrait`, tính lại tổng chỉ số (`MaxHP`, `MaxStamina`, `ATK`, `DEF`, `CritRate`, `CritMult`, `MoveSpeed`) và gọi `SaveSubsystem.save_contract_object(self)`.

### 3.2. `LootDrop` (`res://source/gameplay/actors/loot_drop.gd`)
* Kế thừa `PoolableContract`, lấy từ `ActorPool`, văng parabol nhẹ kèm cột sáng phân biệt độ hiếm.
* Bật lực hút bay về Player (`3.5m`) hoặc Companion ở `MODE_SUPPORT` (`10.0m`).
* Khi nhặt: cộng túi đồ, ghi `SaveSubsystem`, phát SFX qua `AudioPool`, gọi `SpatialCullingSubsystem.unregister_visual()` và `request_return_to_pool()`.
