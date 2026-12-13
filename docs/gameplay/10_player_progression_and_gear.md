# Gameplay 10: Player Progression, 8-Slot Equipment & Encrypted Save State (`PlayerModel`)

**Document ID:** `GDD-10`  
**Module Path:** `res://source/gameplay/progression/player_model.gd`  
**Dependencies:** `STD-04`, `ENG-07`, `ENG-08`, `GDD-01`, `GDD-09`

---

## 1. Cấu Trúc 8 Ô Trang Bị & Bảng Chỉ Số Tổng Hợp

`PlayerModel` kế thừa `SaveableContract` (`CURRENT_SCHEMA_VERSION`, `migrate_save_data()`) và lưu trữ vào `SaveSubsystem` (tự động nén ZSTD + mã hóa AES-256 + HMAC-SHA256):

* **8 Ô Trang Bị Chuẩn + 1 Ô Phương Tiện Bay:**
  `MAIN_WEAPON`, `SUB_WEAPON`, `HELMET`, `ARMOR`, `GLOVES`, `BOOTS`, `ACCESSORY_1`, `ACCESSORY_2`, `MOUNT_SLOT`.
* **Tính Lại Chỉ Số (`recalculate_stats()`):** Chỉ thực thi khi mặc/tháo trang bị, lên cấp hoặc nâng `BloodlineTrait` (tuyệt đối không tính lại mỗi frame). Tổng hợp `MaxHP`, `MaxStamina`, `ATK`, `DEF`, `CritRate`, `CritMult`, `MoveSpeed`.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/progression/player_model.gd
class_name PlayerModel
extends SaveableContract

const SCHEMA_VERSION: int = 2
const EQUIPMENT_SLOTS: Array[StringName] = [
	&"MAIN_WEAPON", &"SUB_WEAPON", &"HELMET", &"ARMOR",
	&"GLOVES", &"BOOTS", &"ACCESSORY_1", &"ACCESSORY_2", &"MOUNT_SLOT"
]

var level: int = 1
var exp_points: int = 0
var gold: int = 0
var equipped_items: Dictionary[StringName, StringName] = {}
var inventory_counts: Dictionary[StringName, int] = {}
var active_companion_id: StringName = &""
var computed_stats: Dictionary[StringName, float] = {}

func get_save_key() -> String:
	return "player_profile_v2"

func serialize_state() -> Dictionary:
	return {
		"schema_version": SCHEMA_VERSION,
		"level": level,
		"exp": exp_points,
		"gold": gold,
		"equipped": equipped_items.duplicate(),
		"inventory": inventory_counts.duplicate(),
		"companion": String(active_companion_id)
	}

func migrate_save_data(data: Dictionary, from_version: int) -> Dictionary:
	var out: Dictionary = data.duplicate(true)
	if from_version < 2:
		if not out.has("companion"):
			out["companion"] = ""
		out["schema_version"] = SCHEMA_VERSION
	return out

func _apply_migrated_state(data: Dictionary) -> void:
	level = maxi(1, int(data.get("level", 1)))
	exp_points = maxi(0, int(data.get("exp", 0)))
	gold = maxi(0, int(data.get("gold", 0)))
	active_companion_id = StringName(str(data.get("companion", "")))

	equipped_items.clear()
	var raw_eq: Variant = data.get("equipped", {})
	if raw_eq is Dictionary:
		for k: Variant in raw_eq.keys():
			equipped_items[StringName(str(k))] = StringName(str(raw_eq[k]))

	inventory_counts.clear()
	var raw_inv: Variant = data.get("inventory", {})
	if raw_inv is Dictionary:
		for k: Variant in raw_inv.keys():
			inventory_counts[StringName(str(k))] = maxi(0, int(raw_inv[k]))

	recalculate_stats()

func recalculate_stats() -> void:
	var max_hp: float = 200.0 + float(level - 1) * 28.0
	var max_stamina: float = 100.0
	var atk: float = 24.0 + float(level - 1) * 4.0
	var def: float = 10.0 + float(level - 1) * 2.0
	var crit_rate: float = 0.08
	var crit_mult: float = 1.50
	var move_speed: float = 1.0

	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog != null:
		for slot: StringName in equipped_items.keys():
			var item_id: StringName = equipped_items[slot]
			var item_data: Dictionary = catalog.get_record(&"items", item_id)
			max_hp += float(item_data.get("hp", 0.0))
			max_stamina += float(item_data.get("stamina", 0.0))
			atk += float(item_data.get("atk", 0.0))
			def += float(item_data.get("def", 0.0))
			crit_rate += float(item_data.get("crit_rate", 0.0))
			crit_mult += float(item_data.get("crit_mult", 0.0))
			move_speed += float(item_data.get("move_speed_bonus", 0.0))

	computed_stats.clear()
	computed_stats[&"max_hp"] = max_hp
	computed_stats[&"max_stamina"] = max_stamina
	computed_stats[&"atk"] = atk
	computed_stats[&"def"] = def
	computed_stats[&"crit_rate"] = clampf(crit_rate, 0.0, 1.0)
	computed_stats[&"crit_mult"] = crit_mult
	computed_stats[&"move_speed"] = move_speed
```
