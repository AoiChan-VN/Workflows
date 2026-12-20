# AI Context Bundle — `bundle_09.md` (Part 9/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Tools/Tests
- Next part: `NONE`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_09.md | ... -->`.

## Files in this part
- `res://tools/ai_bundler.gd`
- `res://tools/bundle_for_ai_cli.gd`
- `res://tools/bundle_for_ai_editor.gd`

---

### `res://tools/ai_bundler.gd` [lines 1-856 of 856 | sha256: 57ec1ecf1f2d]
````gdscript
class_name AiBundleBuilder
extends RefCounted

# Cong cu gom tai lieu du an Godot (.gd, .tscn, .tres, .json, .sql, .md, ...) thanh nhieu part nho
# toi uu cho AI doc qua GitHub Raw ma khong bi cat cut dung luong hay bo sot file.

const DEFAULT_HEADER_RESERVE_BYTES: int = 1200
const DEFAULT_HEADER_RESERVE_LINES: int = 24
const DEFAULT_FOOTER_RESERVE_BYTES: int = 220
const DEFAULT_FOOTER_RESERVE_LINES: int = 4


class Config extends RefCounted:
	var source_root: String = "res://"
	var output_dir: String = "res://ai_bundles"
	var github_raw_base_url: String = "https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/"
	var max_kb_per_part: int = 64
	var max_lines_per_part: int = 1800
	var max_urls_per_batch: int = 3
	var max_single_source_mb: float = 4.0
	var pretty_print_minified_json: bool = true
	var write_json_manifest: bool = true
	var clean_old_bundles: bool = true
	var create_gdignore: bool = true
	var included_extensions: Array[String] = [
		"godot",
		"sql",
		"json",
		"md",
		"cfg",
		"gd",
		"gdshader",
		"tscn",
		"tres",
		"txt",
		"csv",
		"yaml",
		"yml",
		"toml",
	]
	var excluded_dirs: Array[String] = [
		".godot",
		".git",
		".import",
		".vscode",
		".idea",
		"exports",
		"export",
		"build",
		"dist",
		"android",
		"ios",
		"ai_bundles",
	]
	var excluded_file_names: Array[String] = []


