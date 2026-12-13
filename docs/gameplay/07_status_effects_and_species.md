# Gameplay 07: Dual-Layer Status Effects & Species Domain Rules (`StatusEffect`)

**Document ID:** `GDD-07`  
**Module Path:** `res://source/gameplay/combat/status_effect.gd`  
**Dependencies:** `STD-01`, `ENG-10`, `ENG-11`, `GDD-01`

---

## 1. Hiển Thị Trạng Thái Bất Lợi Kép (`StatusEffect`)

* **Lớp 1 — Toàn Thân (Shader Uniform + Socket VFX từ `VfxPool`):**
  * `STUN`: Gắn vòng sao từ `VfxPool` vào `HeadTopSocket` + kích hoạt state choáng trên `AnimationTree`.
  * `FREEZE`: Gọi `mesh.set_instance_shader_parameter(&"freeze_amount", 1.0)` trên `toon_mobile.gdshader` + tạm dừng `AnimationTree.active = false`.
  * `BURN` / `POISON`: Gắn hạt lửa/khói độc từ `VfxPool` vào `ChestSocket`, tích sát thương theo tick `1.0s` (không dùng `_process` mỗi frame).
* **Lớp 2 — Icon 2D Trên HUD:** Chỉ hiển thị biểu tượng đếm ngược dưới thanh máu Boss/Mục tiêu đang khóa để tránh rối mắt trên màn hình điện thoại.

---

## 2. Ma Trận Phân Loại Sinh Vật Theo Loài (`res://data/schemas/species.json`)

Mọi sinh vật khi sinh ra từ `ActorPool` bắt buộc ánh xạ `SpeciesType` sang `LocomotionDomain`:

| Mã Loài (`SpeciesType`) | Miền Vận Động (`LocomotionDomain`) | Quy Tắc Vật Lý & Năng Lực Bắt Buộc |
| :--- | :--- | :--- |
| `BEAST` / `HUMANOID` / `CONSTRUCT` | `TERRESTRIAL` (Mặt đất) | Chịu trọng lực (`is_on_floor()`), cấm gắn `FlightAbility`, kiểm tra mép vực qua `PhysicsServer3D` raycast. |
| `AVIAN` / `DRAGON` / `SKY_SPIRIT` | `AERIAL` (Phi hành) | Gắn `FlightAbility` độc lập, tuần tra ở `preferred_altitude`, ép hạ cánh khi trúng `STUN` hoặc `FREEZE`. |
| `AQUATIC` / `AMPHIBIAN` | `AMPHIBIOUS` (Lưỡng cư) | Di chuyển bình thường cả trên cạn lẫn dưới vùng mặt nước `stylized_water`. |
| `WRAITH` / `ELEMENTAL` | `ETHEREAL` (Phi vật thể) | Lơ lửng cố định `0.8m` (`hover_offset`), miễn nhiễm bẫy mặt đất. |
