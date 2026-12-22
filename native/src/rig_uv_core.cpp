#include "rig_uv_core.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include <Eigen/Dense>
#include <Eigen/Sparse>

#include <igl/MappingEnergyType.h>
#include <igl/boundary_loop.h>
#include <igl/cotmatrix.h>
#include <igl/harmonic.h>
#include <igl/lscm.h>
#include <igl/map_vertices_to_circle.h>
#include <igl/slim.h>

#include <meshoptimizer.h>

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace {

constexpr int kErrOk = 0;
constexpr int kErrInvalidInput = 1;
constexpr int kErrNoBoundary = 2;
constexpr int kErrUnreferencedVerts = 3;
constexpr int kErrSolverFailed = 4;
constexpr int kErrNonFiniteOutput = 5;

struct Float3 {
	float x;
	float y;
	float z;
};

godot::Dictionary make_error_dict(int p_code, const char *p_message) {
	godot::Dictionary out;
	out["error"] = p_code;
	out["message"] = godot::String(p_message);
	out["uvs"] = godot::PackedVector2Array();
	return out;
}

bool validate_and_build_vf(
		const godot::PackedVector3Array &p_positions,
		const godot::PackedInt32Array &p_indices,
		Eigen::MatrixXd &r_v,
		Eigen::MatrixXi &r_f,
		int &r_err,
		const char *&r_msg) {
	const int64_t v_count = p_positions.size();
	const int64_t i_count = p_indices.size();

	if (v_count < 3 || i_count < 3 || (i_count % 3) != 0) {
		r_err = kErrInvalidInput;
		r_msg = "Mesh requires at least 3 vertices and index count divisible by 3.";
		return false;
	}
	if (v_count > static_cast<int64_t>(std::numeric_limits<int>::max())) {
		r_err = kErrInvalidInput;
		r_msg = "Vertex count exceeds 32-bit signed integer limit.";
		return false;
	}

	const int64_t f_count = i_count / 3;
	const godot::Vector3 *pos_ptr = p_positions.ptr();
	const int32_t *idx_ptr = p_indices.ptr();

	r_v.resize(static_cast<Eigen::Index>(v_count), 3);
	for (int64_t i = 0; i < v_count; ++i) {
		const godot::Vector3 &p = pos_ptr[i];
		if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
			r_err = kErrInvalidInput;
			r_msg = "Input vertex positions contain non-finite values.";
			return false;
		}
		r_v(static_cast<Eigen::Index>(i), 0) = static_cast<double>(p.x);
		r_v(static_cast<Eigen::Index>(i), 1) = static_cast<double>(p.y);
		r_v(static_cast<Eigen::Index>(i), 2) = static_cast<double>(p.z);
	}

	std::vector<uint8_t> used(static_cast<size_t>(v_count), 0);
	r_f.resize(static_cast<Eigen::Index>(f_count), 3);

	for (int64_t f = 0; f < f_count; ++f) {
		const int32_t a = idx_ptr[f * 3 + 0];
		const int32_t b = idx_ptr[f * 3 + 1];
		const int32_t c = idx_ptr[f * 3 + 2];
		if (a < 0 || b < 0 || c < 0 || a >= v_count || b >= v_count || c >= v_count) {
			r_err = kErrInvalidInput;
			r_msg = "Triangle index out of bounds.";
			return false;
		}
		if (a == b || b == c || c == a) {
			r_err = kErrInvalidInput;
			r_msg = "Input mesh contains degenerate triangle with duplicate indices.";
			return false;
		}
		r_f(static_cast<Eigen::Index>(f), 0) = static_cast<int>(a);
		r_f(static_cast<Eigen::Index>(f), 1) = static_cast<int>(b);
		r_f(static_cast<Eigen::Index>(f), 2) = static_cast<int>(c);
		used[static_cast<size_t>(a)] = 1;
		used[static_cast<size_t>(b)] = 1;
		used[static_cast<size_t>(c)] = 1;
	}

	for (int64_t i = 0; i < v_count; ++i) {
		if (used[static_cast<size_t>(i)] == 0) {
			r_err = kErrUnreferencedVerts;
			r_msg = "Input mesh has unreferenced vertices; weld or compact first.";
			return false;
		}
	}

	r_err = kErrOk;
	r_msg = "";
	return true;
}

