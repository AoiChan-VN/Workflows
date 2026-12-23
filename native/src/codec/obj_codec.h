#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include "codec_result.h"

namespace aoi {

class ObjCodec final : public godot::RefCounted {
    GDCLASS(ObjCodec, godot::RefCounted)

public:
    godot::Ref<CodecResult> parse_buffer(
            const godot::PackedByteArray &p_bytes,
            int32_t p_max_vertices,
            int32_t p_max_faces) const;

protected:
    static void _bind_methods();
};

} // namespace aoi
