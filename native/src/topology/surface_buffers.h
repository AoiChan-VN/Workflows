#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

namespace aoi {

class SurfaceBuffers final : public godot::RefCounted {
    GDCLASS(SurfaceBuffers, godot::RefCounted)

public:
    godot::PackedVector3Array positions;
    godot::PackedVector3Array normals;
    godot::PackedVector2Array uvs;
    godot::PackedColorArray colors;
    godot::PackedInt32Array indices;

    godot::PackedVector3Array wire_lines;
    godot::PackedVector3Array seam_lines;
    godot::PackedVector3Array sharp_lines;
    godot::PackedVector3Array selected_lines;

    godot::PackedVector3Array get_positions() const { return positions; }
    godot::PackedVector3Array get_normals() const { return normals; }
    godot::PackedVector2Array get_uvs() const { return uvs; }
    godot::PackedColorArray get_colors() const { return colors; }
    godot::PackedInt32Array get_indices() const { return indices; }
    godot::PackedVector3Array get_wire_lines() const { return wire_lines; }
    godot::PackedVector3Array get_seam_lines() const { return seam_lines; }
    godot::PackedVector3Array get_sharp_lines() const { return sharp_lines; }
    godot::PackedVector3Array get_selected_lines() const { return selected_lines; }

protected:
    static void _bind_methods();
};

} // namespace aoi
