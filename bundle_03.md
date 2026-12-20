# AI Bundle Part 3/5
> File: `bundle_03.md` | Next: https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/bundle_04.md
> Generated: 2026-12-20 15:50:41 UTC | Engine: Godot 4.8-stable (official)
> Integrity: Verify the final line `END_OF_PART` below before proceeding.

---
## FILE: `res://tools/ai_bundler_export.gd` [CHUNK 2/2]
- lines: 1103 | bytes: 40367 | sha256: `7c70aea23cbc`

````gdscript
				if epath.begins_with("res://") and not FileAccess.file_exists(epath):
					_add_error(res_path, "Broken ExtResource path: %s" % epath)
		elif t.begins_with("[node "):
			_commit_scene_node(nodes, current_node)
			var mn: RegExMatch = rx_name.search(t)
			var mt: RegExMatch = rx_type.search(t)
			var mp: RegExMatch = rx_parent.search(t)
			var node_name: String = mn.get_string(1) if mn != null else "?"
			var node_type: String = mt.get_string(1) if mt != null else "Instance"
			var parent_attr: String = mp.get_string(1) if mp != null else ""
			var full_path: String = "." if parent_attr == "" else (node_name if parent_attr == "." else parent_attr + "/" + node_name)
			current_node = {
				"path": full_path,
				"type": node_type,
				"unique": false,
				"visible": true,
				"process_mode": -1,
				"update_mode": -1,
				"script": "",
			}
		elif t.begins_with("[connection "):
			_commit_scene_node(nodes, current_node)
			current_node = {}
			var mc: RegExMatch = rx_conn.search(t)
			if mc != null:
				connections.append("`%s.%s` -> `%s.%s()`" % [mc.get_string(2), mc.get_string(1), mc.get_string(3), mc.get_string(4)])
		elif t.begins_with("["):
			_commit_scene_node(nodes, current_node)
			current_node = {}
		elif not current_node.is_empty():
			if t == "unique_name_in_owner = true":
				current_node["unique"] = true
			elif t == "visible = false":
				current_node["visible"] = false
			elif t.begins_with("script ="):
				var ms: RegExMatch = rx_script.search(t)
				if ms != null:
					var sid: String = ms.get_string(1)
					current_node["script"] = str(ext_resources.get(sid, sid))
			else:
				var mpm: RegExMatch = rx_pm.search(t)
				if mpm != null:
					current_node["process_mode"] = int(mpm.get_string(1))
				var mum: RegExMatch = rx_um.search(t)
				if mum != null:
					current_node["update_mode"] = int(mum.get_string(1))

	_commit_scene_node(nodes, current_node)

	for n in nodes:
		var flags: Array[String] = []
		var npath: String = str(n["path"])
		if bool(n["unique"]):
			flags.append("%unique")
		if not bool(n["visible"]):
			flags.append("hidden")
		var pm: int = int(n["process_mode"])
		if pm >= 0:
			var pm_label: String = str(PROCESS_MODE_NAMES.get(pm, str(pm)))
			flags.append("process=%s(%d)" % [pm_label, pm])
			if pm == 4:
				_add_warn(res_path, "Node '%s' has process_mode=DISABLED(4) (hidden=%s). Confirm intentional." % [npath, str(not bool(n["visible"]))])
		var um: int = int(n["update_mode"])
		if um >= 0:
			var um_label: String = str(UPDATE_MODE_NAMES.get(um, str(um)))
			flags.append("rt_update=%s(%d)" % [um_label, um])
			if um == 4:
				_add_warn(res_path, "SubViewport '%s' uses render_target_update_mode=ALWAYS(4). Consider WHEN_VISIBLE(2)." % npath)
		var sc: String = str(n["script"])
		if not sc.is_empty():
			flags.append("script=%s" % sc)

		var flag_suffix: String = (" — " + ", ".join(flags)) if not flags.is_empty() else ""
		_scene_index_lines.append("- `%s` (%s)%s" % [npath, str(n["type"]), flag_suffix])

	if not connections.is_empty():
		_scene_index_lines.append("- **Connections:** " + "; ".join(connections))
	_scene_index_lines.append("")


