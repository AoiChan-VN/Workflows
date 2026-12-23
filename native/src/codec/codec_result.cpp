#include "codec_result.h"

#include <godot_cpp/core/class_db.hpp>

namespace aoi {

void CodecResult::_bind_methods() {
    BIND_ENUM_CONSTANT(STATUS_OK);
    BIND_ENUM_CONSTANT(STATUS_EMPTY_BUFFER);
    BIND_ENUM_CONSTANT(STATUS_LIMIT_EXCEEDED);
    BIND_ENUM_CONSTANT(STATUS_MALFORMED_SYNTAX);
    BIND_ENUM_CONSTANT(STATUS_NO_GEOMETRY);

    godot::ClassDB::bind_method(godot::D_METHOD("get_ok"), &CodecResult::ok);
    godot::ClassDB::bind_method(godot::D_METHOD("get_status"), &CodecResult::status);
    godot::ClassDB::bind_method(godot::D_METHOD("get_mesh"), &CodecResult::mesh);
    godot::ClassDB::bind_method(godot::D_METHOD("get_bytes"), &CodecResult::bytes);

    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::BOOL, "ok"), "", "get_ok");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT, "status"), "", "get_status");
    ADD_PROPERTY(
            godot::PropertyInfo(godot::Variant::OBJECT, "mesh", godot::PROPERTY_HINT_RESOURCE_TYPE, "PolyMesh"),
            "",
            "get_mesh");
    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::PACKED_BYTE_ARRAY, "bytes"), "", "get_bytes");
}

} // namespace aoi

VARIANT_ENUM_CAST(aoi::CodecResult::Status);