static func build(cfg: Config) -> Dictionary:
	var errors: Array[String] = []
	var warnings: Array[String] = []

	var root_norm: String = _normalize_dir_path(cfg.source_root)
	var out_norm: String = _normalize_dir_path(cfg.output_dir)
	var max_bytes: int = maxi(8192, cfg.max_kb_per_part * 1024)
	var max_lines: int = maxi(200, cfg.max_lines_per_part)
	var batch_size: int = maxi(1, cfg.max_urls_per_batch)
	var max_source_bytes: int = int(maxf(0.25, cfg.max_single_source_mb) * 1024.0 * 1024.0)
	var base_url: String = cfg.github_raw_base_url.strip_edges()
	if not base_url.is_empty() and not base_url.ends_with("/"):
		base_url += "/"

	var out_global: String = ProjectSettings.globalize_path(out_norm)
	var mk_err: Error = DirAccess.make_dir_recursive_absolute(out_global)
	if mk_err != OK:
		errors.append("Khong tao duoc thu muc xuat %s: %s" % [out_norm, error_string(mk_err)])
		return _make_result(false, 0, 0, 0, 0, "", "", warnings, errors)

	if cfg.clean_old_bundles:
		_clean_output_dir(out_global)

	if cfg.create_gdignore:
		var gi_path: String = out_norm.path_join(".gdignore")
		var gi_file: FileAccess = FileAccess.open(gi_path, FileAccess.WRITE)
		if gi_file != null:
			gi_file.store_string("")
			gi_file = null

	var collected_paths: Array[String] = []
	var skipped_binary: Array[Dictionary] = []
	var skipped_large: Array[Dictionary] = []
	_scan_directory(root_norm, out_norm, cfg, max_source_bytes, collected_paths, skipped_binary, skipped_large)

	collected_paths.sort_custom(func(a: String, b: String) -> bool:
		var pa: int = _get_priority_tier(a)
		var pb: int = _get_priority_tier(b)
		if pa != pb:
			return pa < pb
		return a.to_lower() < b.to_lower()
	)

	var file_records: Array[Dictionary] = []
	var chunks: Array[Dictionary] = []
	var total_source_bytes: int = 0

	var max_chunk_payload_bytes: int = max_bytes - DEFAULT_HEADER_RESERVE_BYTES - DEFAULT_FOOTER_RESERVE_BYTES
	var max_chunk_payload_lines: int = max_lines - DEFAULT_HEADER_RESERVE_LINES - DEFAULT_FOOTER_RESERVE_LINES
	if max_chunk_payload_bytes < 4096:
		max_chunk_payload_bytes = 4096
	if max_chunk_payload_lines < 80:
		max_chunk_payload_lines = 80

	for f_path: String in collected_paths:
		var raw_text: String = _read_text_file(f_path)
		if raw_text.is_empty() and _get_file_size(f_path) > 0:
			warnings.append("Khong doc duoc text UTF-8 (bo qua): %s" % f_path)
			continue

		var content: String = raw_text.replace("\r\n", "\n").replace("\r", "\n")
		var was_formatted: bool = false
		if cfg.pretty_print_minified_json and f_path.get_extension().to_lower() == "json":
			var formatted: String = _try_pretty_json_if_minified(content)
			if not formatted.is_empty():
				content = formatted
				was_formatted = true

		if not content.ends_with("\n") and not content.is_empty():
			content += "\n"

		var sha_full: String = content.sha256_text()
		var sha_short: String = sha_full.substr(0, 12)
		var content_bytes: int = _utf8_byte_size(content)
		var content_lines: int = _count_lines(content)
		total_source_bytes += content_bytes

		var file_chunks: Array[Dictionary] = _split_file_into_chunks(
			f_path,
			content,
			sha_short,
			was_formatted,
			max_chunk_payload_bytes,
			max_chunk_payload_lines
		)

		var rec: Dictionary = {
			"path": f_path,
			"rel_path": _rel_path(f_path),
			"tier": _get_priority_tier(f_path),
			"tier_label": _get_tier_label(_get_priority_tier(f_path)),
			"bytes": content_bytes,
			"lines": content_lines,
			"sha256": sha_short,
			"formatted_json": was_formatted,
			"chunk_count": file_chunks.size(),
			"parts": [],
		}
		file_records.append(rec)
		for ch: Dictionary in file_chunks:
			ch["file_index"] = file_records.size() - 1
			chunks.append(ch)

	# Gom chunks vao tung part, kiem tra ca byte budget lan line budget (tinh ca TOC trong header).
	var packed_parts: Array[Dictionary] = []
	var cur_chunks: Array[Dictionary] = []
	var cur_body_bytes: int = 0
	var cur_body_lines: int = 0
	var cur_toc_bytes: int = 0
	var cur_toc_lines: int = 0

	for ch: Dictionary in chunks:
		var block_text: String = str(ch["markdown"])
		var block_bytes: int = _utf8_byte_size(block_text)
		var block_lines: int = _count_lines(block_text)
		var toc_entry: String = _format_toc_line(ch)
		var toc_bytes: int = _utf8_byte_size(toc_entry)
		var toc_lines: int = 1

		var projected_bytes: int = DEFAULT_HEADER_RESERVE_BYTES + DEFAULT_FOOTER_RESERVE_BYTES + cur_toc_bytes + toc_bytes + cur_body_bytes + block_bytes
		var projected_lines: int = DEFAULT_HEADER_RESERVE_LINES + DEFAULT_FOOTER_RESERVE_LINES + cur_toc_lines + toc_lines + cur_body_lines + block_lines

		if not cur_chunks.is_empty() and (projected_bytes > max_bytes or projected_lines > max_lines):
			packed_parts.append({"chunks": cur_chunks})
			cur_chunks = []
			cur_body_bytes = 0
			cur_body_lines = 0
			cur_toc_bytes = 0
			cur_toc_lines = 0

		cur_chunks.append(ch)
		cur_body_bytes += block_bytes
		cur_body_lines += block_lines
		cur_toc_bytes += toc_bytes
		cur_toc_lines += toc_lines

	if not cur_chunks.is_empty():
		packed_parts.append({"chunks": cur_chunks})

	var total_parts: int = packed_parts.size()
	var part_width: int = maxi(2, str(total_parts).length())
	var timestamp_utc: String = Time.get_datetime_string_from_system(true, true) + "Z"
	var manifest_parts: Array[Dictionary] = []
	var total_output_bytes: int = 0
	var total_output_lines: int = 0

	for i: int in range(total_parts):
		var part_num: int = i + 1
		var part_name: String = "bundle_%s.md" % str(part_num).pad_zeros(part_width)
		var next_name: String = "bundle_%s.md" % str(part_num + 1).pad_zeros(part_width) if part_num < total_parts else "NONE"
		var part_path: String = out_norm.path_join(part_name)
		var part_chunks: Array = packed_parts[i]["chunks"] as Array

		var toc_lines_arr: PackedStringArray = []
		var body_parts: PackedStringArray = []
		var tier_set: Array[String] = []
		var unique_files: Array[String] = []

		for raw_ch: Variant in part_chunks:
			var ch: Dictionary = raw_ch as Dictionary
			var rel_p: String = _rel_path(str(ch["path"]))
			var t_label: String = _get_tier_label(_get_priority_tier(str(ch["path"])))
			if not tier_set.has(t_label):
				tier_set.append(t_label)
			if not unique_files.has(rel_p):
				unique_files.append(rel_p)
			toc_lines_arr.append(_format_toc_line(ch).strip_edges())
			body_parts.append(str(ch["markdown"]))

			var f_idx: int = int(ch["file_index"])
			var rec_parts: Array = file_records[f_idx]["parts"] as Array
			if not rec_parts.has(part_name):
				rec_parts.append(part_name)

		var header_text: String = _build_part_header(
			part_name,
			part_num,
			total_parts,
			timestamp_utc,
			", ".join(tier_set),
			toc_lines_arr,
			next_name,
			base_url
		)
		var footer_text: String = "\n<!-- END_OF_PART: %s | PART: %d/%d | ENTRIES: %d | NEXT: %s -->\n" % [
			part_name,
			part_num,
			total_parts,
			part_chunks.size(),
			next_name,
		]
		var full_part_text: String = header_text + "\n" + "\n".join(body_parts) + footer_text
		var part_bytes: int = _utf8_byte_size(full_part_text)
		var part_lines: int = _count_lines(full_part_text)
		var part_sha: String = full_part_text.sha256_text().substr(0, 12)

		if part_bytes > max_bytes:
			warnings.append("%s vuot max_kb (%d > %d bytes). Hay giam max_kb_per_part hoac tang reserve." % [part_name, part_bytes, max_bytes])
		if part_lines > max_lines:
			warnings.append("%s vuot max_lines (%d > %d dong)." % [part_name, part_lines, max_lines])

		var w_err: Error = _write_text_atomic(part_path, full_part_text)
		if w_err != OK:
			errors.append("Loi ghi %s: %s" % [part_path, error_string(w_err)])
			return _make_result(false, file_records.size(), total_parts, total_output_bytes, total_output_lines, "", "", warnings, errors)

		total_output_bytes += part_bytes
		total_output_lines += part_lines
		manifest_parts.append({
			"file_name": part_name,
			"path": part_path,
			"raw_url": (base_url + part_name) if not base_url.is_empty() else part_name,
			"part_index": part_num,
			"total_parts": total_parts,
			"bytes": part_bytes,
			"kb": snappedf(float(part_bytes) / 1024.0, 0.1),
			"lines": part_lines,
			"entry_count": part_chunks.size(),
			"unique_files": unique_files,
			"categories": tier_set,
			"sha256": part_sha,
			"next_part": next_name,
		})

	var manifest_md_path: String = out_norm.path_join("00_MANIFEST.md")
	var manifest_md: String = _build_manifest_markdown(
		timestamp_utc,
		cfg,
		base_url,
		max_bytes,
		max_lines,
		batch_size,
		total_source_bytes,
		total_output_bytes,
		file_records,
		manifest_parts,
		skipped_binary,
		skipped_large,
		warnings
	)
	var md_err: Error = _write_text_atomic(manifest_md_path, manifest_md)
	if md_err != OK:
		errors.append("Loi ghi %s: %s" % [manifest_md_path, error_string(md_err)])
		return _make_result(false, file_records.size(), total_parts, total_output_bytes, total_output_lines, "", "", warnings, errors)

	var manifest_json_path: String = ""
	if cfg.write_json_manifest:
		manifest_json_path = out_norm.path_join("00_MANIFEST.json")
		var manifest_dict: Dictionary = {
			"format_version": 1,
			"generated_at_utc": timestamp_utc,
			"config": {
				"source_root": root_norm,
				"output_dir": out_norm,
				"github_raw_base_url": base_url,
				"max_bytes_per_part": max_bytes,
				"max_lines_per_part": max_lines,
				"max_urls_per_batch": batch_size,
			},
			"totals": {
				"included_files": file_records.size(),
				"total_parts": total_parts,
				"source_bytes": total_source_bytes,
				"bundle_bytes": total_output_bytes,
				"bundle_lines": total_output_lines,
				"skipped_binary_count": skipped_binary.size(),
				"skipped_large_count": skipped_large.size(),
			},
			"parts": manifest_parts,
			"files": file_records,
			"skipped_binary": skipped_binary,
			"skipped_large": skipped_large,
		}
		var j_err: Error = _write_text_atomic(manifest_json_path, JSON.stringify(manifest_dict, "\t"))
		if j_err != OK:
			warnings.append("Loi ghi %s: %s" % [manifest_json_path, error_string(j_err)])
			manifest_json_path = ""

	return _make_result(
		true,
		file_records.size(),
		total_parts,
		total_output_bytes,
		total_output_lines,
		manifest_md_path,
		manifest_json_path,
		warnings,
		errors
	)