func _commit_scene_node(nodes: Array[Dictionary], current_node: Dictionary) -> void:
	if not current_node.is_empty():
		nodes.append(current_node)


func _audit_gdscript(res_path: String, rel_path: String, text: String) -> void:
	var lines: PackedStringArray = text.split("\n", true)
	var max_lines_warn: int = int(_cfg.get("max_script_lines_warn", 500))
	if lines.size() > max_lines_warn:
		_add_warn(res_path, "Large script (%d lines > %d). Consider splitting responsibilities." % [lines.size(), max_lines_warn])

	var rx_class := RegEx.new()
	var rx_triple := RegEx.new()
	var rx_deep_node := RegEx.new()
	var rx_res_ref := RegEx.new()

	rx_class.compile("^\\s*class_name\\s+([A-Za-z_][A-Za-z0-9_]*)")
	rx_triple.compile("^\\s*\"\"\"")
	rx_deep_node.compile("\\bget_node(?:_or_null)?\\s*\\(\\s*[\"']([^\"']+)[\"']\\s*\\)|\\$(?:\"([^\"]+)\"|'([^']+)'|([A-Za-z0-9_/]+))")
	rx_res_ref.compile("res://[A-Za-z0-9_./\\-]+")

	var is_self: bool = (rel_path == "tools/ai_bundle_exporter.gd")
	var deep_path_hits: int = 0

	for i in range(lines.size()):
		var line: String = lines[i]
		var trimmed: String = line.strip_edges()

		var mc: RegExMatch = rx_class.search(line)
		if mc != null:
			var cname: String = mc.get_string(1)
			if _class_name_map.has(cname):
				_add_error(res_path, "Duplicate class_name '%s' (also in %s)." % [cname, str(_class_name_map[cname])])
			else:
				_class_name_map[cname] = res_path

		if is_self or trimmed.begins_with("#"):
			continue

		if rx_triple.search(line) != null:
			_add_warn(res_path, "Line %d: Standalone triple-quote block (Godot 4.8 warns on string-literal comments; use '#')." % (i + 1))
		if line.contains("auto_font_size") or line.contains("min_font_size") or line.contains("max_font_size"):
			_add_error(res_path, "Line %d: Beta-1 font property name! Use resize_font_to_fit / minimum_font_size / maximum_font_size." % (i + 1))
		if line.contains("OS.alert("):
			_add_warn(res_path, "Line %d: OS.alert() blocks on Android in Godot 4.8. Use toast.tscn / popup.tscn." % (i + 1))
		if line.contains(".set_script("):
			_add_warn(res_path, "Line %d: Runtime set_script() discouraged in v2.0. Attach scripts directly in .tscn." % (i + 1))

		for mn in rx_deep_node.search_all(line):
			var found_path: String = ""
			for g in range(1, 5):
				var gv: String = mn.get_string(g)
				if not gv.is_empty():
					found_path = gv
					break
			if found_path.contains("/") and not found_path.begins_with("%"):
				deep_path_hits += 1
				if deep_path_hits <= 3:
					_add_warn(res_path, "Line %d: Hardcoded deep NodePath '%s'. Prefer %%UniqueName or @export Node." % [i + 1, found_path])

		for mr in rx_res_ref.search_all(line):
			var rpath: String = mr.get_string(0).trim_suffix(".").trim_suffix(",")
			if rpath.begins_with("res://__generated__/"):
				continue
			if not FileAccess.file_exists(rpath) and not DirAccess.dir_exists_absolute(rpath):
				_add_warn(res_path, "Line %d: Referenced path not found on disk: %s" % [i + 1, rpath])

	if deep_path_hits > 3:
		_add_warn(res_path, "...and %d more hardcoded deep NodePath(s)." % (deep_path_hits - 3))


