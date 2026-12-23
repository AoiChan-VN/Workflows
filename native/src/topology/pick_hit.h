#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace aoi {

class PickHit final : public godot::RefCounted {
    GDCLASS(PickHit, godot::RefCounted)

public:
    enum ElementKind : int32_t {
        ELEMENT_NONE = 0,
        ELEMENT_FACE = 1,
        ELEMENT_EDGE = 2,
        ELEMENT_VERTEX = 3,
    };

    bool hit() const { return hit_; }
    int32_t element_kind() const { return element_kind_; }
    int32_t element_index() const { return element_index_; }
    float distance() const { return distance_; }
    godot::Vector3 point() const { return point_; }
    godot::Vector3 normal() const { return normal_; }

    void set_hit(
            int32_t p_kind,
            int32_t p_index,
            float p_distance,
            const godot::Vector3 &p_point,
            const godot::Vector3 &p_normal) {
        hit_ = true;
        element_kind_ = p_kind;
        element_index_ = p_index;
        distance_ = p_distance;
        point_ = p_point;
        normal_ = p_normal;
    }

protected:
    static void _bind_methods();

private:
    bool hit_ = false;
    int32_t element_kind_ = ELEMENT_NONE;
    int32_t element_index_ = -1;
    float distance_ = 0.0f;
    godot::Vector3 point_;
    godot::Vector3 normal_;
};

} // namespace aoi