static func _scan_directory(
	dir_path: String,
	out_norm: String,
	cfg: Config,
	max_source_bytes: int,
	collected_paths: Array[String],
	skipped_binary: Array[Dictionary],
	skipped_large: Array[Dictionary]
) -> void:
	var dir: DirAccess = DirAccess.open(dir_path)
	if dir == null:
		return
	dir.list_dir_begin()
	var entry: String = dir.get_next()
	while not entry.is_empty():
		if entry == "." or entry == "..":
			entry = dir.get_next()
			continue
		var full_path: String = dir_path.path_join(entry)
		var norm_full: String = _normalize_dir_path(full_path)
		if dir.current_is_dir():
			if _is_excluded_dir(entry, norm_full, out_norm, cfg.excluded_dirs):
				entry = dir.get_next()
				continue
			_scan_directory(norm_full, out_norm, cfg, max_source_bytes, collected_paths, skipped_binary, skipped_large)
		else:
			if entry == ".gdignore" or cfg.excluded_file_names.has(entry):
				entry = dir.get_next()
				continue
			var ext: String = entry.get_extension().to_lower()
			var f_size: int = _get_file_size(full_path)
			if cfg.included_extensions.has(ext):
				if f_size > max_source_bytes:
					skipped_large.append({"path": _rel_path(full_path), "bytes": f_size})
				else:
					collected_paths.append(full_path)
			else:
				if ext not in ["import", "uid", "tmp", "bak"]:
					skipped_binary.append({"path": _rel_path(full_path), "bytes": f_size})
		entry = dir.get_next()
	dir.list_dir_end()