func _audit_secrets(res_path: String, text: String) -> void:
	if res_path == "res://tools/ai_bundle_exporter.gd":
		return
	# Split prefixes so this file never triggers its own scanner.
	var patterns: Array[String] = [
		"gh" + "p_[A-Za-z0-9]{20,}",
		"github_" + "pat_[A-Za-z0-9_]{20,}",
		"AIza" + "Sy[A-Za-z0-9_\\-]{20,}",
		"sk" + "-[A-Za-z0-9_\\-]{20,}",
		"AK" + "IA[0-9A-Z]{16}",
		"-----BEGIN [A-Z ]*PRIVATE " + "KEY-----",
	]
	var compiled: Array[RegEx] = []
	for p in patterns:
		var rx := RegEx.new()
		if rx.compile(p) == OK:
			compiled.append(rx)

	var lines: PackedStringArray = text.split("\n", true)
	for i in range(lines.size()):
		for rx in compiled:
			if rx.search(lines[i]) != null:
				_add_error(res_path, "Line %d: Possible secret/token detected (value redacted)." % (i + 1))


func _build_audit_markdown(project_meta: Dictionary, source_count: int) -> String:
	var out: Array[String] = []
	out.append("# Static Project Audit Report (Auto-Generated)")
	out.append("")
	out.append("- **Project:** `%s`" % str(project_meta.get("name", "(unnamed)")))
	out.append("- **Source files scanned:** %d" % source_count)
	out.append("- **Rendering method:** `%s` (mobile: `%s`)" % [
		str(project_meta.get("rendering_method", "(default)")),
		str(project_meta.get("rendering_method_mobile", "(default)")),
	])
	out.append("- **Features:** `%s`" % str(project_meta.get("features", "(unset)")))
	out.append("- **Main scene:** `%s`" % str(project_meta.get("main_scene", "(unset)")))
	out.append("- **3D Physics engine:** `%s`" % str(project_meta.get("physics_engine_3d", "(default)")))
	out.append("- **Errors:** %d | **Warnings:** %d" % [_audit_errors.size(), _audit_warns.size()])
	out.append("")
	out.append("## Errors")
	if _audit_errors.is_empty():
		out.append("- None.")
	else:
		for e in _audit_errors:
			out.append("- [ERROR] %s" % e)
	out.append("")
	out.append("## Warnings")
	if _audit_warns.is_empty():
		out.append("- None.")
	else:
		for w in _audit_warns:
			out.append("- [WARN] %s" % w)
	if not _audit_info.is_empty():
		out.append("")
		out.append("## Info")
		for info_line in _audit_info:
			out.append("- [INFO] %s" % info_line)
	return "\n".join(out) + "\n"


func _build_scene_index_markdown() -> String:
	var out: Array[String] = []
	out.append("# Verified Scene Tree Index (Auto-Generated from `.tscn`)")
	out.append("")
	out.append("> Source of truth for exact NodePaths, `%UniqueName`, `process_mode`, `render_target_update_mode`, scripts, and signal connections.")
	out.append("")
	if _scene_index_lines.is_empty():
		out.append("_No `.tscn` files found._")
	else:
		out.append_array(_scene_index_lines)
	return "\n".join(out)


# ---------------- Byte-Safe Packer ----------------

func _compute_worst_case_part_overhead(base_raw_url: String, max_part_bytes: int, generated_at: String, engine_ver: String) -> int:
	var dummy_header: String = (
		"# AI Bundle Part 9999/9999\n"
		+ "> File: `bundle_9999.md` | Next: %s/bundle_9999.md\n"
		+ "> Generated: %s | Engine: Godot %s\n"
		+ "> Integrity: Verify the final line `END_OF_PART` below before proceeding.\n\n"
	) % [base_raw_url, generated_at, engine_ver]
	var dummy_footer: String = (
		"<!-- END_OF_PART: bundle_9999.md | PART: 9999/9999 | BYTES: %d/%d | ENTRIES: 999 | NEXT: bundle_9999.md -->\n"
	) % [max_part_bytes, max_part_bytes]
	return dummy_header.to_utf8_buffer().size() + dummy_footer.to_utf8_buffer().size() + 64


func _format_entry_wrapper_parts(entry: Dictionary, chunk_idx: int, chunk_total: int) -> Dictionary:
	var chunk_label: String = ""
	if chunk_total > 1:
		chunk_label = " [CHUNK %d/%d]" % [chunk_idx, chunk_total]
	var header: String = (
		"---\n"
		+ "## FILE: `%s`%s\n"
		+ "- lines: %d | bytes: %d | sha256: `%s`\n\n"
		+ "%s%s\n"
	) % [
		str(entry["res_path"]),
		chunk_label,
		int(entry["lines"]),
		int(entry["bytes"]),
		str(entry["sha12"]),
		str(entry["fence"]),
		str(entry["lang"]),
	]
	var footer: String = "\n%s\n\n" % str(entry["fence"])
	return {"header": header, "footer": footer}


