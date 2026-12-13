# Gameplay 06: Data-Driven Combat Loop, `PhysicsServer3D` Hitboxes & Parry (`CombatLoop`)

**Document ID:** `GDD-06`  
**Module Paths:** `res://source/gameplay/combat/combat_loop.gd`, `combat_formulas.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-02`, `GDD-01`

---

## 1. Đồ Thị Combo Hướng Dữ Liệu (`skills.json`) & Cơ Chế Chiến Đấu 60Hz

1. **Chuỗi Combo Đồ Thị:** Không code cứng chuỗi chiêu trong GDScript; đọc `next_combo_id`, `startup_sec`, `active_sec`, `recovery_sec`, `damage_mult`, `stamina_cost`, `vfx_id`, `sfx_id`, `apply_status_id` từ `CatalogSubsystem`.
2. **Input Buffering (`0.15s`):** Lưu lệnh bấm nút trong `150ms` cuối pha đánh để kích hoạt mượt ở khung hình đầu tiên của đòn kế tiếp.
3. **Guard & Perfect Parry (`0.15s`):**
   * Giữ Guard: giảm `70%` sát thương, trừ Stamina theo đòn; cạn Stamina chuyển `STATE_STAGGER`.
   * Bấm Guard trong `0.15s` trước va chạm: chặn `100%` sát thương, `0` mất Stamina, kích hoạt `hit_stop_triggered(0.05, 0.08)`, phát VFX tia lửa và mở khóa `counter_skill_id` trong `1.5s`.
4. **Hitbox C++ `PhysicsServer3D`:** Dùng `PhysicsShapeQueryParameters3D` + `SphereShape3D` cấp phát sẵn 1 lần trong `on_subsystem_init()`, lọc trực tiếp theo Bitmask Layer `1 << 4` (`EnemyHurtbox`).

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/combat/combat_loop.gd
class_name CombatLoop
extends SubsystemContract

const HITBOX_MASK_ENEMY: int = 1 << 4
const HITBOX_MASK_PLAYER: int = 1 << 3
const MAX_HIT_RESULTS: int = 16
const PARRY_WINDOW_SEC: float = 0.15
const INPUT_BUFFER_SEC: float = 0.15

var _sphere_shape: SphereShape3D = SphereShape3D.new()
var _query: PhysicsShapeQueryParameters3D = PhysicsShapeQueryParameters3D.new()

func on_subsystem_init() -> void:
	_sphere_shape.radius = 2.2
	_query.shape = _sphere_shape
	_query.collide_with_areas = true
	_query.collide_with_bodies = false
	_query.collision_mask = HITBOX_MASK_ENEMY

func query_melee_targets(world_space_rid: RID, origin: Vector3, radius: float, mask: int, exclude_rids: Array[RID]) -> Array[Dictionary]:
	_sphere_shape.radius = radius
	_query.transform = Transform3D(Basis.IDENTITY, origin)
	_query.collision_mask = mask
	_query.exclude = exclude_rids
	var direct_state: PhysicsDirectSpaceState3D = PhysicsServer3D.space_get_direct_state(world_space_rid)
	if direct_state == null:
		return []
	return direct_state.intersect_shape(_query, MAX_HIT_RESULTS)
```

### `res://source/gameplay/combat/combat_formulas.gd`
```gdscript
# res://source/gameplay/combat/combat_formulas.gd
class_name CombatFormulas
extends RefCounted

static func compute_damage(atk: float, skill_mult: float, target_def: float, crit_rate: float, crit_mult: float) -> Dictionary:
	var mitigation: float = 100.0 / (100.0 + maxf(0.0, target_def))
	var base_dmg: float = atk * skill_mult * mitigation
	var is_crit: bool = randf() < clampf(crit_rate, 0.0, 1.0)
	if is_crit:
		base_dmg *= maxf(1.2, crit_mult)
	return {
		"amount": maxi(1, int(roundf(base_dmg))),
		"is_crit": is_crit
	}
```