static func _split_file_into_chunks(
	f_path: String,
	content: String,
	sha_short: String,
	was_formatted: bool,
	max_payload_bytes: int,
	max_payload_lines: int
) -> Array[Dictionary]:
	var lang: String = _language_for_extension(f_path.get_extension().to_lower())
	var fence: String = _safe_markdown_fence(content)
	var raw_lines: PackedStringArray = content.split("\n")
	if raw_lines.size() > 0 and raw_lines[raw_lines.size() - 1].is_empty():
		raw_lines.remove_at(raw_lines.size() - 1)

	# Chuan bi danh sach dong, tu cat an toan UTF-8 neu mot dong don vuot tran bytes.
	var safe_lines: Array[String] = []
	var hard_line_limit: int = maxi(1024, max_payload_bytes - 400)
	for ln: String in raw_lines:
		if _utf8_byte_size(ln) > hard_line_limit:
			var pieces: Array[String] = _split_long_line_utf8(ln, hard_line_limit)
			for p: String in pieces:
				safe_lines.append(p)
		else:
			safe_lines.append(ln)

	var total_lines: int = safe_lines.size()
	var groups: Array[Dictionary] = []

	if total_lines == 0:
		groups.append({"start_line": 0, "end_line": 0, "text": ""})
	else:
		var idx: int = 0
		var chunk_overhead_bytes: int = 260 + _utf8_byte_size(f_path)
		var chunk_overhead_lines: int = 5
		while idx < total_lines:
			var start_idx: int = idx
			var buf: PackedStringArray = []
			var bytes_acc: int = chunk_overhead_bytes
			while idx < total_lines:
				var line_str: String = safe_lines[idx]
				var line_bytes: int = _utf8_byte_size(line_str) + 1
				var lines_acc: int = buf.size() + chunk_overhead_lines
				if not buf.is_empty() and (bytes_acc + line_bytes > max_payload_bytes or lines_acc + 1 > max_payload_lines):
					break
				buf.append(line_str)
				bytes_acc += line_bytes
				idx += 1
			groups.append({
				"start_line": start_idx + 1,
				"end_line": idx,
				"text": "\n".join(buf) + "\n",
			})

	var results: Array[Dictionary] = []
	var total_chunks: int = groups.size()
	for ci: int in range(total_chunks):
		var g: Dictionary = groups[ci]
		var s_line: int = int(g["start_line"])
		var e_line: int = int(g["end_line"])
		var body: String = str(g["text"])
		var tags: PackedStringArray = []
		if total_chunks > 1:
			tags.append("CHUNK %d/%d" % [ci + 1, total_chunks])
		if total_lines == 0:
			tags.append("empty file")
		else:
			tags.append("lines %d-%d of %d" % [s_line, e_line, total_lines])
		tags.append("sha256: %s" % sha_short)
		if was_formatted:
			tags.append("pretty-printed JSON")

		var md: String = "### `%s` [%s]\n%s%s\n%s%s\n" % [
			f_path,
			" | ".join(tags),
			fence,
			lang,
			body,
			fence,
		]
		results.append({
			"path": f_path,
			"chunk_index": ci + 1,
			"chunk_total": total_chunks,
			"start_line": s_line,
			"end_line": e_line,
			"total_lines": total_lines,
			"sha256": sha_short,
			"markdown": md,
		})
	return results


