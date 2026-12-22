#ifndef RIG_UV_CORE_H
#define RIG_UV_CORE_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

class RigUvCore : public godot::RefCounted {
	GDCLASS(RigUvCore, godot::RefCounted)

protected:
	static void _bind_methods();

public:
	RigUvCore() = default;
	~RigUvCore() override = default;

	godot::Dictionary get_info() const;

	godot::Dictionary weld_topology(
			const godot::PackedVector3Array &p_positions,
			const godot::PackedInt32Array &p_indices) const;

	godot::Dictionary unwrap_island_lscm(
			const godot::PackedVector3Array &p_positions,
			const godot::PackedInt32Array &p_indices) const;

	godot::Dictionary unwrap_island_slim(
			const godot::PackedVector3Array &p_positions,
			const godot::PackedInt32Array &p_indices,
			int p_iterations = 12) const;

	int64_t compute_cotangent_laplacian_nnz(
			const godot::PackedVector3Array &p_positions,
			const godot::PackedInt32Array &p_indices) const;
};

#endif // RIG_UV_CORE_H
