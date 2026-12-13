# Standards 05: Complete JSON Data Schemas & Localization Templates

**Document ID:** `STD-05`  
**Module Path:** `res://data/schemas/`, `res://data/locales/`  
**Dependencies:** `STD-02`, `GDD-01`, `GDD-02`

---

## 1. Quy Định Kiểu Dữ Liệu Chung Cho 8 Tệp JSON (`res://data/schemas/`)

Mọi khóa gốc trong Object JSON phải là `snake_case` khớp `StringName`. Tuyệt đối không đặt khoảng trắng hoặc chữ hoa trong ID.

### 1.1. `items.json`
```json
{
  "item_sword_azure": {
    "slot": "MAIN_WEAPON",
    "rarity": 3,
    "stackable": false,
    "hp": 0.0,
    "stamina": 10.0,
    "atk": 42.0,
    "def": 0.0,
    "crit_rate": 0.06,
    "crit_mult": 0.15,
    "move_speed_bonus": 0.0,
    "mesh_path": "res://assets/items/sword_azure.glb",
    "lore_id": "sword_azure"
  },
  "item_gold_pouch": {
    "slot": "CONSUMABLE",
    "rarity": 1,
    "stackable": true,
    "gold_value": 25
  }
}
```

### 1.2. `skills.json` (Combat + Mobility Skills)
```json
{
  "atk_01": {
    "category": "MELEE",
    "next_combo_id": "atk_02",
    "startup_sec": 0.12,
    "active_sec": 0.10,
    "recovery_sec": 0.24,
    "damage_mult": 1.0,
    "stamina_cost": 0.0,
    "cooldown_sec": 0.0,
    "invulnerability_sec": 0.0,
    "vfx_id": "vfx_slash_01",
    "sfx_id": "sfx_swing_01",
    "apply_status_id": ""
  },
  "skill_dash": {
    "category": "MOBILITY",
    "next_combo_id": "",
    "startup_sec": 0.0,
    "active_sec": 0.22,
    "recovery_sec": 0.10,
    "dash_speed": 15.0,
    "stamina_cost": 18.0,
    "cooldown_sec": 1.2,
    "invulnerability_sec": 0.14,
    "vfx_id": "vfx_dash_dust",
    "sfx_id": "sfx_dash"
  }
}
```

### 1.3. `species.json`
```json
{
  "BEAST": { "domain": "TERRESTRIAL", "can_fly": false, "hover_offset": 0.0 },
  "HUMANOID": { "domain": "TERRESTRIAL", "can_fly": false, "hover_offset": 0.0 },
  "AVIAN": { "domain": "AERIAL", "can_fly": true, "preferred_altitude": 12.0 },
  "AQUATIC": { "domain": "AMPHIBIOUS", "can_fly": false, "swim_speed_mult": 1.15 },
  "WRAITH": { "domain": "ETHEREAL", "can_fly": false, "hover_offset": 0.8 }
}
```

### 1.4. `actors.json`, `mounts.json`, `companions.json`, `status_effects.json`
```json
// actors.json
{
  "mob_wolf": {
    "species": "BEAST",
    "is_boss": false,
    "max_hp": 140,
    "atk": 18.0,
    "def": 8.0,
    "detect_radius": 14.0,
    "leash_radius": 24.0,
    "loot_table": ["item_gold_pouch"]
  }
}
```
```json
// mounts.json
{
  "mount_azure_sword": {
    "mount_type": "SWORD_MOUNT",
    "mount_scale": 1.45,
    "socket_name": "FootMountSocket",
    "base_speed": 18.0,
    "boost_mult": 1.85,
    "camera_fov": 68.0
  }
}
```
```json
// companions.json
{
  "pet_fox": {
    "tier": "TIER_PET",
    "can_fly": false,
    "loot_magnet_radius": 10.0,
    "passive_atk_pct": 0.05
  },
  "beast_roc": {
    "tier": "TIER_SPIRIT_BEAST",
    "can_fly": true,
    "loot_magnet_radius": 10.0,
    "passive_atk_pct": 0.12
  }
}
```
```json
// status_effects.json
{
  "status_stun": { "duration_sec": 2.0, "dot_damage_per_sec": 0, "vfx_id": "vfx_stun_stars" },
  "status_freeze": { "duration_sec": 2.5, "dot_damage_per_sec": 0, "vfx_id": "" },
  "status_burn": { "duration_sec": 4.0, "dot_damage_per_sec": 12, "vfx_id": "vfx_burn_flame" },
  "status_armor_break": { "duration_sec": 5.0, "def_reduction_pct": 0.25, "vfx_id": "" }
}
```

---

## 2. Mẫu Localization 2 Tầng (`strings/ui_hud.po` & `lore/*.bbcode`)

```po
# res://data/locales/vi/strings/ui_hud.po
msgid ""
msgstr ""
"Language: vi\n"
"MIME-Version: 1.0\n"
"Content-Type: text/plain; charset=UTF-8\n"

msgid "UI_SETTINGS_TITLE"
msgstr "Cài Đặt Hệ Thống"

msgid "LORE_NOT_FOUND"
msgstr "Chưa có ghi chép cho vật phẩm này."
```

```bbcode
# res://data/locales/vi/lore/items/sword_azure.bbcode
[b]Thanh Vân Kiếm[/b]
[color=#7dd3fc]Phẩm chất: Linh Bảo[/color]
Rèn từ huyền thiết đỉnh núi tuyết, hỗ trợ ngự kiếm phi hành trên không trung.
```
