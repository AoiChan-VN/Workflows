# GDD-03: UNIFIED COMPANION SYSTEM, BLOODLINE EVOLUTION & GEAR
**DOCUMENT ID:** `GDD-03` | **MODULE PATHS:** `res://source/gameplay/companions/`, `source/gameplay/progression/` | **DEPENDENCIES:** `TDD-01`, `TDD-02`, `GDD-01`, `GDD-02`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Hệ thống **Thú Cưng (`Pet`)**, **Linh Sủng (`Spirit Beast`)** và **Pháp Khí (`Sacred Artifact`)** phải sử dụng **chung một kiến trúc lõi phát triển (`BloodlineProgressionComponent`)** để đạt tính tái sử dụng tối đa. Tuyệt đối cấm sử dụng `NavigationAgent3D` (NavMesh) cho Thú cưng/Linh sủng đi theo nhân vật vì gây quá nhiệt CPU Mobile và kẹt địa hình; bắt buộc dùng thuật toán **Rubber-Banding FollowAnchor + Distance Warp**.

---

## 1. HỆ THỐNG THÚ CƯNG & LINH SỦNG (`UNIFIED COMPANION SYSTEM`)

### 1.1. Phân Tầng Bậc Tiến Hóa (`CompanionTier`)
Thú cưng và Linh sủng dùng chung một cấu trúc thực thể `CompanionActor` (tái sử dụng từ `CompanionPool`), chỉ phân tách năng lực dựa trên bậc tiến hóa hiện tại trong dữ liệu:

1. **Bậc 1 — Thú Cưng (`TIER_PET` — Bạn Đồng Hành Phi Chiến Đấu):**
   * **Vai trò:** Đi theo bên cạnh nhân vật, **không có AI tấn công quái vật**.
   * **Tính năng:**
     * Cung cấp hào quang cộng chỉ số thụ động (`Passive Aura`: tăng tốc độ di chuyển, tăng tỷ lệ rơi đồ, tăng hồi phục Thể lực).
     * Tự động bay/chạy đi hút các vật phẩm rơi (`LootDrop`) trong bán kính `10.0m` quanh Player.
2. **Bậc 2 — Linh Sủng (`TIER_SPIRIT_BEAST` — Chiến Hữu Hỗ Trợ Chiến Đấu):**
   * **Điều kiện mở khóa:** Đột phá Huyết Mạch bằng **Đan Dược Tiến Hóa / Tinh Huyết** khi đạt đủ cấp độ Huyết Mạch.
   * **Tính năng mở khóa:**
     * Thay đổi ngoại hình 3D sang hình thái trưởng thành/chiến đấu.
     * Kích hoạt **`CompanionCombatFSM`**: Tự động tấn công mục tiêu Player đang đánh, tung kỹ năng nguyên tố chủ động và kích hoạt đòn hợp kích.
     * Nếu có gắn cờ `"can_fly": true` trong `companions.json`, tự động gắn `FlightCapabilityComponent` để Player triệu hồi làm **Thú cưỡi bay 3D**.

### 1.2. Thuật Toán Di Chuyển Bám Theo Không Dùng NavMesh (`Rubber-Banding Steering`)
* **Chống kẹt địa hình & tiết kiệm 100% CPU tìm đường:**
  * Nhân vật chính có sẵn một điểm neo vô hình nằm lệch phía sau bên vai trái (`CompanionFollowAnchor`).
  * `CompanionActor` tính vector hướng tới `CompanionFollowAnchor` và di chuyển bằng nội suy vận tốc mượt (`lerp`).
  * **Tự động dịch chuyển bắt kịp (`Distance Warp`):** Nếu khoảng cách giữa Pet và Player vượt quá `12.0m` (do Player bay lên trời, lướt qua vực hoặc dịch chuyển), Pet lập tức phát hiệu ứng lóe sáng nhỏ từ `VFXPool` và dịch chuyển ngay về cạnh `CompanionFollowAnchor`.