static func _build_part_header(
	part_name: String,
	part_num: int,
	total_parts: int,
	timestamp_utc: String,
	categories: String,
	toc_lines: PackedStringArray,
	next_name: String,
	base_url: String
) -> String:
	var next_ref: String = next_name
	if next_name != "NONE" and not base_url.is_empty():
		next_ref = base_url + next_name
	var lines: PackedStringArray = [
		"# AI Context Bundle — `%s` (Part %d/%d)" % [part_name, part_num, total_parts],
		"- Generated (UTC): `%s`" % timestamp_utc,
		"- Categories: %s" % categories,
		"- Next part: `%s`" % next_ref,
		"- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: %s | ... -->`." % part_name,
		"",
		"## Files in this part",
	]
	for t: String in toc_lines:
		lines.append(t)
	lines.append("")
	lines.append("---")
	return "\n".join(lines) + "\n"


static func _build_manifest_markdown(
	timestamp_utc: String,
	cfg: Config,
	base_url: String,
	max_bytes: int,
	max_lines: int,
	batch_size: int,
	total_source_bytes: int,
	total_output_bytes: int,
	file_records: Array[Dictionary],
	manifest_parts: Array[Dictionary],
	skipped_binary: Array[Dictionary],
	skipped_large: Array[Dictionary],
	warnings: Array[String]
) -> String:
	var out: PackedStringArray = []
	out.append("# 00_MANIFEST — AI Production Bundle Index")
	out.append("")
	out.append("- Generated (UTC): `%s`" % timestamp_utc)
	out.append("- Source root: `%s`" % cfg.source_root)
	out.append("- Total included files: **%d**" % file_records.size())
	out.append("- Total bundle parts: **%d**" % manifest_parts.size())
	out.append("- Total source size: **%.1f KB** (%d bytes)" % [float(total_source_bytes) / 1024.0, total_source_bytes])
	out.append("- Total bundle size: **%.1f KB** (%d bytes)" % [float(total_output_bytes) / 1024.0, total_output_bytes])
	out.append("- Safe caps per part: **%d KB** (%d bytes) | **%d lines**" % [max_bytes / 1024, max_bytes, max_lines])
	out.append("- Recommended URLs per AI turn: **%d**" % batch_size)
	out.append("")

	out.append("## Huong dan cho AI (chong bo sot)")
	out.append("1. Doc theo tung lo (`Batch 1`, `Batch 2`, ...) de khong vuot gioi han token/link.")
	out.append("2. Sau moi link raw, **bat buoc kiem tra** dong cuoi cung `<!-- END_OF_PART: bundle_XX.md | ... -->`. Neu KHONG thay, bao ngay link bi cat cut.")
	out.append("3. Neu mot file co nhan `[CHUNK k/N]`, chi ket luan ve file do khi da doc du tu `CHUNK 1` den `CHUNK N`.")
	out.append("4. Khi hoan tat, doi chieu tong so file da doc = **%d**." % file_records.size())
	out.append("")

	out.append("## Danh sach Parts & GitHub Raw URLs")
	out.append("| Part | Categories | Size (KB) | Lines | Entries | SHA-256 | URL |")
	out.append("| :--- | :--- | ---: | ---: | ---: | :--- | :--- |")
	for p: Dictionary in manifest_parts:
		var cats: String = ", ".join(p["categories"] as Array)
		out.append("| `%s` | %s | %.1f | %d | %d | `%s` | %s |" % [
			str(p["file_name"]),
			cats,
			float(p["kb"]),
			int(p["lines"]),
			int(p["entry_count"]),
			str(p["sha256"]),
			str(p["raw_url"]),
		])
	out.append("")

	out.append("## Lo doc khuyen nghi (%d link/luot)" % batch_size)
	var batch_idx: int = 1
	var cursor: int = 0
	while cursor < manifest_parts.size():
		var end_idx: int = mini(cursor + batch_size, manifest_parts.size())
		out.append("### Batch %d (Parts %d–%d)" % [batch_idx, cursor + 1, end_idx])
		for bi: int in range(cursor, end_idx):
			out.append("- %s" % str(manifest_parts[bi]["raw_url"]))
		out.append("")
		cursor = end_idx
		batch_idx += 1

	out.append("## Bang doi chieu tat ca file nguon (%d files)" % file_records.size())
	out.append("| File | Tier | Size (B) | Lines | Chunks | SHA-256 | Parts |")
	out.append("| :--- | :--- | ---: | ---: | ---: | :--- | :--- |")
	for rec: Dictionary in file_records:
		var parts_joined: String = ", ".join(rec["parts"] as Array)
		out.append("| `%s` | %s | %d | %d | %d | `%s` | %s |" % [
			str(rec["rel_path"]),
			str(rec["tier_label"]),
			int(rec["bytes"]),
			int(rec["lines"]),
			int(rec["chunk_count"]),
			str(rec["sha256"]),
			parts_joined,
		])
	out.append("")

	out.append("## Cay thu muc file da gom")
	out.append("```text")
	for rec: Dictionary in file_records:
		out.append(str(rec["rel_path"]))
	out.append("```")
	out.append("")

	if not skipped_large.is_empty():
		out.append("## File text qua lon bi bo qua (> %.2f MB)" % cfg.max_single_source_mb)
		for item: Dictionary in skipped_large:
			out.append("- `%s` (%.1f KB)" % [str(item["path"]), float(int(item["bytes"])) / 1024.0])
		out.append("")

	if not skipped_binary.is_empty():
		out.append("## File binary / asset khong nhung noi dung (%d files)" % skipped_binary.size())
		var show_cap: int = mini(skipped_binary.size(), 120)
		for si: int in range(show_cap):
			var item: Dictionary = skipped_binary[si]
			out.append("- `%s` (%.1f KB)" % [str(item["path"]), float(int(item["bytes"])) / 1024.0])
		if skipped_binary.size() > show_cap:
			out.append("- ... va %d file khac (xem `00_MANIFEST.json`)." % (skipped_binary.size() - show_cap))
		out.append("")

	if not warnings.is_empty():
		out.append("## Warnings khi dong goi")
		for w: String in warnings:
			out.append("- %s" % w)
		out.append("")

	if not base_url.is_empty():
		out.append("## Mau prompt dan cho AI")
		out.append("```text")
		out.append("Hay doc %s00_MANIFEST.md truoc, sau do doc lan luot tung Batch URL raw va xac nhan END_OF_PART cua moi file truoc khi bat dau code." % base_url)
		out.append("```")
		out.append("")

	out.append("<!-- END_OF_MANIFEST | FILES: %d | PARTS: %d -->" % [file_records.size(), manifest_parts.size()])
	return "\n".join(out) + "\n"


