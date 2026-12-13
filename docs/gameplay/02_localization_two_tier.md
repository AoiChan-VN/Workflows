# Gameplay 02: Two-Tier Localization Pipeline (`LocaleSubsystem`)

**Document ID:** `GDD-02`  
**Module Path:** `res://source/gameplay/catalog/locale_subsystem.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-03`

---

## 1. Chiến Lược Đa Ngôn Ngữ 2 Tầng Tiết Kiệm RAM

Để hỗ trợ đa ngôn ngữ (`vi`, `en`, mở rộng thêm qua Hot-Update `.pck`) mà không làm phình bộ nhớ RAM trên thiết bị 3GB–4GB:

1. **Tầng 1 — Chuỗi Ngắn UI & Catalog (`.po` GNU Gettext trong `TranslationServer` C++):**
   * Các tệp `res://data/locales/<lang>/strings/ui_hud.po` và `catalog.po` được biên dịch/nạp qua `ResourceLoader` chỉ cho **1 ngôn ngữ hiện tại** vào `TranslationServer`.
   * Khi đổi ngôn ngữ trong `SettingsView`, gọi `TranslationServer.clear()` rồi nạp gói ngôn ngữ mới để giải phóng ngay ngôn ngữ cũ khỏi RAM.
2. **Tầng 2 — Văn Bản Cốt Truyện Dài (`.bbcode` On-Demand):**
   * Toàn bộ mô tả truyền thuyết vật phẩm, thư từ, cốt truyện nhiệm vụ lưu tại `res://data/locales/<lang>/lore/**/*.bbcode`.
   * Chỉ đọc vào `RichTextLabel` khi người chơi bấm mở `LoreModal`, và giải phóng chuỗi ngay khi đóng modal.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/catalog/locale_subsystem.gd
class_name LocaleSubsystem
extends SubsystemContract

var _active_locale: String = "vi"
var _loaded_translations: Array[Translation] = []

func on_subsystem_init() -> void:
	var cfg: ConfigSubsystem = GameEngine.get_subsystem(ConfigSubsystem) as ConfigSubsystem
	var lang: String = cfg.language_code if cfg != null else "vi"
	apply_locale(lang)

func apply_locale(lang_code: String) -> void:
	for prev: Translation in _loaded_translations:
		TranslationServer.remove_translation(prev)
	_loaded_translations.clear()

	_active_locale = lang_code
	TranslationServer.set_locale(lang_code)

	var paths: Array[String] = [
		"res://data/locales/%s/strings/ui_hud.po" % lang_code,
		"res://data/locales/%s/strings/catalog.po" % lang_code
	]
	for path: String in paths:
		if ResourceLoader.exists(path):
			var tr_res: Translation = ResourceLoader.load(path) as Translation
			if tr_res != null:
				TranslationServer.add_translation(tr_res)
				_loaded_translations.append(tr_res)

func load_lore_bbcode(category: String, entry_id: StringName) -> String:
	var path: String = "res://data/locales/%s/lore/%s/%s.bbcode" % [_active_locale, category, String(entry_id)]
	if FileAccess.file_exists(path):
		return FileAccess.get_file_as_string(path)
	return tr(&"LORE_NOT_FOUND")
```
