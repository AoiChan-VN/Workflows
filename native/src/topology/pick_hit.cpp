#include "pick_hit.h"

#include <godot_cpp/core/class_db.hpp>

namespace aoi {

void PickHit::_bind_methods() {
    BIND_ENUM_CONSTANT(ELEMENT_NONE);
    BIND_ENUM_CONSTANT(ELEMENT_FACE);
    BIND_ENUM_CONSTANT(ELEMENT_EDGE);
    BIND_ENUM_CONSTANT(ELEMENT_VERTEX);

    godot::ClassDB::bind_method(godot::D_METHOD("get_hit"), &PickHit::hit);
    godot::ClassDB::bind_method(godot::D_METHOD("get_element_kind"), &PickHit::element_kind);
    godot::ClassDB::bind_method(godot::D_METHOD("get_element_index"), &PickHit::element_index);
    godot::ClassDB::bind_method(godot::D_METHOD("get_distance"), &PickHit::distance);
    godot::ClassDB::bind_method(godot::D_METHOD("get_point"), &PickHit::point);
    godot::ClassDB::bind_method(godot::D_METHOD("get_normal"), &PickHit::normal);

    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::BOOL, "hit"), "", "get_hit");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "element_kind"), "", "get_element_kind");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "element_index"), "", "get_element_index");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::FLOAT, "distance"), "", "get_distance");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::VECTOR3, "point"), "", "get_point");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::VECTOR3, "normal"), "", "get_normal");
}

} // namespace aoi

VARIANT_ENUM_CAST(aoi::PickHit::ElementKind);
