extends SceneTree

const ERR_OK: int = 0
const ERR_NO_BOUNDARY: int = 2

var _failures: int = 0


func _init() -> void:
	_run_tests()
	var orphan_count: int = int(Performance.get_monitor(Performance.OBJECT_ORPHAN_NODE_COUNT))
	_assert_true(orphan_count == 0, "Expected 0 orphan nodes, got %d" % orphan_count)

	if _failures > 0:
		printerr("SMOKE TEST FAILED with %d failure(s)." % _failures)
		quit(1)
	else:
		print("SMOKE TEST PASSED (RigUvCore + meshoptimizer + Eigen + libigl LSCM/SLIM/cotmatrix).")
		quit(0)


func _assert_true(condition: bool, message: String) -> void:
	if not condition:
		_failures += 1
		printerr("ASSERT FAILED: ", message)


func _check_uv_array(uvs: PackedVector2Array, expected_count: int, label: String) -> bool:
	if uvs.size() != expected_count:
		_assert_true(false, "%s: expected %d UVs, got %d" % [label, expected_count, uvs.size()])
		return false

	var min_u: float = INF
	var min_v: float = INF
	var max_u: float = -INF
	var max_v: float = -INF
	for uv: Vector2 in uvs:
		if not is_finite(uv.x) or not is_finite(uv.y):
			_assert_true(false, "%s: non-finite UV detected: %s" % [label, str(uv)])
			return false
		min_u = minf(min_u, uv.x)
		min_v = minf(min_v, uv.y)
		max_u = maxf(max_u, uv.x)
		max_v = maxf(max_v, uv.y)

	var in_bounds: bool = (min_u >= -1e-5 and min_v >= -1e-5 and max_u <= 1.00001 and max_v <= 1.00001)
	_assert_true(in_bounds, "%s: UVs out of [0,1] bounds: (%f,%f)-(%f,%f)" % [label, min_u, min_v, max_u, max_v])
	var has_area: bool = (max_u - min_u) > 0.01 and (max_v - min_v) > 0.01
	_assert_true(has_area, "%s: collapsed UV extent" % label)
	return in_bounds and has_area


func _has_no_uv_flips(indices: PackedInt32Array, uvs: PackedVector2Array, label: String) -> void:
	var pos_count: int = 0
	var neg_count: int = 0
	var tri_count: int = indices.size() / 3
	for t: int in range(tri_count):
		var a: Vector2 = uvs[indices[t * 3 + 0]]
		var b: Vector2 = uvs[indices[t * 3 + 1]]
		var c: Vector2 = uvs[indices[t * 3 + 2]]
		var signed_double_area: float = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)
		if signed_double_area > 1e-8:
			pos_count += 1
		elif signed_double_area < -1e-8:
			neg_count += 1

	_assert_true(pos_count + neg_count == tri_count, "%s: degenerate UV triangle found" % label)
	_assert_true(pos_count == 0 or neg_count == 0, "%s: UV flips detected (pos=%d neg=%d)" % [label, pos_count, neg_count])


func _build_open_grid_with_duplicate() -> Dictionary:
	# 3x3 curved patch (9 unique verts, 8 triangles) plus 1 duplicate vertex at index 9 using -0.0f.
	var positions: PackedVector3Array = PackedVector3Array()
	for iy: int in range(3):
		for ix: int in range(3):
			var fx: float = float(ix)
			var fy: float = float(iy)
			var fz: float = 0.2 * sin(fx * 1.1) + 0.15 * cos(fy * 1.3)
			positions.append(Vector3(fx, fy, fz))
	# Duplicate corner 0 with negative zero coordinate to test bitwise -0.0f normalization.
	var dup_corner: Vector3 = positions[0]
	dup_corner.x = -0.0
	positions.append(dup_corner)

	var indices: PackedInt32Array = PackedInt32Array([
		9, 1, 4,
		0, 4, 3,
		1, 2, 5,
		1, 5, 4,
		3, 4, 7,
		3, 7, 6,
		4, 5, 8,
		4, 8, 7,
	])

	var out: Dictionary = {
		"positions": positions,
		"indices": indices,
	}
	return out


func _build_closed_tetrahedron() -> Dictionary:
	var positions: PackedVector3Array = PackedVector3Array([
		Vector3(0.0, 0.0, 0.0),
		Vector3(1.0, 0.0, 0.0),
		Vector3(0.5, 1.0, 0.0),
		Vector3(0.5, 0.4, 1.0),
	])
	var indices: PackedInt32Array = PackedInt32Array([
		0, 2, 1,
		0, 1, 3,
		1, 2, 3,
		2, 0, 3,
	])
	var out: Dictionary = {
		"positions": positions,
		"indices": indices,
	}
	return out