bool pack_normalized_uvs(const Eigen::MatrixXd &p_uv, godot::PackedVector2Array &r_out) {
	if (p_uv.rows() <= 0 || p_uv.cols() != 2) {
		return false;
	}

	double min_u = std::numeric_limits<double>::infinity();
	double min_v = std::numeric_limits<double>::infinity();
	double max_u = -std::numeric_limits<double>::infinity();
	double max_v = -std::numeric_limits<double>::infinity();

	for (Eigen::Index i = 0; i < p_uv.rows(); ++i) {
		const double u = p_uv(i, 0);
		const double v = p_uv(i, 1);
		if (!std::isfinite(u) || !std::isfinite(v)) {
			return false;
		}
		min_u = std::min(min_u, u);
		min_v = std::min(min_v, v);
		max_u = std::max(max_u, u);
		max_v = std::max(max_v, v);
	}

	const double extent = std::max(max_u - min_u, max_v - min_v);
	if (!std::isfinite(extent) || extent <= 1e-12) {
		return false;
	}
	const double inv_extent = 1.0 / extent;

	r_out.resize(static_cast<int64_t>(p_uv.rows()));
	godot::Vector2 *uv_ptr = r_out.ptrw();
	for (Eigen::Index i = 0; i < p_uv.rows(); ++i) {
		uv_ptr[i] = godot::Vector2(
				static_cast<float>((p_uv(i, 0) - min_u) * inv_extent),
				static_cast<float>((p_uv(i, 1) - min_v) * inv_extent));
	}
	return true;
}

bool find_longest_boundary_loop(const Eigen::MatrixXi &p_f, std::vector<int> &r_loop) {
	std::vector<std::vector<int>> loops;
	igl::boundary_loop(p_f, loops);
	if (loops.empty()) {
		return false;
	}

	size_t best_idx = 0;
	for (size_t i = 1; i < loops.size(); ++i) {
		if (loops[i].size() > loops[best_idx].size()) {
			best_idx = i;
		}
	}
	if (loops[best_idx].size() < 3) {
		return false;
	}
	r_loop = loops[best_idx];
	return true;
}

} // namespace

void RigUvCore::_bind_methods() {
	godot::ClassDB::bind_method(godot::D_METHOD("get_info"), &RigUvCore::get_info);
	godot::ClassDB::bind_method(
			godot::D_METHOD("weld_topology", "positions", "indices"),
			&RigUvCore::weld_topology);
	godot::ClassDB::bind_method(
			godot::D_METHOD("unwrap_island_lscm", "positions", "indices"),
			&RigUvCore::unwrap_island_lscm);
	godot::ClassDB::bind_method(
			godot::D_METHOD("unwrap_island_slim", "positions", "indices", "iterations"),
			&RigUvCore::unwrap_island_slim,
			DEFVAL(12));
	godot::ClassDB::bind_method(
			godot::D_METHOD("compute_cotangent_laplacian_nnz", "positions", "indices"),
			&RigUvCore::compute_cotangent_laplacian_nnz);
}

godot::Dictionary RigUvCore::get_info() const {
	godot::Dictionary info;
	info["module"] = godot::String("rig_uv_core");
	info["phase"] = 0;
	info["eigen_mpl2_only"] = true;
	info["has_lscm"] = true;
	info["has_slim"] = true;
	info["has_cotmatrix"] = true;
	info["has_meshoptimizer"] = true;
	return info;
}

