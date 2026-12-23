#include "obj_codec.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <vector>

#include <godot_cpp/core/class_db.hpp>

namespace aoi {
namespace {

std::string_view trim_left(std::string_view p_s) {
    size_t i = 0;
    while (i < p_s.size() && (p_s[i] == ' ' || p_s[i] == '\t' || p_s[i] == '\r')) {
        ++i;
    }
    return p_s.substr(i);
}

std::string_view next_token(std::string_view &r_line) {
    r_line = trim_left(r_line);
    size_t end = 0;
    while (end < r_line.size() && r_line[end] != ' ' && r_line[end] != '\t' && r_line[end] != '\r') {
        ++end;
    }
    const std::string_view tok = r_line.substr(0, end);
    r_line = r_line.substr(end);
    return tok;
}

bool parse_ascii_int(std::string_view p_tok, int32_t &r_out) {
    if (p_tok.empty()) {
        return false;
    }
    size_t i = 0;
    bool neg = false;
    if (p_tok[i] == '-') {
        neg = true;
        ++i;
    } else if (p_tok[i] == '+') {
        ++i;
    }
    if (i >= p_tok.size()) {
        return false;
    }
    int64_t val = 0;
    for (; i < p_tok.size(); ++i) {
        const char ch = p_tok[i];
        if (ch < '0' || ch > '9') {
            return false;
        }
        val = val * 10 + (ch - '0');
        if (val > 2147483647LL) {
            return false;
        }
    }
    r_out = neg ? -static_cast<int32_t>(val) : static_cast<int32_t>(val);
    return true;
}

bool parse_ascii_float(std::string_view p_tok, float &r_out) {
    if (p_tok.empty()) {
        return false;
    }
    size_t i = 0;
    bool neg = false;
    if (p_tok[i] == '-') {
        neg = true;
        ++i;
    } else if (p_tok[i] == '+') {
        ++i;
    }
    if (i >= p_tok.size()) {
        return false;
    }

    double mantissa = 0.0;
    double frac_div = 1.0;
    bool seen_digit = false;
    bool in_frac = false;

    for (; i < p_tok.size(); ++i) {
        const char ch = p_tok[i];
        if (ch >= '0' && ch <= '9') {
            seen_digit = true;
            if (in_frac) {
                frac_div *= 10.0;
                mantissa += static_cast<double>(ch - '0') / frac_div;
            } else {
                mantissa = mantissa * 10.0 + static_cast<double>(ch - '0');
            }
        } else if (ch == '.' && !in_frac) {
            in_frac = true;
        } else if (ch == 'e' || ch == 'E') {
            if (!seen_digit) {
                return false;
            }
            int32_t exp_val = 0;
            if (!parse_ascii_int(p_tok.substr(i + 1), exp_val)) {
                return false;
            }
            mantissa *= std::pow(10.0, static_cast<double>(exp_val));
            break;
        } else {
            return false;
        }
    }

    if (!seen_digit || !std::isfinite(mantissa)) {
        return false;
    }
    r_out = static_cast<float>(neg ? -mantissa : mantissa);
    return std::isfinite(r_out);
}

bool resolve_obj_index(int32_t p_raw, size_t p_count, uint32_t &r_resolved) {
    if (p_raw > 0) {
        const size_t idx = static_cast<size_t>(p_raw - 1);
        if (idx >= p_count) {
            return false;
        }
        r_resolved = static_cast<uint32_t>(idx);
        return true;
    }
    if (p_raw < 0) {
        const int64_t idx = static_cast<int64_t>(p_count) + static_cast<int64_t>(p_raw);
        if (idx < 0 || static_cast<size_t>(idx) >= p_count) {
            return false;
        }
        r_resolved = static_cast<uint32_t>(idx);
        return true;
    }
    return false;
}

} // namespace

godot::Ref<CodecResult> ObjCodec::parse_buffer(
        const godot::PackedByteArray &p_bytes,
        int32_t p_max_vertices,
        int32_t p_max_faces) const {
    godot::Ref<CodecResult> result;
    result.instantiate();

    if (p_bytes.is_empty() || p_max_vertices <= 0 || p_max_faces <= 0) {
        result->set_error(CodecResult::STATUS_EMPTY_BUFFER);
        return result;
    }

    std::string_view text(reinterpret_cast<const char *>(p_bytes.ptr()), static_cast<size_t>(p_bytes.size()));
    // Loại bỏ UTF-8 BOM nếu file xuất từ công cụ Windows.
    if (text.size() >= 3 &&
            static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB &&
            static_cast<unsigned char>(text[2]) == 0xBF) {
        text.remove_prefix(3);
    }

    const int64_t max_texcoords = static_cast<int64_t>(p_max_vertices) * 4;
    std::vector<godot::Vector3> positions;
    std::vector<godot::Vector2> texcoords;
    std::vector<PolyMesh::Loop> loops;
    std::vector<PolyMesh::Face> faces;
    std::vector<uint32_t> face_verts_scratch;

    size_t cursor = 0;
    while (cursor < text.size()) {
        size_t eol = text.find('\n', cursor);
        if (eol == std::string_view::npos) {
            eol = text.size();
        }
        std::string_view line = text.substr(cursor, eol - cursor);
        cursor = eol + 1;

        const size_t hash_pos = line.find('#');
        if (hash_pos != std::string_view::npos) {
            line = line.substr(0, hash_pos);
        }
        line = trim_left(line);
        if (line.empty()) {
            continue;
        }

        const std::string_view cmd = next_token(line);
        if (cmd == "v") {
            if (static_cast<int32_t>(positions.size()) >= p_max_vertices) {
                result->set_error(CodecResult::STATUS_LIMIT_EXCEEDED);
                return result;
            }
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (!parse_ascii_float(next_token(line), x) ||
                    !parse_ascii_float(next_token(line), y) ||
                    !parse_ascii_float(next_token(line), z)) {
                result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                return result;
            }
            positions.emplace_back(x, y, z);
        } else if (cmd == "vt") {
            if (static_cast<int64_t>(texcoords.size()) >= max_texcoords) {
                result->set_error(CodecResult::STATUS_LIMIT_EXCEEDED);
                return result;
            }
            float u = 0.0f;
            float v = 0.0f;
            if (!parse_ascii_float(next_token(line), u) || !parse_ascii_float(next_token(line), v)) {
                result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                return result;
            }
            texcoords.emplace_back(u, 1.0f - v);
        } else if (cmd == "f") {
            if (static_cast<int32_t>(faces.size()) >= p_max_faces) {
                result->set_error(CodecResult::STATUS_LIMIT_EXCEEDED);
                return result;
            }
            const uint32_t loop_start = static_cast<uint32_t>(loops.size());
            uint32_t loop_count = 0;
            face_verts_scratch.clear();

            while (true) {
                const std::string_view tok = next_token(line);
                if (tok.empty()) {
                    break;
                }
                const size_t slash1 = tok.find('/');
                const std::string_view v_str = (slash1 == std::string_view::npos) ? tok : tok.substr(0, slash1);
                int32_t raw_v = 0;
                uint32_t v_idx = 0;
                if (!parse_ascii_int(v_str, raw_v) || !resolve_obj_index(raw_v, positions.size(), v_idx)) {
                    result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                    return result;
                }

                // Chặn mặt suy biến lặp đỉnh.
                if (std::find(face_verts_scratch.begin(), face_verts_scratch.end(), v_idx) != face_verts_scratch.end()) {
                    result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                    return result;
                }
                face_verts_scratch.push_back(v_idx);

                godot::Vector2 uv(0.0f, 0.0f);
                if (slash1 != std::string_view::npos && slash1 + 1 < tok.size()) {
                    const size_t slash2 = tok.find('/', slash1 + 1);
                    if (slash2 != std::string_view::npos && tok.find('/', slash2 + 1) != std::string_view::npos) {
                        result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                        return result;
                    }
                    const std::string_view vt_str = (slash2 == std::string_view::npos)
                            ? tok.substr(slash1 + 1)
                            : tok.substr(slash1 + 1, slash2 - (slash1 + 1));
                    if (!vt_str.empty()) {
                        int32_t raw_vt = 0;
                        uint32_t vt_idx = 0;
                        if (!parse_ascii_int(vt_str, raw_vt) || !resolve_obj_index(raw_vt, texcoords.size(), vt_idx)) {
                            result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                            return result;
                        }
                        uv = texcoords[vt_idx];
                    }
                }

                PolyMesh::Loop lp;
                lp.vertex = v_idx;
                lp.uv = uv;
                loops.push_back(lp);
                ++loop_count;
            }

            if (loop_count < 3) {
                result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
                return result;
            }
            PolyMesh::Face face;
            face.loop_start = loop_start;
            face.loop_count = loop_count;
            faces.push_back(face);
        }
    }

    if (positions.empty() || faces.empty()) {
        result->set_error(CodecResult::STATUS_NO_GEOMETRY);
        return result;
    }

    godot::Ref<PolyMesh> mesh;
    mesh.instantiate();
    if (!mesh->build_from_indexed(std::move(positions), std::move(loops), std::move(faces))) {
        result->set_error(CodecResult::STATUS_MALFORMED_SYNTAX);
        return result;
    }
    result->set_success(mesh);
    return result;
}

void ObjCodec::_bind_methods() {
    godot::ClassDB::bind_method(
            godot::D_METHOD("parse_buffer", "bytes", "max_vertices", "max_faces"),
            &ObjCodec::parse_buffer);
}

} // namespace aoi