func _pack_entries(all_entries: Array[Dictionary], content_budget: int, min_chunk_payload: int) -> Array[Dictionary]:
	var parts: Array[Dictionary] = []
	var curr_body: String = ""
	var curr_bytes: int = 0
	var curr_items: Array[Dictionary] = []

	for entry in all_entries:
		var whole_wrap: Dictionary = _format_entry_wrapper_parts(entry, 1, 1)
		var whole_text: String = str(whole_wrap["header"]) + str(entry["text"]) + str(whole_wrap["footer"])
		var whole_bytes: int = whole_text.to_utf8_buffer().size()

		# Case 1: Fits whole in current part
		if curr_bytes + whole_bytes <= content_budget:
			curr_body += whole_text
			curr_bytes += whole_bytes
			curr_items.append({
				"rel_path": entry["rel_path"],
				"chunk_idx": 1,
				"chunk_total": 1,
				"lines": entry["lines"],
				"bytes": entry["bytes"],
				"sha12": entry["sha12"],
			})
			continue

		# Case 2: Fits whole in a fresh part (avoid unnecessary splitting)
		if whole_bytes <= content_budget:
			if not curr_items.is_empty():
				parts.append({"body": curr_body, "items": curr_items.duplicate()})
				curr_body = ""
				curr_bytes = 0
				curr_items.clear()
			curr_body += whole_text
			curr_bytes += whole_bytes
			curr_items.append({
				"rel_path": entry["rel_path"],
				"chunk_idx": 1,
				"chunk_total": 1,
				"lines": entry["lines"],
				"bytes": entry["bytes"],
				"sha12": entry["sha12"],
			})
			continue

		# Case 3: Must split into chunks using worst-case [CHUNK 999/999] wrapper size
		var worst_wrap: Dictionary = _format_entry_wrapper_parts(entry, 999, 999)
		var wrap_bytes: int = str(worst_wrap["header"]).to_utf8_buffer().size() + str(worst_wrap["footer"]).to_utf8_buffer().size()

		var chunks: Array[String] = []
		var remaining_text: String = str(entry["text"])
		var available: int = content_budget - curr_bytes - wrap_bytes

		if available < min_chunk_payload and not curr_items.is_empty():
			parts.append({"body": curr_body, "items": curr_items.duplicate()})
			curr_body = ""
			curr_bytes = 0
			curr_items.clear()
			available = content_budget - wrap_bytes

		var full_chunk_cap: int = content_budget - wrap_bytes
		if full_chunk_cap < 512:
			push_error("[AIBundle] File wrapper too large for part budget: %s" % str(entry["rel_path"]))
			continue

		var first_cap: int = mini(full_chunk_cap, maxi(available, 0))
		if first_cap >= min_chunk_payload and first_cap < full_chunk_cap:
			var split_res: Dictionary = _take_prefix_by_bytes(remaining_text, first_cap)
			chunks.append(str(split_res["head"]))
			remaining_text = str(split_res["tail"])

		while not remaining_text.is_empty():
			var res2: Dictionary = _take_prefix_by_bytes(remaining_text, full_chunk_cap)
			chunks.append(str(res2["head"]))
			remaining_text = str(res2["tail"])

		var chunk_total: int = chunks.size()
		for ci in range(chunk_total):
			var c_text: String = chunks[ci]
			var wrap: Dictionary = _format_entry_wrapper_parts(entry, ci + 1, chunk_total)
			var block: String = str(wrap["header"]) + c_text + str(wrap["footer"])
			var block_bytes: int = block.to_utf8_buffer().size()

			if curr_bytes + block_bytes > content_budget and not curr_items.is_empty():
				parts.append({"body": curr_body, "items": curr_items.duplicate()})
				curr_body = ""
				curr_bytes = 0
				curr_items.clear()

			curr_body += block
			curr_bytes += block_bytes
			curr_items.append({
				"rel_path": entry["rel_path"],
				"chunk_idx": ci + 1,
				"chunk_total": chunk_total,
				"lines": entry["lines"],
				"bytes": entry["bytes"],
				"sha12": entry["sha12"],
			})

	if not curr_items.is_empty():
		parts.append({"body": curr_body, "items": curr_items.duplicate()})

	return parts


