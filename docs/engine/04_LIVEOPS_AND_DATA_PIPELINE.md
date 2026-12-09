# TDD-04: FAIL-SAFE LIVEOPS CDN & 2-TIER DATA LOCALIZATION PIPELINE
**DOCUMENT ID:** `TDD-04` | **MODULE PATHS:** `res://source/engine/live_ops/`, `source/gameplay/data/` | **DEPENDENCIES:** `TDD-01`, `TDD-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hạ tầng cập nhật nóng (Hot-Update) và cổng thông tin Web tĩnh vận hành trên **Cloudflare Pages + GitHub Pages** với chi phí bằng 0, tuân thủ 3 nguyên tắc tuyệt đối: **Fail-Safe (không bao giờ treo hay chặn game khi mất mạng, tắt tính năng hoặc thiếu file `.pck`)**, **Zero-Coupling (thay đổi tên miền Web hoặc Storage chỉ cần sửa 1 file JSON)**, và **Rolling Single File (luôn giữ duy nhất 1 file `.pck` trên máy người chơi)**.

---

## 1. HẠ TẦNG WEB TĨNH & HOT-UPDATE (`res://source/engine/live_ops/`)

### 1.1. Tách Biệt Cấu Hình Tuyệt Đối (`res://content/schemas/live_ops_config.json`)
Toàn bộ công tắc điều khiển và đường dẫn mạng của trò chơi được cô lập hoàn toàn vào một tệp JSON duy nhất. Khi nhà phát triển muốn tắt tính năng cập nhật nóng, đổi tên miền Cloudflare Pages, chuyển sang GitHub Pages, hoặc đổi kho lưu trữ file `.pck` (Cloudflare R2, AWS S3, GitHub Releases...), **chỉ cần chỉnh sửa tệp JSON này**, không đụng chạm bất kỳ dòng code nào:

```json
{
  "hot_update_enabled": true,
  "request_timeout_sec": 4.0,
  "primary_manifest_url": "https://pages.dev",
  "fallback_manifest_url": "https://github.io",
  "portal_home_url": "https://pages.dev",
  "portal_wiki_url": "https://pages.dev",
  "portal_guide_url": "https://pages.dev"
}
```

### 1.2. Cấu Trúc Tệp Điều Khiển Trên Web Tĩnh (`version.json`)
```json
{
  "has_active_patch": true,
  "patch_version": 1,
  "patch_url": "https://pages.dev",
  "patch_sha256": "8f434346648f6b96df89dda901c5176b10a6d83961dd3c1ac88b59b2dc327aa4",
  "patch_size_bytes": 3845120
}
```