* **3 Chế Độ Hành Vi Chuyển Đổi Nhanh Trên HUD:**
  * `MODE_COMBAT` *(Chủ động chiến đấu — chỉ khả dụng khi đã tiến hóa thành Linh Sủng)*.
  * `MODE_SUPPORT` *(Hỗ trợ Buff & Tự động nhặt vật phẩm rơi)*.
  * `MODE_STOWED` *(Thu hồi vào ấn ký — ẩn mô hình 3D để giảm tải GPU khi vào vùng đông người hoặc đánh Boss)*.

---

## 2. HỆ THỐNG HUYẾT MẠCH & PHÁP KHÍ (`BLOODLINE & ARTIFACT MATRIX`)

* **Kiến Trúc Dùng Chung (`BloodlineProgressionComponent`):**
  * Dùng chung một bộ máy dữ liệu cho cả **Thú cưng/Linh sủng** lẫn **Pháp khí/Trang bị đặc biệt** (chỉ khác tên hiển thị trong tệp ngôn ngữ `.po` và bảng thông số JSON):
    * **Tẩy Luyện / Kích Hoạt Huyết Mạch:** Tiêu hao vật phẩm/đan dược để khai mở từng nút Huyết Mạch (`Node 1 -> Node 10`), cộng dồn chỉ số phần trăm (`+ATK%`, `+CritRate%`, `+ElementalDMG%`).
    * **Đột Phá Phẩm Chất (`Ascension`):** Khi kích hoạt đủ 10 nút Huyết Mạch, sử dụng Đan Dược Đột Phá để nâng bậc (ví dụ: *Phàm Thú -> Linh Thú -> Thánh Thú -> Thần Thú*), mở khóa ô kỹ năng mới và biến đổi ngoại hình.

---

## 3. HỆ THỐNG TRANG BỊ 8 Ô, CHỈ SỐ & RƠI ĐỒ (`PLAYER PROGRESSION`)

### 3.1. Quản Lý Chỉ Số & 8 Ô Trang Bị (`PlayerProgressionModel`)
* **8 Ô Trang Bị Chuẩn:**
  1. `MAIN_WEAPON` *(Vũ khí chính — quyết định chuỗi Combo Graph & hỗ trợ Ngự Kiếm nếu là Kiếm)*.
  2. `SUB_WEAPON` *(Vũ khí phụ / Khiên / Pháp bảo — quyết định khả năng Đỡ & Phản đòn Parry)*.
  3. `HELMET` *(Mũ / Trâm cài)*.
  4. `ARMOR` *(Y phục / Chiến giáp)*.
  5. `GLOVES` *(Hộ uyển / Găng tay)*.
  6. `BOOTS` *(Giày / Hài)*.
  7. `ACCESSORY_1` *(Nhẫn / Ngọc bội 1)*.
  8. `ACCESSORY_2` *(Nhẫn / Ngọc bội 2)*.
* **Công Thức Tổng Hợp Chỉ Số:** Mỗi lần mặc/tháo trang bị hoặc thay đổi bậc Huyết Mạch của Pet, `PlayerProgressionModel` tính lại tổng chỉ số (`MaxHP`, `MaxStamina`, `ATK`, `DEF`, `CritRate`, `CritMult`, `MoveSpeed`) và đẩy bản ghi cập nhật ngay vào `SaveSubsystem.put_profile(..., true)`.

### 3.2. Hệ Thống Vật Phẩm Rơi (`LootDrop` — `res://source/gameplay/actors/loot_drop.gd`)
* Lấy thực thể từ `ActorPool`, văng ra theo quỹ đạo parabol nhẹ khi quái bị tiêu diệt, hiển thị cột sáng phân biệt độ hiếm (Trắng, Lục, Lam, Tím, Vàng).
* Tự động bật lực hút bay về phía Player (hoặc Thú cưng ở chế độ `MODE_SUPPORT`) khi nằm trong bán kính `3.5m` (Player) hoặc `10.0m` (Pet).
* Khi chạm mục tiêu: Cộng vào túi đồ, ghi ngay vào `BinaryWalStorage` (`active.wal`), phát âm thanh từ `AudioPool` và thu hồi về `ActorPool`.
