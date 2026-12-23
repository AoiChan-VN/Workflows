#include "poly_mesh.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

#include <godot_cpp/core/class_db.hpp>

namespace aoi {
namespace {

constexpr float kEpsilon = 1e-7f;
constexpr float kNormalLenSqMin = 1e-12f;
constexpr float kDegToRad = 0.017453292519943295f;

uint64_t make_edge_key(uint32_t p_a, uint32_t p_b) {
    const uint32_t lo = (std::min)(p_a, p_b);
    const uint32_t hi = (std::max)(p_a, p_b);
    return (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
}

bool intersect_ray_triangle(
        const godot::Vector3 &p_origin,
        const godot::Vector3 &p_dir,
        const godot::Vector3 &p_a,
        const godot::Vector3 &p_b,
        const godot::Vector3 &p_c,
        float &r_t) {
    const godot::Vector3 e1 = p_b - p_a;
    const godot::Vector3 e2 = p_c - p_a;
    const godot::Vector3 pvec = p_dir.cross(e2);
    const float det = e1.dot(pvec);
    if (std::abs(det) < kEpsilon) {
        return false;
    }
    const float inv_det = 1.0f / det;
    const godot::Vector3 tvec = p_origin - p_a;
    const float u = tvec.dot(pvec) * inv_det;
    if (u < 0.0f || u > 1.0f) {
        return false;
    }
    const godot::Vector3 qvec = tvec.cross(e1);
    const float v = p_dir.dot(qvec) * inv_det;
    if (v < 0.0f || (u + v) > 1.0f) {
        return false;
    }
    const float t = e2.dot(qvec) * inv_det;
    if (t <= kEpsilon) {
        return false;
    }
    r_t = t;
    return true;
}

float point_segment_distance_sq(
        const godot::Vector3 &p_point,
        const godot::Vector3 &p_a,
        const godot::Vector3 &p_b) {
    const godot::Vector3 ab = p_b - p_a;
    const float len_sq = ab.length_squared();
    if (len_sq <= kNormalLenSqMin) {
        return p_point.distance_squared_to(p_a);
    }
    const float t = std::clamp((p_point - p_a).dot(ab) / len_sq, 0.0f, 1.0f);
    const godot::Vector3 proj = p_a + ab * t;
    return p_point.distance_squared_to(proj);
}

} // namespace

godot::Vector3 PolyMesh::compute_face_normal(
        const std::vector<godot::Vector3> &p_positions,
        const std::vector<Loop> &p_loops,
        uint32_t p_start,
        uint32_t p_count) {
    godot::Vector3 normal(0.0f, 0.0f, 0.0f);
    if (p_count < 3) {
        return godot::Vector3(0.0f, 1.0f, 0.0f);
    }
    for (uint32_t i = 0; i < p_count; ++i) {
        const godot::Vector3 &curr = p_positions[p_loops[p_start + i].vertex];
        const godot::Vector3 &next = p_positions[p_loops[p_start + ((i + 1) % p_count)].vertex];
        normal.x += (curr.y - next.y) * (curr.z + next.z);
        normal.y += (curr.z - next.z) * (curr.x + next.x);
        normal.z += (curr.x - next.x) * (curr.y + next.y);
    }
    const float len_sq = normal.length_squared();
    if (len_sq <= kNormalLenSqMin) {
        return godot::Vector3(0.0f, 1.0f, 0.0f);
    }
    return normal / std::sqrt(len_sq);
}

godot::Color PolyMesh::color_from_island(uint32_t p_island_id) {
    const float hue = std::fmod(static_cast<float>(p_island_id) * 0.61803398875f, 1.0f);
    godot::Color col;
    col.set_hsv(hue, 0.58f, 0.88f, 1.0f);
    return col;
}

bool PolyMesh::build_from_indexed(
        std::vector<godot::Vector3> &&p_positions,
        std::vector<Loop> &&p_loops,
        std::vector<Face> &&p_faces) {
    if (p_positions.empty() || p_loops.empty() || p_faces.empty()) {
        return false;
    }

    const size_t pos_count = p_positions.size();
    const size_t loop_total = p_loops.size();
    for (const Face &face : p_faces) {
        if (face.loop_count < 3) {
            return false;
        }
        const uint64_t end = static_cast<uint64_t>(face.loop_start) + static_cast<uint64_t>(face.loop_count);
        if (end > loop_total) {
            return false;
        }
        for (uint32_t i = 0; i < face.loop_count; ++i) {
            const uint32_t v0 = p_loops[face.loop_start + i].vertex;
            const uint32_t v1 = p_loops[face.loop_start + ((i + 1) % face.loop_count)].vertex;
            if (v0 >= pos_count || v1 >= pos_count || v0 == v1) {
                return false;
            }
        }
    }

    std::unique_lock lock(mutex_);

    positions_ = std::move(p_positions);
    loops_ = std::move(p_loops);
    faces_ = std::move(p_faces);
    edges_.clear();
    edge_faces_.clear();

    std::unordered_map<uint64_t, uint32_t> edge_lookup;
    edge_lookup.reserve(loops_.size());

    for (uint32_t f_idx = 0; f_idx < static_cast<uint32_t>(faces_.size()); ++f_idx) {
        Face &face = faces_[f_idx];
        face.geometric_normal = compute_face_normal(positions_, loops_, face.loop_start, face.loop_count);

        for (uint32_t i = 0; i < face.loop_count; ++i) {
            const uint32_t l_curr = face.loop_start + i;
            const uint32_t l_next = face.loop_start + ((i + 1) % face.loop_count);
            const uint32_t v0 = loops_[l_curr].vertex;
            const uint32_t v1 = loops_[l_next].vertex;

            const uint64_t key = make_edge_key(v0, v1);
            auto [it, inserted] = edge_lookup.emplace(key, static_cast<uint32_t>(edges_.size()));
            if (inserted) {
                Edge edge;
                edge.v0 = (std::min)(v0, v1);
                edge.v1 = (std::max)(v0, v1);
                edges_.push_back(edge);
                edge_faces_.emplace_back();
            }
            const uint32_t e_idx = it->second;
            loops_[l_curr].edge = e_idx;
            edges_[e_idx].face_count += 1;
            edge_faces_[e_idx].push_back(f_idx);
        }
    }
    ++revision_;
    return true;
}

void PolyMesh::mark_sharp_by_angle(float p_angle_deg) {
    std::unique_lock lock(mutex_);
    const float clamped_deg = std::clamp(p_angle_deg, 0.0f, 180.0f);
    const float cos_threshold = std::cos(clamped_deg * kDegToRad);

    for (size_t e_idx = 0; e_idx < edges_.size(); ++e_idx) {
        const std::vector<uint32_t> &adj = edge_faces_[e_idx];
        if (adj.size() == 2) {
            const float dot_n = faces_[adj[0]].geometric_normal.dot(faces_[adj[1]].geometric_normal);
            edges_[e_idx].is_sharp = (dot_n < cos_threshold);
        }
    }
    ++revision_;
}

godot::Ref<MeshMetrics> PolyMesh::compute_metrics() const {
    std::shared_lock lock(mutex_);

    int32_t quads = 0;
    int32_t tris = 0;
    int32_t ngons = 0;
    for (const Face &f : faces_) {
        if (f.loop_count == 4) {
            ++quads;
        } else if (f.loop_count == 3) {
            ++tris;
        } else if (f.loop_count > 4) {
            ++ngons;
        }
    }

    int32_t seams = 0;
    int32_t sharps = 0;
    bool manifold = true;
    for (const Edge &e : edges_) {
        if (e.is_seam) {
            ++seams;
        }
        if (e.is_sharp) {
            ++sharps;
        }
        if (e.face_count == 0 || e.face_count > 2) {
            manifold = false;
        }
    }

    godot::AABB bounds;
    if (!positions_.empty()) {
        godot::Vector3 min_v = positions_[0];
        godot::Vector3 max_v = positions_[0];
        for (size_t i = 1; i < positions_.size(); ++i) {
            const godot::Vector3 &p = positions_[i];
            min_v.x = (std::min)(min_v.x, p.x);
            min_v.y = (std::min)(min_v.y, p.y);
            min_v.z = (std::min)(min_v.z, p.z);
            max_v.x = (std::max)(max_v.x, p.x);
            max_v.y = (std::max)(max_v.y, p.y);
            max_v.z = (std::max)(max_v.z, p.z);
        }
        bounds = godot::AABB(min_v, max_v - min_v);
    }

    godot::Ref<MeshMetrics> metrics;
    metrics.instantiate();
    metrics->configure(
            quads,
            tris,
            ngons,
            static_cast<int32_t>(positions_.size()),
            static_cast<int32_t>(edges_.size()),
            seams,
            sharps,
            manifold,
            bounds);
    return metrics;
}

godot::Ref<SurfaceBuffers> PolyMesh::build_surface_buffers() const {
    std::shared_lock lock(mutex_);

    godot::Ref<SurfaceBuffers> out;
    out.instantiate();

    const int32_t total_corners = static_cast<int32_t>(loops_.size());
    int32_t total_tri_indices = 0;
    for (const Face &f : faces_) {
        if (f.loop_count >= 3) {
            total_tri_indices += static_cast<int32_t>((f.loop_count - 2) * 3);
        }
    }

    out->positions.resize(total_corners);
    out->normals.resize(total_corners);
    out->uvs.resize(total_corners);
    out->colors.resize(total_corners);
    out->indices.resize(total_tri_indices);

    godot::Vector3 *pos_w = out->positions.ptrw();
    godot::Vector3 *nrm_w = out->normals.ptrw();
    godot::Vector2 *uv_w = out->uvs.ptrw();
    godot::Color *col_w = out->colors.ptrw();
    int32_t *idx_w = out->indices.ptrw();

    std::vector<uint8_t> visited_faces(faces_.size(), 0);
    std::vector<uint32_t> touched_faces;
    std::queue<uint32_t> bfs;
    int32_t write_idx = 0;

    for (uint32_t f_idx = 0; f_idx < static_cast<uint32_t>(faces_.size()); ++f_idx) {
        const Face &face = faces_[f_idx];
        const godot::Color island_col = color_from_island(face.island_id);

        for (uint32_t i = 0; i < face.loop_count; ++i) {
            const uint32_t l_idx = face.loop_start + i;
            const Loop &lp = loops_[l_idx];
            pos_w[l_idx] = positions_[lp.vertex];
            uv_w[l_idx] = lp.uv;
            col_w[l_idx] = island_col;

            godot::Vector3 accum_nrm = face.geometric_normal;
            visited_faces[f_idx] = 1;
            touched_faces.clear();
            touched_faces.push_back(f_idx);
            bfs.push(f_idx);

            while (!bfs.empty()) {
                const uint32_t cur_f = bfs.front();
                bfs.pop();
                const Face &cf = faces_[cur_f];
                for (uint32_t k = 0; k < cf.loop_count; ++k) {
                    const uint32_t e_idx = cf.loop_start + k;
                    const uint32_t v_curr = loops_[e_idx].vertex;
                    const uint32_t v_next = loops_[cf.loop_start + ((k + 1) % cf.loop_count)].vertex;
                    if (v_curr != lp.vertex && v_next != lp.vertex) {
                        continue;
                    }
                    const uint32_t edge_id = loops_[e_idx].edge;
                    if (edges_[edge_id].is_sharp) {
                        continue;
                    }
                    for (uint32_t adj_f : edge_faces_[edge_id]) {
                        if (!visited_faces[adj_f]) {
                            visited_faces[adj_f] = 1;
                            touched_faces.push_back(adj_f);
                            accum_nrm += faces_[adj_f].geometric_normal;
                            bfs.push(adj_f);
                        }
                    }
                }
            }
            for (uint32_t tf : touched_faces) {
                visited_faces[tf] = 0;
            }

            const float n_len_sq = accum_nrm.length_squared();
            nrm_w[l_idx] = (n_len_sq > kNormalLenSqMin) ? (accum_nrm / std::sqrt(n_len_sq)) : face.geometric_normal;
        }

        if (face.loop_count >= 3) {
            const int32_t c0 = static_cast<int32_t>(face.loop_start);
            for (uint32_t i = 1; i + 1 < face.loop_count; ++i) {
                idx_w[write_idx++] = c0;
                idx_w[write_idx++] = static_cast<int32_t>(face.loop_start + i);
                idx_w[write_idx++] = static_cast<int32_t>(face.loop_start + i + 1);
            }
        }
    }

    int32_t seam_count = 0;
    int32_t sharp_count = 0;
    int32_t sel_count = 0;
    for (const Edge &e : edges_) {
        if (e.is_seam) {
            ++seam_count;
        }
        if (e.is_sharp) {
            ++sharp_count;
        }
        if (e.is_selected) {
            ++sel_count;
        }
    }

    out->wire_lines.resize(static_cast<int32_t>(edges_.size()) * 2);
    out->seam_lines.resize(seam_count * 2);
    out->sharp_lines.resize(sharp_count * 2);
    out->selected_lines.resize(sel_count * 2);

    godot::Vector3 *wire_w = out->wire_lines.ptrw();
    godot::Vector3 *seam_w = out->seam_lines.ptrw();
    godot::Vector3 *sharp_w = out->sharp_lines.ptrw();
    godot::Vector3 *sel_w = out->selected_lines.ptrw();

    int32_t w_pos = 0;
    int32_t se_pos = 0;
    int32_t sh_pos = 0;
    int32_t sl_pos = 0;

    for (const Edge &e : edges_) {
        const godot::Vector3 &p0 = positions_[e.v0];
        const godot::Vector3 &p1 = positions_[e.v1];
        wire_w[w_pos++] = p0;
        wire_w[w_pos++] = p1;
        if (e.is_seam) {
            seam_w[se_pos++] = p0;
            seam_w[se_pos++] = p1;
        }
        if (e.is_sharp) {
            sharp_w[sh_pos++] = p0;
            sharp_w[sh_pos++] = p1;
        }
        if (e.is_selected) {
            sel_w[sl_pos++] = p0;
            sel_w[sl_pos++] = p1;
        }
    }

    return out;
}

godot::Ref<PickHit> PolyMesh::ray_pick(
        const godot::Vector3 &p_origin,
        const godot::Vector3 &p_dir,
        int32_t p_element_kind,
        float p_edge_angle_tan) const {
    std::shared_lock lock(mutex_);

    godot::Ref<PickHit> hit;
    hit.instantiate();

    const godot::Vector3 dir = p_dir.normalized();
    if (dir.length_squared() <= kNormalLenSqMin) {
        return hit;
    }

    float best_t = (std::numeric_limits<float>::max)();
    int32_t best_face = -1;

    for (uint32_t f_idx = 0; f_idx < static_cast<uint32_t>(faces_.size()); ++f_idx) {
        const Face &face = faces_[f_idx];
        if (face.loop_count < 3) {
            continue;
        }
        const godot::Vector3 &p0 = positions_[loops_[face.loop_start].vertex];
        for (uint32_t i = 1; i + 1 < face.loop_count; ++i) {
            const godot::Vector3 &p1 = positions_[loops_[face.loop_start + i].vertex];
            const godot::Vector3 &p2 = positions_[loops_[face.loop_start + i + 1].vertex];
            float t = 0.0f;
            if (intersect_ray_triangle(p_origin, dir, p0, p1, p2, t) && t < best_t) {
                best_t = t;
                best_face = static_cast<int32_t>(f_idx);
            }
        }
    }

    if (best_face < 0) {
        return hit;
    }

    const godot::Vector3 hit_point = p_origin + dir * best_t;
    const Face &hit_face = faces_[static_cast<size_t>(best_face)];

    if (p_element_kind == PickHit::ELEMENT_EDGE) {
        const float tol = (std::max)(1e-5f, best_t * (std::max)(0.0f, p_edge_angle_tan));
        int32_t best_edge = -1;
        float best_dist_sq = tol * tol;
        for (uint32_t i = 0; i < hit_face.loop_count; ++i) {
            const uint32_t edge_id = loops_[hit_face.loop_start + i].edge;
            const Edge &e = edges_[edge_id];
            const float d_sq = point_segment_distance_sq(hit_point, positions_[e.v0], positions_[e.v1]);
            if (d_sq <= best_dist_sq) {
                best_dist_sq = d_sq;
                best_edge = static_cast<int32_t>(edge_id);
            }
        }
        if (best_edge >= 0) {
            hit->set_hit(PickHit::ELEMENT_EDGE, best_edge, best_t, hit_point, hit_face.geometric_normal);
            return hit;
        }
    }

    hit->set_hit(PickHit::ELEMENT_FACE, best_face, best_t, hit_point, hit_face.geometric_normal);
    return hit;
}

godot::PackedByteArray PolyMesh::get_edge_seams(const godot::PackedInt32Array &p_edge_indices) const {
    std::shared_lock lock(mutex_);
    godot::PackedByteArray result;
    result.resize(p_edge_indices.size());
    uint8_t *w = result.ptrw();
    const int32_t *r = p_edge_indices.ptr();
    for (int32_t i = 0; i < p_edge_indices.size(); ++i) {
        const int32_t idx = r[i];
        w[i] = (idx >= 0 && static_cast<size_t>(idx) < edges_.size() && edges_[static_cast<size_t>(idx)].is_seam) ? 1 : 0;
    }
    return result;
}

godot::PackedByteArray PolyMesh::get_edge_sharps(const godot::PackedInt32Array &p_edge_indices) const {
    std::shared_lock lock(mutex_);
    godot::PackedByteArray result;
    result.resize(p_edge_indices.size());
    uint8_t *w = result.ptrw();
    const int32_t *r = p_edge_indices.ptr();
    for (int32_t i = 0; i < p_edge_indices.size(); ++i) {
        const int32_t idx = r[i];
        w[i] = (idx >= 0 && static_cast<size_t>(idx) < edges_.size() && edges_[static_cast<size_t>(idx)].is_sharp) ? 1 : 0;
    }
    return result;
}

void PolyMesh::set_edge_seams(const godot::PackedInt32Array &p_edge_indices, const godot::PackedByteArray &p_flags) {
    std::unique_lock lock(mutex_);
    const int32_t count = (std::min)(p_edge_indices.size(), p_flags.size());
    const int32_t *idx_r = p_edge_indices.ptr();
    const uint8_t *flg_r = p_flags.ptr();
    for (int32_t i = 0; i < count; ++i) {
        const int32_t idx = idx_r[i];
        if (idx >= 0 && static_cast<size_t>(idx) < edges_.size()) {
            edges_[static_cast<size_t>(idx)].is_seam = (flg_r[i] != 0);
        }
    }
    ++revision_;
}

void PolyMesh::set_edge_sharps(const godot::PackedInt32Array &p_edge_indices, const godot::PackedByteArray &p_flags) {
    std::unique_lock lock(mutex_);
    const int32_t count = (std::min)(p_edge_indices.size(), p_flags.size());
    const int32_t *idx_r = p_edge_indices.ptr();
    const uint8_t *flg_r = p_flags.ptr();
    for (int32_t i = 0; i < count; ++i) {
        const int32_t idx = idx_r[i];
        if (idx >= 0 && static_cast<size_t>(idx) < edges_.size()) {
            edges_[static_cast<size_t>(idx)].is_sharp = (flg_r[i] != 0);
        }
    }
    ++revision_;
}

uint64_t PolyMesh::topology_revision() const {
    std::shared_lock lock(mutex_);
    return revision_;
}

void PolyMesh::_bind_methods() {
    godot::ClassDB::bind_method(godot::D_METHOD("compute_metrics"), &PolyMesh::compute_metrics);
    godot::ClassDB::bind_method(godot::D_METHOD("build_surface_buffers"), &PolyMesh::build_surface_buffers);
    godot::ClassDB::bind_method(
            godot::D_METHOD("ray_pick", "origin", "dir", "element_kind", "edge_angle_tan"),
            &PolyMesh::ray_pick);
    godot::ClassDB::bind_method(godot::D_METHOD("mark_sharp_by_angle", "angle_deg"), &PolyMesh::mark_sharp_by_angle);
    godot::ClassDB::bind_method(godot::D_METHOD("get_edge_seams", "edge_indices"), &PolyMesh::get_edge_seams);
    godot::ClassDB::bind_method(godot::D_METHOD("get_edge_sharps", "edge_indices"), &PolyMesh::get_edge_sharps);
    godot::ClassDB::bind_method(godot::D_METHOD("set_edge_seams", "edge_indices", "flags"), &PolyMesh::set_edge_seams);
    godot::ClassDB::bind_method(godot::D_METHOD("set_edge_sharps", "edge_indices", "flags"), &PolyMesh::set_edge_sharps);
    godot::ClassDB::bind_method(godot::D_METHOD("get_topology_revision"), &PolyMesh::topology_revision);
}

} // namespace aoi
