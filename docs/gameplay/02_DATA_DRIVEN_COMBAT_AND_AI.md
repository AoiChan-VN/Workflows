# GDD-02: DATA-DRIVEN COMBAT, PHYSICS SERVER HITBOX, SPECIES & ENEMY AI
**DOCUMENT ID:** `GDD-02` | **MODULE PATHS:** `res://source/gameplay/combat/`, `source/gameplay/actors/` | **DEPENDENCIES:** `STD-00`, `TDD-01`, `TDD-02`, `TDD-03`, `GDD-01`

> **CHỈ THỊ THIẾT KẾ CHO AI:** Toàn bộ chiến đấu và quái vật tuân thủ **Data-Driven & C++ PhysicsServer3D First**. Nghiêm cấm viết cứng chuỗi combo hoặc spawn node `Area3D` tạm thời để kiểm tra đánh trúng. Mọi sinh vật bắt buộc khai báo `SpeciesType` & `LocomotionDomain` trong `res://data/schemas/species.json`.

---

## 1. HỆ THỐNG CHIẾN ĐẤU HƯỚNG DỮ LIỆU (`CombatLoop` + `CombatFormulas`)

### 1.1. Đồ Thị Chuỗi Combo Không Code Chết (`res://data/schemas/skills.json`)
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

### 1.2. Đỡ Đòn, Phản Đòn (`Block & Perfect Parry`) & Bộ Đệm Lệnh (`Input Buffer`)
1. **Input Buffering (`0.15s`):** Ghi nhận thao tác bấm nút trong `150ms` cuối của đòn đánh để tự động thi triển ngay khi hết pha thu chiêu.
2. **Đỡ Đòn Thường (`STATE_GUARD`):** Giữ nút phòng thủ giảm `70%` sát thương, trừ Thể lực tỷ lệ thuận lực đánh; cạn Thể lực bị `STATE_STAGGER`.
3. **Phản Đòn Chuẩn Thời Điểm (`Perfect Parry — 0.15s`):**
   * Bấm phòng thủ trong `0.15s` trước va chạm -> Vô hiệu hóa **`100%`** sát thương, không mất Thể lực, kích hoạt **Hit-Stop (`0.05s`)**, phát tia lửa từ `VfxPool`, gây choáng `STATE_STAGGER` và mở khóa `counter_skill_id` trong `1.5s`.

### 1.3. Truy Vấn Hitbox Chuẩn C++ `PhysicsServer3D` (`res://source/gameplay/combat/combat_loop.gd`)
```gdscript
# res://source/gameplay/combat/combat_loop.gd
class_name CombatLoop
extends SubsystemContract

const HITBOX_MASK_ENEMY: int = 1 << 4 # Layer 5: EnemyHurtbox
const MAX_HIT_RESULTS: int = 16

var _sphere_shape: SphereShape3D = SphereShape3D.new()
var _query: PhysicsShapeQueryParameters3D = PhysicsShapeQueryParameters3D.new()

func on_subsystem_init() -> void:
	_sphere_shape.radius = 2.2
	_query.shape = _sphere_shape
	_query.collide_with_areas = true
	_query.collide_with_bodies = false
	_query.collision_mask = HITBOX_MASK_ENEMY

func query_melee_targets(world_space_rid: RID, origin: Vector3, radius: float, exclude_rids: Array[RID]) -> Array[Dictionary]:
	_sphere_shape.radius = radius
	_query.transform = Transform3D(Basis.IDENTITY, origin)
	_query.exclude = exclude_rids
	var direct_state: PhysicsDirectSpaceState3D = PhysicsServer3D.space_get_direct_state(world_space_rid)
	if direct_state == null:
		return []
	return direct_state.intersect_shape(_query, MAX_HIT_RESULTS)
```

---

## 2. TRẠNG THÁI BẤT LỢI (`StatusEffect`) & PHÂN LOẠI LOÀI (`SpeciesType`)

### 2.1. Hiển Thị Trạng Thái Bất Lợi Kép (`res://source/gameplay/combat/status_effect.gd`)
* **Lớp 1 — Toàn thân (`Shader & Socket VFX`):**
  * `STUN`: Vòng sao từ `VfxPool` gắn `HeadTopSocket` + gục người.
  * `FREEZE`: `set_instance_shader_parameter(&"freeze_amount", 1.0)` + khóa `AnimationTree`.
  * `BURN` / `POISON`: Hạt lửa/khói độc từ `VfxPool` gắn `ChestSocket`.
* **Lớp 2 — Icon 2D:** Chỉ hiện dưới thanh máu Boss/Mục tiêu đang khóa ở mép trên màn hình.

### 2.2. Phân Loại Sinh Vật Theo Loài (`res://data/schemas/species.json`)
| Mã Loài (`SpeciesType`) | Miền Vận Động (`LocomotionDomain`) | Quy Tắc Vật Lý & Năng Lực Bắt Buộc |
| :--- | :--- | :--- |
| **`BEAST` / `HUMANOID` / `CONSTRUCT`** | `TERRESTRIAL` *(Mặt đất)* | Chịu trọng lực mặt đất (`is_on_floor()`), cấm gắn `FlightAbility`, dừng trước vực sâu. |
| **`AVIAN` / `DRAGON` / `SKY_SPIRIT`** | `AERIAL` *(Phi hành)* | Gắn `FlightAbility`, tuần tra ở `preferred_altitude`, hạ cánh khi bị `STUN` hoặc `FREEZE`. |
| **`AQUATIC` / `AMPHIBIAN`** | `AMPHIBIOUS` *(Lưỡng cư)* | Di chuyển bình thường cả trên cạn lẫn dưới vùng mặt nước `stylized_water`. |
| **`WRAITH` / `ELEMENTAL`** | `ETHEREAL` *(Phi vật thể)* | Lơ lửng cố định `0.8m` (`hover_offset`), miễn nhiễm bẫy mặt đất. |

---

## 3. TRÍ TUỆ NHÂN TẠO (`EnemyAi`) & THOẠI NỔI (`SpeechBubble`)

1. **Máy Trạng Thái (`res://source/gameplay/actors/enemy_ai.gd`):**
   * `AI_PATROL` (`8.0m` quanh neo) -> `AI_PURSUIT` (`14.0m`, leash `24.0m`) -> `AI_TELEGRAPH` (cảnh báo đỏ `0.35s`).
   * Khi gặp vật cản phức tạp, dùng **`NavigationServer3D.map_get_path()`** tối đa `4Hz`, cấm tự viết A* bằng GDScript.
   * Khi `VisibleOnScreenNotifier3D` báo ra ngoài màn hình -> hạ AI xuống **`5Hz`**, tắt `AnimationTree`.
2. **Thoại Nổi (`SpeechBubble`):** Lấy từ `FloatingUiPool` hiện trên đầu Boss khi chuyển Phase/tung chiêu tối thượng (`2.5s`).