static func _format_toc_line(ch: Dictionary) -> String:
	var c_total: int = int(ch["chunk_total"])
	var c_idx: int = int(ch["chunk_index"])
	var suffix: String = " (chunk %d/%d, L%d-%d)" % [c_idx, c_total, int(ch["start_line"]), int(ch["end_line"])] if c_total > 1 else ""
	return "- `%s`%s\n" % [str(ch["path"]), suffix]


static func _try_pretty_json_if_minified(content: String) -> String:
	var has_long_line: bool = false
	for ln: String in content.split("\n"):
		if ln.length() > 500:
			has_long_line = true
			break
	if not has_long_line:
		return ""
	var parser: JSON = JSON.new()
	if parser.parse(content) != OK:
		return ""
	return JSON.stringify(parser.data, "\t")


static func _split_long_line_utf8(line: String, max_bytes: int) -> Array[String]:
	var out: Array[String] = []
	var raw: PackedByteArray = line.to_utf8_buffer()
	var total: int = raw.size()
	var offset: int = 0
	while offset < total:
		if offset + max_bytes >= total:
			out.append(raw.slice(offset, total).get_string_from_utf8())
			break
		var cut: int = offset + max_bytes
		while cut > offset and (raw[cut] & 0xC0) == 0x80:
			cut -= 1
		if cut == offset:
			cut = offset + 1
			while cut < total and (raw[cut] & 0xC0) == 0x80:
				cut += 1
		out.append(raw.slice(offset, cut).get_string_from_utf8())
		offset = cut
	return out


