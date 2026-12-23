#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include "../topology/poly_mesh.h"

namespace aoi {

class CodecResult final : public godot::RefCounted {
    GDCLASS(CodecResult, godot::RefCounted)

public:
    enum Status : int32_t {
        STATUS_OK = 0,
        STATUS_EMPTY_BUFFER = 1,
        STATUS_LIMIT_EXCEEDED = 2,
        STATUS_MALFORMED_SYNTAX = 3,
        STATUS_NO_GEOMETRY = 4,
    };

    bool ok() const { return status_ == STATUS_OK; }
    int32_t status() const { return status_; }
    godot::Ref<PolyMesh> mesh() const { return mesh_; }
    godot::PackedByteArray bytes() const { return bytes_; }

    void set_success(const godot::Ref<PolyMesh> &p_mesh) {
        status_ = STATUS_OK;
        mesh_ = p_mesh;
    }

    void set_export_success(const godot::PackedByteArray &p_bytes) {
        status_ = STATUS_OK;
        bytes_ = p_bytes;
    }

    void set_error(int32_t p_status) {
        status_ = p_status;
        mesh_.unref();
    }

protected:
    static void _bind_methods();

private:
    int32_t status_ = STATUS_EMPTY_BUFFER;
    godot::Ref<PolyMesh> mesh_;
    godot::PackedByteArray bytes_;
};

} // namespace aoi