func _run_tests() -> void:
	_assert_true(ClassDB.class_exists(&"RigUvCore"), "GDExtension class RigUvCore not registered!")
	if not ClassDB.class_exists(&"RigUvCore"):
		return

	var core: RefCounted = ClassDB.instantiate(&"RigUvCore") as RefCounted
	_assert_true(core != null, "Failed to instantiate RigUvCore")
	if core == null:
		return

	# 1. Basic metadata check.
	var info: Dictionary = core.call("get_info") as Dictionary
	_assert_true(String(info.get("module", "")) == "rig_uv_core", "Unexpected module name")
	_assert_true(bool(info.get("eigen_mpl2_only", false)), "eigen_mpl2_only must be true")

	# 2. Weld test (10 input verts with -0.0 duplicate -> 9 unique verts).
	var grid: Dictionary = _build_open_grid_with_duplicate()
	var weld_res: Dictionary = core.call(
		"weld_topology",
		grid["positions"] as PackedVector3Array,
		grid["indices"] as PackedInt32Array
	) as Dictionary
	_assert_true(int(weld_res.get("error", -1)) == ERR_OK, "weld_topology failed: %s" % str(weld_res.get("message", "")))

	var w_pos: PackedVector3Array = weld_res.get("positions", PackedVector3Array()) as PackedVector3Array
	var w_idx: PackedInt32Array = weld_res.get("indices", PackedInt32Array()) as PackedInt32Array
	var w_remap: PackedInt32Array = weld_res.get("remap", PackedInt32Array()) as PackedInt32Array
	_assert_true(w_pos.size() == 9, "Expected 9 welded vertices, got %d" % w_pos.size())
	_assert_true(w_idx.size() == 24, "Expected 24 welded indices, got %d" % w_idx.size())
	_assert_true(w_remap.size() == 10, "Expected 10 remap entries, got %d" % w_remap.size())
	_assert_true(w_remap[0] == w_remap[9], "Duplicate -0.0 corner did not weld to corner 0!")

	# 3. LSCM unwrap test.
	var lscm_res: Dictionary = core.call("unwrap_island_lscm", w_pos, w_idx) as Dictionary
	_assert_true(int(lscm_res.get("error", -1)) == ERR_OK, "LSCM failed: %s" % str(lscm_res.get("message", "")))
	var lscm_uvs: PackedVector2Array = lscm_res.get("uvs", PackedVector2Array()) as PackedVector2Array
	if _check_uv_array(lscm_uvs, 9, "LSCM"):
		_has_no_uv_flips(w_idx, lscm_uvs, "LSCM")

	# 4. Harmonic -> SLIM unwrap test.
	var slim_res: Dictionary = core.call("unwrap_island_slim", w_pos, w_idx, 10) as Dictionary
	_assert_true(int(slim_res.get("error", -1)) == ERR_OK, "SLIM failed: %s" % str(slim_res.get("message", "")))
	var slim_energy: float = float(slim_res.get("energy", -1.0))
	_assert_true(is_finite(slim_energy) and slim_energy > 0.0, "SLIM energy invalid: %f" % slim_energy)
	var slim_uvs: PackedVector2Array = slim_res.get("uvs", PackedVector2Array()) as PackedVector2Array
	if _check_uv_array(slim_uvs, 9, "SLIM"):
		_has_no_uv_flips(w_idx, slim_uvs, "SLIM")

	# 5. Cotangent Laplacian check (verifies Eigen sparse + libigl cotmatrix link).
	var nnz: int = int(core.call("compute_cotangent_laplacian_nnz", w_pos, w_idx))
	_assert_true(nnz > 9, "Expected cotmatrix nnz > 9, got %d" % nnz)

	# 6. Closed-mesh rejection check (must fail cleanly with ERR_NO_BOUNDARY, never crash or NaN).
	var tet: Dictionary = _build_closed_tetrahedron()
	var tet_res: Dictionary = core.call(
		"unwrap_island_lscm",
		tet["positions"] as PackedVector3Array,
		tet["indices"] as PackedInt32Array
	) as Dictionary
	_assert_true(
		int(tet_res.get("error", -1)) == ERR_NO_BOUNDARY,
		"Closed mesh should fail with ERR_NO_BOUNDARY (%d), got %d" % [ERR_NO_BOUNDARY, int(tet_res.get("error", -1))]
	)

	core = null