static func _safe_markdown_fence(content: String) -> String:
	var max_run: int = 0
	var cur_run: int = 0
	for i: int in range(content.length()):
		if content.unicode_at(i) == 96:
			cur_run += 1
			if cur_run > max_run:
				max_run = cur_run
		else:
			cur_run = 0
	var fence_len: int = maxi(3, max_run + 1)
	return "`".repeat(fence_len)


static func _language_for_extension(ext: String) -> String:
	match ext:
		"gd":
			return "gdscript"
		"tscn", "tres", "cfg", "godot", "toml":
			return "ini"
		"json":
			return "json"
		"sql":
			return "sql"
		"md":
			return "markdown"
		"gdshader":
			return "glsl"
		"yaml", "yml":
			return "yaml"
		"csv":
			return "csv"
		_:
			return "text"


static func _get_priority_tier(f_path: String) -> int:
	var rel: String = _rel_path(f_path).to_lower()
	var ext: String = f_path.get_extension().to_lower()
	if rel == "project.godot" or rel == "export_presets.cfg" or ext in ["md", "sql", "json"]:
		return 0
	if rel.begins_with("src/core/") or rel.begins_with("src/commands/"):
		return 1
	if ext in ["gd", "gdshader"] and not rel.begins_with("tools/") and not rel.begins_with("tests/"):
		return 2
	if ext in ["tscn", "tres"]:
		return 3
	if rel.begins_with("tools/") or rel.begins_with("tests/"):
		return 4
	return 5


static func _get_tier_label(tier: int) -> String:
	match tier:
		0:
			return "Config/Specs/Data"
		1:
			return "Core/Commands"
		2:
			return "Scripts/Shaders"
		3:
			return "Scenes/Resources"
		4:
			return "Tools/Tests"
		_:
			return "Other"


static func _is_excluded_dir(entry_name: String, norm_full: String, out_norm: String, excluded_dirs: Array[String]) -> bool:
	if norm_full == out_norm:
		return true
	var rel: String = _rel_path(norm_full)
	for ex: String in excluded_dirs:
		var clean_ex: String = ex.strip_edges().trim_prefix("/").trim_suffix("/")
		if clean_ex.is_empty():
			continue
		if entry_name == clean_ex or rel == clean_ex or rel.begins_with(clean_ex + "/"):
			return true
	return false


static func _clean_output_dir(out_global: String) -> void:
	var dir: DirAccess = DirAccess.open(out_global)
	if dir == null:
		return
	dir.list_dir_begin()
	var entry: String = dir.get_next()
	while not entry.is_empty():
		if not dir.current_is_dir():
			var is_bundle_file: bool = entry.begins_with("bundle_") and entry.ends_with(".md")
			var is_manifest: bool = entry == "00_MANIFEST.md" or entry == "00_MANIFEST.json"
			if is_bundle_file or is_manifest:
				DirAccess.remove_absolute(out_global.path_join(entry))
		entry = dir.get_next()
	dir.list_dir_end()


