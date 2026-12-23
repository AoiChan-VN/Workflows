#include "mesh_metrics.h"

#include <godot_cpp/core/class_db.hpp>

namespace aoi {

void MeshMetrics::_bind_methods() {
    godot::ClassDB::bind_method(godot::D_METHOD("get_quad_count"), &MeshMetrics::quad_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_tri_count"), &MeshMetrics::tri_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_ngon_count"), &MeshMetrics::ngon_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_vertex_count"), &MeshMetrics::vertex_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_edge_count"), &MeshMetrics::edge_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_seam_edge_count"), &MeshMetrics::seam_edge_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_sharp_edge_count"), &MeshMetrics::sharp_edge_count);
    godot::ClassDB::bind_method(godot::D_METHOD("get_is_manifold"), &MeshMetrics::is_manifold);
    godot::ClassDB::bind_method(godot::D_METHOD("get_bounds"), &MeshMetrics::bounds);

    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "quad_count"), "", "get_quad_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "tri_count"), "", "get_tri_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "ngon_count"), "", "get_ngon_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "vertex_count"), "", "get_vertex_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "edge_count"), "", "get_edge_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "seam_edge_count"), "", "get_seam_edge_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "sharp_edge_count"), "", "get_sharp_edge_count");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::BOOL, "is_manifold"), "", "get_is_manifold");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::AABB, "bounds"), "", "get_bounds");
}

} // namespace aoi