### 1.3. Quy Trình `LiveOpsSubsystem` (`res://source/engine/live_ops/live_ops_subsystem.gd`)
```gdscript
class_name LiveOpsSubsystem
extends EngineSubsystem

signal status_changed(status_text: String)

const CONFIG_PATH: String = "res://content/schemas/live_ops_config.json"
const PATCH_DIR: String = "user://patches/"
const ACTIVE_PCK_PATH: String = "user://patches/active_patch.pck"
const TEMP_PCK_PATH: String = "user://patches/download.tmp"
const LOCAL_MANIFEST_PATH: String = "user://patches/manifest.json"

var _config: Dictionary = {}

func execute_boot_patch_check() -> bool:
	_load_config()
	_verify_and_mount_local_patch()

	var enabled: bool = bool(_config.get("hot_update_enabled", false))
	var primary_url: String = str(_config.get("primary_manifest_url", "")).strip_edges()
	var fallback_url: String = str(_config.get("fallback_manifest_url", "")).strip_edges()

	if not enabled or (primary_url.is_empty() and fallback_url.is_empty()):
		return false

	status_changed.emit("Đang kiểm tra bản cập nhật dữ liệu...")
	var timeout: float = float(_config.get("request_timeout_sec", 4.0))

	var manifest: Dictionary = await _fetch_json(primary_url, timeout)
	if manifest.is_empty() and not fallback_url.is_empty():
		manifest = await _fetch_json(fallback_url, timeout)

	# Fail-Safe: Offline, lỗi server hoặc chưa có manifest -> Vào game bình thường
	if manifest.is_empty():
		return false

	var has_patch: bool = bool(manifest.get("has_active_patch", false))
	var remote_ver: int = int(manifest.get("patch_version", 0))
	var patch_url: String = str(manifest.get("patch_url", "")).strip_edges()
	var expected_sha256: String = str(manifest.get("patch_sha256", "")).strip_edges().to_lower()

	if not has_patch or patch_url.is_empty() or expected_sha256.is_empty():
		return false

	if remote_ver <= _get_local_version() and FileAccess.file_exists(ACTIVE_PCK_PATH):
		return false

	status_changed.emit("Đang tải gói cập nhật mới...")
	var ok: bool = await _download_to_disk(patch_url, TEMP_PCK_PATH, timeout * 6.0)
	if not ok:
		_remove_if_exists(TEMP_PCK_PATH)
		return false

	if _compute_sha256(TEMP_PCK_PATH) != expected_sha256:
		_remove_if_exists(TEMP_PCK_PATH)
		return false

	# Rolling Single File: Xóa sạch bản cũ, thay thế nguyên tử bằng duy nhất 1 file mới
	_remove_if_exists(ACTIVE_PCK_PATH)
	DirAccess.rename_absolute(TEMP_PCK_PATH, ACTIVE_PCK_PATH)
	_save_local_manifest(remote_ver, expected_sha256)

	return ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)

func open_portal_page(page_key: String) -> void:
	if _config.is_empty():
		_load_config()
	var target_url: String = str(_config.get(page_key, "")).strip_edges()
	if not target_url.is_empty():
		OS.shell_open(target_url)

func _load_config() -> void:
	if not FileAccess.file_exists(CONFIG_PATH):
		_config = {"hot_update_enabled": false}
		return
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(CONFIG_PATH))
	if parsed is Dictionary:
		_config = parsed

func _verify_and_mount_local_patch() -> void:
	if not DirAccess.dir_exists_absolute(PATCH_DIR):
		DirAccess.make_dir_recursive_absolute(PATCH_DIR)
	if not FileAccess.file_exists(ACTIVE_PCK_PATH):
		return
	var expected: String = _get_local_sha256()
	if expected.is_empty() or _compute_sha256(ACTIVE_PCK_PATH) != expected:
		_remove_if_exists(ACTIVE_PCK_PATH)
		_remove_if_exists(LOCAL_MANIFEST_PATH)
		return
	ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)

func _fetch_json(url: String, timeout: float) -> Dictionary:
	if url.is_empty():
		return {}
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return {}
	var res: Array = await http.request_completed
	http.queue_free()
	if int(res) != 200 or (res as PackedByteArray).is_empty():
		return {}
	var parsed: Variant = JSON.parse_string((res as PackedByteArray).get_string_from_utf8())
	return parsed if parsed is Dictionary else {}

func _download_to_disk(url: String, dest: String, timeout: float) -> bool:
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	http.download_file = dest
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return false
	var res: Array = await http.request_completed
	http.queue_free()
	return int(res) == 200 and FileAccess.file_exists(dest)

func _compute_sha256(path: String) -> String:
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return ""
	var ctx: HashingContext = HashingContext.new()
	ctx.start(HashingContext.HASH_SHA256)
	while file.get_position() < file.get_length():
		ctx.update(file.get_buffer(65536))
	file.close()
	return ctx.finish().hex_encode().to_lower()

func _get_local_version() -> int:
	if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
		return 0
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(LOCAL_MANIFEST_PATH))
	return int(parsed.get("patch_version", 0)) if parsed is Dictionary else 0

func _get_local_sha256() -> String:
	if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
		return ""
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(LOCAL_MANIFEST_PATH))
	return str(parsed.get("patch_sha256", "")).to_lower() if parsed is Dictionary else ""

func _save_local_manifest(ver: int, sha: String) -> void:
	var f: FileAccess = FileAccess.open(LOCAL_MANIFEST_PATH, FileAccess.WRITE)
	if f != null:
		f.store_string(JSON.stringify({"patch_version": ver, "patch_sha256": sha}))
		f.close()

func _remove_if_exists(path: String) -> void:
	if FileAccess.file_exists(path):
		DirAccess.remove_absolute(path)
```

---

## 2. QUY TRÌNH DỮ LIỆU EXCEL -> JSON & ĐA NGÔN NGỮ 2 TẦNG

1. **Dữ liệu số học (`Excel .xlsx` -> `JSON` trong `res://content/schemas/`):**
   * Game Designer nhập liệu trên Excel/Google Sheets và xuất ra các tệp JSON chuẩn hóa (`items.json`, `skills.json`, `species.json`, `actors.json`, `mounts.json`, `companions.json`, `status_effects.json`).
   * `CatalogSubsystem` nạp toàn bộ JSON vào RAM 1 lần lúc Boot với khóa `StringName` (`O(1)` lookup).
2. **Đa ngôn ngữ 2 tầng (`res://content/locales/<lang>/`):**
   * **Tầng 1 — Chuỗi ngắn (`.po` GNU Gettext):** Đặt tại `strings/ui_hud.po` và `strings/catalog.po`. Viết thuần văn bản trên GitHub Web hoặc Notepad. Lúc Boot chỉ nạp duy nhất ngôn ngữ hiện tại vào `TranslationServer` C++.
   * **Tầng 2 — Văn bản dài (`.bbcode`):** Đặt tại `lore/items/*.bbcode` và `lore/quests/*.bbcode`. **Không nạp lúc Boot**, chỉ đọc file vài KB lên `RichTextLabel` khi người chơi bấm xem truyền thuyết vật phẩm/nhiệm vụ và giải phóng ngay khi đóng bảng.