func _take_prefix_by_bytes(text: String, max_bytes: int) -> Dictionary:
	var total_bytes: int = text.to_utf8_buffer().size()
	if total_bytes <= max_bytes:
		return {"head": text, "tail": ""}

	var lines: PackedStringArray = text.split("\n", true)
	var head_lines: PackedStringArray = []
	var used_bytes: int = 0
	var idx: int = 0

	while idx < lines.size():
		var line: String = lines[idx]
		var sep_bytes: int = 1 if not head_lines.is_empty() else 0
		var line_bytes: int = line.to_utf8_buffer().size()

		if used_bytes + sep_bytes + line_bytes <= max_bytes:
			head_lines.append(line)
			used_bytes += sep_bytes + line_bytes
			idx += 1
		else:
			if head_lines.is_empty():
				# Single huge line exceeds max_bytes -> split safely by UTF-8 char boundary
				var piece: Dictionary = _split_single_line_utf8(line, max_bytes)
				var tail_arr: PackedStringArray = [str(piece["tail"])]
				for j in range(idx + 1, lines.size()):
					tail_arr.append(lines[j])
				return {"head": str(piece["head"]), "tail": "\n".join(tail_arr)}
			break

	var remain_lines: PackedStringArray = []
	for j in range(idx, lines.size()):
		remain_lines.append(lines[j])
	return {"head": "\n".join(head_lines), "tail": "\n".join(remain_lines)}


func _split_single_line_utf8(line: String, max_bytes: int) -> Dictionary:
	var buf: String = ""
	var used: int = 0
	var cut_idx: int = 0
	for i in range(line.length()):
		var ch: String = line.substr(i, 1)
		var cb: int = ch.to_utf8_buffer().size()
		if used + cb > max_bytes and not buf.is_empty():
			break
		buf += ch
		used += cb
		cut_idx = i + 1
	return {"head": buf, "tail": line.substr(cut_idx)}


# ---------------- Output Helpers ----------------

func _prepare_output_dir(output_dir: String) -> bool:
	var abs_dir: String = ProjectSettings.globalize_path(output_dir)
	var err: Error = DirAccess.make_dir_recursive_absolute(abs_dir)
	if err != OK:
		push_error("[AIBundle] Failed to create output dir %s (err=%d)" % [abs_dir, err])
		return false

	# Safely remove only previously generated bundle files & manifest
	var dir: DirAccess = DirAccess.open(output_dir)
	if dir == null:
		return false
	dir.include_navigational = false
	dir.include_hidden = false
	if dir.list_dir_begin() != OK:
		return false
	while true:
		var fname: String = dir.get_next()
		if fname == "":
			break
		if dir.current_is_dir():
			continue
		if (fname.begins_with("bundle_") and fname.ends_with(".md")) or fname == "00_MANIFEST.md":
			DirAccess.remove_absolute(ProjectSettings.globalize_path(output_dir.path_join(fname)))
	dir.list_dir_end()
	return true


