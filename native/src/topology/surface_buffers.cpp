#include "surface_buffers.h"

#include <godot_cpp/core/class_db.hpp>

namespace aoi {

void SurfaceBuffers::_bind_methods() {
    godot::ClassDB::bind_method(godot::D_METHOD("get_positions"), &SurfaceBuffers::get_positions);
    godot::ClassDB::bind_method(godot::D_METHOD("get_normals"), &SurfaceBuffers::get_normals);
    godot::ClassDB::bind_method(godot::D_METHOD("get_uvs"), &SurfaceBuffers::get_uvs);
    godot::ClassDB::bind_method(godot::D_METHOD("get_colors"), &SurfaceBuffers::get_colors);
    godot::ClassDB::bind_method(godot::D_METHOD("get_indices"), &SurfaceBuffers::get_indices);
    godot::ClassDB::bind_method(godot::D_METHOD("get_wire_lines"), &SurfaceBuffers::get_wire_lines);
    godot::ClassDB::bind_method(godot::D_METHOD("get_seam_lines"), &SurfaceBuffers::get_seam_lines);
    godot::ClassDB::bind_method(godot::D_METHOD("get_sharp_lines"), &SurfaceBuffers::get_sharp_lines);
    godot::ClassDB::bind_method(godot::D_METHOD("get_selected_lines"), &SurfaceBuffers::get_selected_lines);

    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR3_ARRAY, "positions"), "", "get_positions");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR3_ARRAY, "normals"), "", "get_normals");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR2_ARRAY, "uvs"), "", "get_uvs");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_COLOR_ARRAY, "colors"), "", "get_colors");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_INT32_ARRAY, "indices"), "", "get_indices");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR3_ARRAY, "wire_lines"), "", "get_wire_lines");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR3_ARRAY, "seam_lines"), "", "get_seam_lines");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR3_ARRAY, "sharp_lines"), "", "get_sharp_lines");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_VECTOR3_ARRAY, "selected_lines"), "", "get_selected_lines");
}

} // namespace aoi