static func _normalize_dir_path(path: String) -> String:
	var clean: String = path.strip_edges().replace("\\", "/")
	if clean == "res://" or clean == "user://":
		return clean
	while clean.ends_with("/"):
		clean = clean.substr(0, clean.length() - 1)
	return clean


static func _rel_path(path: String) -> String:
	return path.trim_prefix("res://").trim_prefix("user://")


static func _read_text_file(path: String) -> String:
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return ""
	var text: String = file.get_as_text()
	file = null
	return text


static func _get_file_size(path: String) -> int:
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return 0
	var length: int = int(file.get_length())
	file = null
	return length


static func _write_text_atomic(path: String, text: String) -> Error:
	var tmp_path: String = path + ".tmp"
	var file: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
	if file == null:
		return FileAccess.get_open_error()
	file.store_string(text)
	file.flush()
	var w_err: Error = file.get_error()
	file = null
	if w_err != OK:
		return w_err
	var dst_global: String = ProjectSettings.globalize_path(path)
	var tmp_global: String = ProjectSettings.globalize_path(tmp_path)
	if FileAccess.file_exists(path):
		var rm_err: Error = DirAccess.remove_absolute(dst_global)
		if rm_err != OK:
			return rm_err
	return DirAccess.rename_absolute(tmp_global, dst_global)


static func _utf8_byte_size(text: String) -> int:
	return text.to_utf8_buffer().size()


static func _count_lines(text: String) -> int:
	if text.is_empty():
		return 0
	var count: int = text.count("\n")
	if not text.ends_with("\n"):
		count += 1
	return count


static func _make_result(
	ok: bool,
	total_files: int,
	total_parts: int,
	total_bytes: int,
	total_lines: int,
	manifest_md_path: String,
	manifest_json_path: String,
	warnings: Array[String],
	errors: Array[String]
) -> Dictionary:
	return {
		"ok": ok,
		"total_files": total_files,
		"total_parts": total_parts,
		"total_bytes": total_bytes,
		"total_lines": total_lines,
		"manifest_md_path": manifest_md_path,
		"manifest_json_path": manifest_json_path,
		"warnings": warnings,
		"errors": errors,
	}
````

### `res://tools/bundle_for_ai_cli.gd` [empty file | sha256: e3b0c44298fc]
```gdscript
```

### `res://tools/bundle_for_ai_editor.gd` [lines 1-40 of 40 | sha256: 52527a9b8729]
```gdscript
@tool
extends EditorScript

# Mo file nay trong Godot Script Editor roi bam File -> Run (Ctrl+Shift+X).

const GITHUB_RAW_BASE_URL: String = "https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/"
const OUTPUT_DIR: String = "res://ai_bundles"
const MAX_KB_PER_PART: int = 64
const MAX_LINES_PER_PART: int = 1800
const MAX_URLS_PER_BATCH: int = 3


func _run() -> void:
	var cfg: AiBundleBuilder.Config = AiBundleBuilder.Config.new()
	cfg.source_root = "res://"
	cfg.output_dir = OUTPUT_DIR
	cfg.github_raw_base_url = GITHUB_RAW_BASE_URL
	cfg.max_kb_per_part = MAX_KB_PER_PART
	cfg.max_lines_per_part = MAX_LINES_PER_PART
	cfg.max_urls_per_batch = MAX_URLS_PER_BATCH

	var res: Dictionary = AiBundleBuilder.build(cfg)
	if not bool(res.get("ok", false)):
		push_error("AI Bundle FAILED: %s" % str(res.get("errors", [])))
		return

	print("========================================")
	print("AI Bundle COMPLETE!")
	print("- Included files : %d" % int(res.get("total_files", 0)))
	print("- Total parts    : %d" % int(res.get("total_parts", 0)))
	print("- Bundle size    : %.1f KB (%d lines)" % [
		float(int(res.get("total_bytes", 0))) / 1024.0,
		int(res.get("total_lines", 0)),
	])
	print("- Manifest MD    : %s" % str(res.get("manifest_md_path", "")))
	print("- Manifest JSON  : %s" % str(res.get("manifest_json_path", "")))
	var warns: Array = res.get("warnings", []) as Array
	for w: Variant in warns:
		push_warning("AI Bundle Warning: %s" % str(w))
	print("========================================")
```

<!-- END_OF_PART: bundle_09.md | PART: 9/9 | ENTRIES: 3 | NEXT: NONE -->