func _build_manifest_markdown(
	total_files: int,
	total_parts: int,
	max_part_bytes: int,
	base_raw_url: String,
	generated_at: String,
	engine_ver: String,
	project_meta: Dictionary,
	part_file_names: Array[String],
	records: Array[Dictionary]
) -> String:
	var out: Array[String] = []
	out.append("# 00_MANIFEST — AI Context Bundle")
	out.append("")
	out.append("- **Project:** `%s` | **Engine:** Godot %s" % [str(project_meta.get("name", "(unnamed)")), engine_ver])
	out.append("- **Generated:** %s" % generated_at)
	out.append("- **Renderer:** `%s` | **Main scene:** `%s`" % [
		str(project_meta.get("rendering_method", "(default)")),
		str(project_meta.get("main_scene", "(unset)")),
	])
	out.append("- **Total entries:** %d (incl. 2 generated) | **Parts:** %d | **Hard cap:** %d bytes/part" % [
		total_files, total_parts, max_part_bytes,
	])
	out.append("- **Audit:** %d ERROR(s) | %d WARN(s)" % [_audit_errors.size(), _audit_warns.size()])
	out.append("")
	out.append("## Reading Protocol")
	out.append("1. Read **1 Batch per turn** by pasting the raw URLs below directly into chat.")
	out.append("2. After EVERY URL, verify its last line `<!-- END_OF_PART: bundle_XX.md | ... -->`. If missing, stop and report truncation.")
	out.append("3. If an entry has `[CHUNK k/N]`, wait until all chunks `1..N` are read before editing that file.")
	out.append("4. Treat `__generated__/scene_index.md` as the **exact NodePath source of truth** (never assume paths from prose docs).")
	out.append("5. Confirm total entries read = **%d** before implementing." % total_files)
	out.append("")
	out.append("## Copy-Paste Batch URLs")
	var batch_size: int = maxi(1, int(_cfg.get("urls_per_batch", 3)))
	var batch_num: int = 1
	for i in range(0, part_file_names.size(), batch_size):
		out.append("### Batch %d" % batch_num)
		var end_idx: int = mini(i + batch_size, part_file_names.size())
		for j in range(i, end_idx):
			out.append("%s/%s" % [base_raw_url, part_file_names[j]])
		out.append("")
		batch_num += 1

	out.append("## File Inventory")
	out.append("| Part | Path | Chunk | Lines | Bytes | SHA-256 (12) |")
	out.append("| :--- | :--- | :---: | ---: | ---: | :--- |")
	for r in records:
		var chunk_str: String = "%d/%d" % [int(r["chunk_idx"]), int(r["chunk_total"])]
		out.append("| `%s` | `%s` | %s | %d | %d | `%s` |" % [
			str(r["part"]), str(r["rel_path"]), chunk_str, int(r["lines"]), int(r["bytes"]), str(r["sha12"]),
		])

	out.append("")
	out.append("<!-- END_OF_MANIFEST | FILES: %d | PARTS: %d | MAX_BYTES: %d | ERRORS: %d | WARNS: %d -->" % [
		total_files, total_parts, max_part_bytes, _audit_errors.size(), _audit_warns.size(),
	])
	return "\n".join(out) + "\n"


func _print_audit_summary() -> void:
	if not _audit_errors.is_empty():
		print("--- AUDIT ERRORS (%d) ---" % _audit_errors.size())
		for e in _audit_errors:
			push_error("[Audit] " + e)
	if not _audit_warns.is_empty():
		print("--- AUDIT WARNINGS (%d) ---" % _audit_warns.size())
		for w in _audit_warns:
			push_warning("[Audit] " + w)

````

---
## FILE: `res://tools/project_bootstrap.gd` [CHUNK 1/3]
- lines: 717 | bytes: 38167 | sha256: `8b450f638b15`

````gdscript
@tool
extends EditorScript

const PROJECT_NAME := "AOI-Studio"
const ARCH_VERSION := "2.0"

const TARGET_RENDERER := "gl_compatibility"
const GITHUB_RAW_BASE_URL := "https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main"
const OUTPUT_DIR := "res://ai_export"
const MAX_PART_BYTES := 28000
const OVERWRITE_EXISTING := false
const GENERATE_STARTER_DATA := true
const AUTO_RUN_EXPORTER := true

const RENDERER_LABEL_MAP := {
	"gl_compatibility": "GL Compatibility",
	"mobile": "Mobile",
	"forward_plus": "Forward Plus",
}

const FOLDERS: Array[String] = [
	"res://docs",
	"res://data/schemas",
	"res://data/tokens",
	"res://assets/icons",
	"res://src/core",
	"res://src/commands",
	"res://src/input",
	"res://src/theme",
	"res://src/ui",
	"res://src/viewport",
	"res://scenes/main",
	"res://scenes/viewport",
	"res://scenes/ui",
	"res://scenes/ui/properties",
	"res://tests",
	"res://tools",
	"res://ai_export",
]