godot::Dictionary RigUvCore::weld_topology(
		const godot::PackedVector3Array &p_positions,
		const godot::PackedInt32Array &p_indices) const {
	godot::Dictionary out;
	const int64_t v_count = p_positions.size();
	const int64_t i_count = p_indices.size();

	if (v_count <= 0 || i_count <= 0 || (i_count % 3) != 0) {
		out["error"] = kErrInvalidInput;
		out["message"] = godot::String("Invalid vertex or index array size.");
		return out;
	}

	const godot::Vector3 *pos_ptr = p_positions.ptr();
	const int32_t *idx_ptr = p_indices.ptr();

	std::vector<Float3> clean_pos(static_cast<size_t>(v_count));
	for (int64_t i = 0; i < v_count; ++i) {
		const godot::Vector3 &p = pos_ptr[i];
		if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
			out["error"] = kErrInvalidInput;
			out["message"] = godot::String("Input vertex positions contain non-finite values.");
			return out;
		}
		// Normalize -0.0f to +0.0f so bitwise remap in meshoptimizer welds identical coordinates.
		clean_pos[static_cast<size_t>(i)] = Float3{
			p.x == 0.0f ? 0.0f : p.x,
			p.y == 0.0f ? 0.0f : p.y,
			p.z == 0.0f ? 0.0f : p.z,
		};
	}

	std::vector<unsigned int> clean_idx(static_cast<size_t>(i_count));
	for (int64_t i = 0; i < i_count; ++i) {
		if (idx_ptr[i] < 0 || idx_ptr[i] >= v_count) {
			out["error"] = kErrInvalidInput;
			out["message"] = godot::String("Triangle index out of bounds.");
			return out;
		}
		clean_idx[static_cast<size_t>(i)] = static_cast<unsigned int>(idx_ptr[i]);
	}

	std::vector<unsigned int> remap(static_cast<size_t>(v_count));
	const size_t unique_v_count = meshopt_generateVertexRemap(
			remap.data(),
			clean_idx.data(),
			clean_idx.size(),
			clean_pos.data(),
			clean_pos.size(),
			sizeof(Float3));

	std::vector<Float3> welded_pos(unique_v_count);
	std::vector<unsigned int> welded_idx(clean_idx.size());
	meshopt_remapVertexBuffer(
			welded_pos.data(),
			clean_pos.data(),
			clean_pos.size(),
			sizeof(Float3),
			remap.data());
	meshopt_remapIndexBuffer(
			welded_idx.data(),
			clean_idx.data(),
			clean_idx.size(),
			remap.data());

	godot::PackedVector3Array out_pos;
	out_pos.resize(static_cast<int64_t>(unique_v_count));
	godot::Vector3 *out_pos_ptr = out_pos.ptrw();
	for (size_t i = 0; i < unique_v_count; ++i) {
		out_pos_ptr[i] = godot::Vector3(welded_pos[i].x, welded_pos[i].y, welded_pos[i].z);
	}

	godot::PackedInt32Array out_idx;
	out_idx.resize(static_cast<int64_t>(welded_idx.size()));
	int32_t *out_idx_ptr = out_idx.ptrw();
	for (size_t i = 0; i < welded_idx.size(); ++i) {
		out_idx_ptr[i] = static_cast<int32_t>(welded_idx[i]);
	}

	godot::PackedInt32Array out_remap;
	out_remap.resize(static_cast<int64_t>(remap.size()));
	int32_t *out_remap_ptr = out_remap.ptrw();
	for (size_t i = 0; i < remap.size(); ++i) {
		out_remap_ptr[i] = static_cast<int32_t>(remap[i]);
	}

	out["error"] = kErrOk;
	out["message"] = godot::String("");
	out["positions"] = out_pos;
	out["indices"] = out_idx;
	out["remap"] = out_remap;
	return out;
}

