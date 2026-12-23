#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/aabb.hpp>

namespace aoi {

class MeshMetrics final : public godot::RefCounted {
    GDCLASS(MeshMetrics, godot::RefCounted)

public:
    int32_t quad_count() const { return quad_count_; }
    int32_t tri_count() const { return tri_count_; }
    int32_t ngon_count() const { return ngon_count_; }
    int32_t vertex_count() const { return vertex_count_; }
    int32_t edge_count() const { return edge_count_; }
    int32_t seam_edge_count() const { return seam_edge_count_; }
    int32_t sharp_edge_count() const { return sharp_edge_count_; }
    bool is_manifold() const { return is_manifold_; }
    godot::AABB bounds() const { return bounds_; }

    void configure(
            int32_t p_quads,
            int32_t p_tris,
            int32_t p_ngons,
            int32_t p_vertices,
            int32_t p_edges,
            int32_t p_seams,
            int32_t p_sharps,
            bool p_manifold,
            const godot::AABB &p_bounds) {
        quad_count_ = p_quads;
        tri_count_ = p_tris;
        ngon_count_ = p_ngons;
        vertex_count_ = p_vertices;
        edge_count_ = p_edges;
        seam_edge_count_ = p_seams;
        sharp_edge_count_ = p_sharps;
        is_manifold_ = p_manifold;
        bounds_ = p_bounds;
    }

protected:
    static void _bind_methods();

private:
    int32_t quad_count_ = 0;
    int32_t tri_count_ = 0;
    int32_t ngon_count_ = 0;
    int32_t vertex_count_ = 0;
    int32_t edge_count_ = 0;
    int32_t seam_edge_count_ = 0;
    int32_t sharp_edge_count_ = 0;
    bool is_manifold_ = true;
    godot::AABB bounds_;
};

} // namespace aoi