const GITKEEP_DIRS: Array[String] = [
	"res://assets/icons",
	"res://src/core",
	"res://src/commands",
	"res://src/input",
	"res://src/theme",
	"res://src/ui",
	"res://src/viewport",
	"res://scenes/main",
	"res://scenes/viewport",
	"res://scenes/ui",
	"res://scenes/ui/properties",
	"res://tests",
]

var _created: int = 0
var _skipped: int = 0
var _overwritten: int = 0


func _run() -> void:
	_created = 0
	_skipped = 0
	_overwritten = 0

	if not RENDERER_LABEL_MAP.has(TARGET_RENDERER):
		push_error("[Bootstrap] Invalid TARGET_RENDERER '%s'. Use: gl_compatibility | mobile | forward_plus" % TARGET_RENDERER)
		return

	var generated_at: String = Time.get_datetime_string_from_system(true, true) + " UTC"
	var renderer_label: String = str(RENDERER_LABEL_MAP[TARGET_RENDERER])
	var engine_ver: String = str(Engine.get_version_info().get("string", "4.8-stable"))

	print("================================================================")
	print("[Bootstrap v%s] '%s' | Godot %s | renderer=%s" % [ARCH_VERSION, PROJECT_NAME, engine_ver, TARGET_RENDERER])

	for dir_path in FOLDERS:
		var err: Error = DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(dir_path))
		if err != OK:
			push_error("[Bootstrap] Failed creating dir %s (err=%d)" % [dir_path, err])
			return

	for keep_dir in GITKEEP_DIRS:
		_write_if_allowed(keep_dir.path_join(".gitkeep"), "")

	# Canonical Blueprint Documentation (00..08)
	_write_if_allowed("res://docs/00_PROJECT_CHARTER.md", _doc_00_charter(generated_at, engine_ver, renderer_label))
	_write_if_allowed("res://docs/01_SYSTEM_ARCHITECTURE.md", _doc_01_architecture())
	_write_if_allowed("res://docs/02_SCENE_BLUEPRINTS.md", _doc_02_scene_blueprints())
	_write_if_allowed("res://docs/03_DATA_AND_TOKENS.md", _doc_03_data_and_tokens())
	_write_if_allowed("res://docs/04_GODOT_48_STANDARDS.md", _doc_04_godot48_standards())
	_write_if_allowed("res://docs/05_MOBILE_TOUCH_AND_INPUT.md", _doc_05_mobile_input())
	_write_if_allowed("res://docs/06_RISK_REGISTER.md", _doc_06_risk_register(renderer_label))
	_write_if_allowed("res://docs/07_ROADMAP_MILESTONES.md", _doc_07_roadmap())
	_write_if_allowed("res://docs/08_AI_WORKFLOW_GUIDE.md", _doc_08_ai_workflow())

	# Tool Config & .gitignore
	var cfg_dict := {
		"base_raw_url": GITHUB_RAW_BASE_URL.trim_suffix("/"),
		"output_dir": OUTPUT_DIR,
		"max_part_bytes": MAX_PART_BYTES,
		"max_manifest_bytes": 20000,
		"urls_per_batch": 3,
		"expected_renderer": TARGET_RENDERER,
		"expected_autoloads": ["EventBus", "StateStore", "CommandBus", "PersistenceService"],
		"max_script_lines_warn": 500,
		"include_self": false,
		"strict_fail_on_error": false,
	}
	_write_if_allowed("res://tools/ai_bundle_config.json", JSON.stringify(cfg_dict, "\t") + "\n")
	_write_if_allowed("res://.gitignore", _build_gitignore())

	# Starter Contracts (Schema + Design Tokens)
	if GENERATE_STARTER_DATA:
		_write_if_allowed("res://data/schemas/database.sql", _build_starter_sql())
		_write_if_allowed("res://data/tokens/design_tokens.json", _build_starter_tokens())

	print("[Bootstrap] Done -> created: %d | overwritten: %d | skipped: %d" % [_created, _overwritten, _skipped])
	print("[Bootstrap] Align Project Settings (M0):")
	print("  - Renderer (desktop + mobile): %s (%s)" % [TARGET_RENDERER, renderer_label])
	print("  - Physics 3D: Jolt Physics (5.6.0 in Godot 4.8)")
	print("  - GUI Focus Strategy: Balloon (4.8 default)")
	print("  - Ignore Joypad on Unfocused Application: true (4.8 default)")
	print("  - Main Scene (M2): res://scenes/main/workspace.tscn")
	print("  - Autoload order (M1): EventBus, StateStore, CommandBus, PersistenceService")

	if AUTO_RUN_EXPORTER:
		var exporter_path := "res://tools/ai_bundle_exporter.gd"
		if FileAccess.file_exists(exporter_path):
			print("[Bootstrap] Invoking %s ..." % exporter_path)
			var res: Resource = ResourceLoader.load(exporter_path, "", ResourceLoader.CACHE_MODE_IGNORE)
			if res is GDScript:
				var exporter: Object = (res as GDScript).new()
				if exporter != null and exporter.has_method("_run"):
					exporter.call("_run")
				else:
					push_warning("[Bootstrap] Exporter script missing _run().")
			else:
				push_warning("[Bootstrap] Exporter could not load as GDScript.")
		else:
			print("[Bootstrap] Save res://tools/ai_bundle_exporter.gd and run it to build %s/." % OUTPUT_DIR)

	EditorInterface.get_resource_filesystem().scan()
	print("================================================================")


