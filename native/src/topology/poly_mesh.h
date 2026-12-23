#pragma once

#include <cstdint>
#include <shared_mutex>
#include <vector>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include "mesh_metrics.h"
#include "pick_hit.h"
#include "surface_buffers.h"

namespace aoi {

class PolyMesh final : public godot::RefCounted {
    GDCLASS(PolyMesh, godot::RefCounted)

public:
    struct Face {
        uint32_t loop_start = 0;
        uint32_t loop_count = 0;
        uint32_t island_id = 0;
        godot::Vector3 geometric_normal;
    };

    struct Loop {
        uint32_t vertex = 0;
        uint32_t edge = 0;
        godot::Vector2 uv;
    };

    struct Edge {
        uint32_t v0 = 0;
        uint32_t v1 = 0;
        uint32_t face_count = 0;
        bool is_seam = false;
        bool is_sharp = false;
        bool is_selected = false;
    };

    void build_from_indexed(
            std::vector<godot::Vector3> &&p_positions,
            std::vector<Loop> &&p_loops,
            std::vector<Face> &&p_faces);

    godot::Ref<MeshMetrics> compute_metrics() const;
    godot::Ref<SurfaceBuffers> build_surface_buffers() const;
    godot::Ref<PickHit> ray_pick(
            const godot::Vector3 &p_origin,
            const godot::Vector3 &p_dir,
            int32_t p_element_kind,
            float p_edge_threshold) const;

    godot::PackedByteArray get_edge_seams(const godot::PackedInt32Array &p_edge_indices) const;
    godot::PackedByteArray get_edge_sharps(const godot::PackedInt32Array &p_edge_indices) const;
    void set_edge_seams(const godot::PackedInt32Array &p_edge_indices, const godot::PackedByteArray &p_flags);
    void set_edge_sharps(const godot::PackedInt32Array &p_edge_indices, const godot::PackedByteArray &p_flags);

    uint64_t topology_revision() const;

    const std::vector<godot::Vector3> &positions_unsafe() const { return positions_; }
    const std::vector<Loop> &loops_unsafe() const { return loops_; }
    const std::vector<Face> &faces_unsafe() const { return faces_; }
    const std::vector<Edge> &edges_unsafe() const { return edges_; }

protected:
    static void _bind_methods();

private:
    static godot::Vector3 compute_face_normal(
            const std::vector<godot::Vector3> &p_positions,
            const std::vector<Loop> &p_loops,
            uint32_t p_start,
            uint32_t p_count);

    static godot::Color color_from_island(uint32_t p_island_id);

    mutable std::shared_mutex mutex_;
    std::vector<godot::Vector3> positions_;
    std::vector<Loop> loops_;
    std::vector<Face> faces_;
    std::vector<Edge> edges_;
    std::vector<std::vector<uint32_t>> vertex_faces_;
    std::vector<std::vector<uint32_t>> edge_faces_;
    uint64_t revision_ = 0;
};

} // namespace aoi
