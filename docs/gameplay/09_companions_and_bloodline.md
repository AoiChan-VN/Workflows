# Gameplay 09: Unified Companion System, Rubber-Banding & Bloodline Ascension

**Document ID:** `GDD-09`  
**Module Paths:** `res://source/gameplay/companions/companion_actor.gd`, `companion_pool.gd`, `bloodline_trait.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-06`, `GDD-05`

---

## 1. Phân Tầng Tiến Hóa (`CompanionActor` + `CompanionPool`)

Thú cưng, Linh sủng và Pháp khí dùng chung kiến trúc dữ liệu & phát triển thông qua `CompanionPool` (`MAX_COMPANION_INSTANCES = 6`):

1. **Bậc 1 — Thú Cưng (`TIER_PET`):**
   * Đi theo cạnh nhân vật, **không có AI tấn công**.
   * Cung cấp hào quang cộng chỉ số thụ động (`Passive Aura`) và tự động hút `LootDrop` trong bán kính `10.0m` khi ở `MODE_SUPPORT`.
2. **Bậc 2 — Linh Sủng (`TIER_SPIRIT_BEAST`):**
   * Mở khóa sau khi đột phá qua `BloodlineTrait`: đổi ngoại hình trưởng thành, mở khóa AI hỗ trợ chiến đấu.
   * Nếu `"can_fly": true` trong `companions.json`, gắn rời `FlightAbility` để làm thú cưỡi bay 3D.

---

## 2. Rubber-Banding Steering (Cấm `NavigationAgent3D`)

* Tuyệt đối cấm dùng `NavigationAgent3D` cho Thú cưng/Linh sủng đi theo Player.
* Bám theo điểm neo vô hình `CompanionFollowAnchor` phía sau vai trái nhân vật bằng nội suy vận tốc `lerp()`.
* **Distance Warp:** Khi khoảng cách vượt `12.0m`, phát VFX nhỏ từ `VfxPool` và dịch chuyển ngay về cạnh `CompanionFollowAnchor`.
* **3 Chế Độ Nhanh Trên HUD:** `MODE_COMBAT` / `MODE_SUPPORT` / `MODE_STOWED`.

---

## 3. Lõi Huyết Mạch & Pháp Khí (`BloodlineTrait`)

* Gồm 10 nút kích hoạt tuần tự (`Node 1 -> Node 10`), mỗi nút cộng dồn `%ATK`, `%CritRate`, `%ElementalDMG` đọc từ `CatalogSubsystem`.
* Đủ 10 nút cho phép thực hiện **Đột Phá Phẩm Chất (`Ascension`)**: *Phàm Thú -> Linh Thú -> Thánh Thú -> Thần Thú*.