func _write_if_allowed(res_path: String, content: String) -> void:
	var exists: bool = FileAccess.file_exists(res_path)
	if exists and not OVERWRITE_EXISTING:
		_skipped += 1
		print("  [SKIP] %s" % res_path)
		return
	var f: FileAccess = FileAccess.open(res_path, FileAccess.WRITE)
	if f == null:
		push_error("[Bootstrap] Write error on %s (err=%d)" % [res_path, FileAccess.get_open_error()])
		return
	f.store_string(content)
	f.close()
	if exists:
		_overwritten += 1
		print("  [UPDATE] %s" % res_path)
	else:
		_created += 1
		print("  [CREATE] %s (%d bytes)" % [res_path, content.to_utf8_buffer().size()])


# ---------------- Canonical Blueprint Docs (00..08) ----------------

func _doc_00_charter(generated_at: String, engine_ver: String, renderer_label: String) -> String:
	var lines: Array[String] = [
		"# 00 — Project Charter: %s (v%s)" % [PROJECT_NAME, ARCH_VERSION],
		"",
		"- **Generated:** %s" % generated_at,
		"- **Engine:** `Godot %s` (stable, released Dec 10, 2026)" % engine_ver,
		"- **Product:** Mobile-first & desktop-capable 3D Studio Editor (Blender-inspired dark ergonomics)",
		"- **Status:** Clean-room v2.0 canonical architecture (supersedes legacy `Godot4.8.md` & `_bundle/`)",
		"",
		"## 1. Core Architectural Goals",
		"- Single Source of Truth across `project.godot`, `docs/00..08`, `data/`, and live `.tscn` trees.",
		"- Unidirectional state/command/event core with full Undo/Redo coalescing.",
		"- Zero runtime hacks: scripts attached directly in `.tscn`, zero `set_script()` wiring, zero deep NodePaths.",
		"- First-class touch + desktop parity (Android Safe Area, multi-touch GestureArbitrator, keyboard shortcuts).",
		"- Zero-dependency startup: runs cleanly with atomic JSON persistence fallback when `godot-sqlite` is absent.",
		"- Vector-only icon policy (`res://assets/icons/*.svg` via `IconRegistry`) — zero emoji glyphs in UI.",
		"",
		"## 2. Locked Technical Decisions",
		"| Area | Locked Value | Notes |",
		"| :--- | :--- | :--- |",
		"| Renderer (desktop & mobile) | `%s` (`%s`) | Flip both `project.godot` and `ai_bundle_config.json` together if upgrading to `mobile` (Vulkan/Metal) |" % [TARGET_RENDERER, renderer_label],
		"| 3D Physics | `Jolt Physics` (5.6.0 in Godot 4.8) | Use non-allocating space state queries for picking/gizmos |",
````

<!-- END_OF_PART: bundle_03.md | PART: 3/5 | BYTES: 27852/28000 | ENTRIES: 2 | NEXT: bundle_04.md -->