godot::Dictionary RigUvCore::unwrap_island_lscm(
		const godot::PackedVector3Array &p_positions,
		const godot::PackedInt32Array &p_indices) const {
	Eigen::MatrixXd v;
	Eigen::MatrixXi f;
	int err = kErrOk;
	const char *msg = "";
	if (!validate_and_build_vf(p_positions, p_indices, v, f, err, msg)) {
		return make_error_dict(err, msg);
	}

	std::vector<int> loop;
	if (!find_longest_boundary_loop(f, loop)) {
		return make_error_dict(kErrNoBoundary, "Island requires at least one open boundary loop (add seams first).");
	}

	// Pick two farthest vertices on the outer boundary loop as deterministic LSCM anchors.
	int pin_a = loop[0];
	int pin_b = loop[loop.size() / 2];
	double best_dist_sq = -1.0;
	for (size_t i = 0; i < loop.size(); ++i) {
		const Eigen::RowVector3d pa = v.row(loop[i]);
		for (size_t j = i + 1; j < loop.size(); ++j) {
			const double d_sq = (pa - v.row(loop[j])).squaredNorm();
			if (d_sq > best_dist_sq) {
				best_dist_sq = d_sq;
				pin_a = loop[i];
				pin_b = loop[j];
			}
		}
	}
	if (pin_a == pin_b || best_dist_sq <= 1e-18) {
		return make_error_dict(kErrInvalidInput, "Boundary vertices are coincident; cannot pin LSCM.");
	}

	Eigen::VectorXi b(2);
	b << pin_a, pin_b;
	Eigen::MatrixXd bc(2, 2);
	bc << 0.0, 0.0,
		  1.0, 0.0;

	Eigen::MatrixXd uv;
	if (!igl::lscm(v, f, b, bc, uv)) {
		return make_error_dict(kErrSolverFailed, "igl::lscm failed to converge.");
	}

	godot::PackedVector2Array out_uvs;
	if (!pack_normalized_uvs(uv, out_uvs)) {
		return make_error_dict(kErrNonFiniteOutput, "igl::lscm produced non-finite or collapsed UVs.");
	}

	godot::Dictionary out;
	out["error"] = kErrOk;
	out["message"] = godot::String("");
	out["uvs"] = out_uvs;
	return out;
}

godot::Dictionary RigUvCore::unwrap_island_slim(
		const godot::PackedVector3Array &p_positions,
		const godot::PackedInt32Array &p_indices,
		int p_iterations) const {
	Eigen::MatrixXd v;
	Eigen::MatrixXi f;
	int err = kErrOk;
	const char *msg = "";
	if (!validate_and_build_vf(p_positions, p_indices, v, f, err, msg)) {
		return make_error_dict(err, msg);
	}

	std::vector<int> loop;
	if (!find_longest_boundary_loop(f, loop)) {
		return make_error_dict(kErrNoBoundary, "Island requires an outer boundary loop for harmonic/SLIM unwrap.");
	}

	const Eigen::VectorXi bnd = Eigen::Map<const Eigen::VectorXi>(
			loop.data(), static_cast<Eigen::Index>(loop.size()));

	// Flip-free initialization: map outer boundary to unit circle, then solve harmonic map.
	Eigen::MatrixXd bnd_uv;
	igl::map_vertices_to_circle(v, bnd, bnd_uv);

	Eigen::MatrixXd uv_init;
	if (!igl::harmonic(v, f, bnd, bnd_uv, 1, uv_init)) {
		return make_error_dict(kErrSolverFailed, "Initial harmonic parameterization failed.");
	}
	if (!uv_init.allFinite()) {
		return make_error_dict(kErrNonFiniteOutput, "Initial harmonic parameterization produced non-finite UVs.");
	}

	const int iters = std::clamp(p_iterations, 1, 100);
	Eigen::VectorXi empty_b(0);
	Eigen::MatrixXd empty_bc(0, 2);
	igl::SLIMData sdata;

	igl::slim_precompute(
			v,
			f,
			uv_init,
			sdata,
			igl::MappingEnergyType::SYMMETRIC_DIRICHLET,
			empty_b,
			empty_bc,
			0.0);

	const Eigen::MatrixXd uv_solved = igl::slim_solve(sdata, iters);
	godot::PackedVector2Array out_uvs;
	if (!pack_normalized_uvs(uv_solved, out_uvs)) {
		return make_error_dict(kErrNonFiniteOutput, "igl::slim produced non-finite or collapsed UVs.");
	}

	godot::Dictionary out;
	out["error"] = kErrOk;
	out["message"] = godot::String("");
	out["energy"] = std::isfinite(sdata.energy) ? sdata.energy : -1.0;
	out["uvs"] = out_uvs;
	return out;
}

int64_t RigUvCore::compute_cotangent_laplacian_nnz(
		const godot::PackedVector3Array &p_positions,
		const godot::PackedInt32Array &p_indices) const {
	Eigen::MatrixXd v;
	Eigen::MatrixXi f;
	int err = kErrOk;
	const char *msg = "";
	if (!validate_and_build_vf(p_positions, p_indices, v, f, err, msg)) {
		return -1;
	}

	Eigen::SparseMatrix<double> lap;
	igl::cotmatrix(v, f, lap);
	return static_cast<int64_t>(lap.nonZeros());
}
