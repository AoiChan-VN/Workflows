#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "codec/codec_result.h"
#include "codec/obj_codec.h"
#include "topology/mesh_metrics.h"
#include "topology/pick_hit.h"
#include "topology/poly_mesh.h"
#include "topology/surface_buffers.h"

void initialize_aoistudio_module(godot::ModuleInitializationLevel p_level) {
    if (p_level != godot::MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    GDREGISTER_CLASS(aoi::MeshMetrics);
    GDREGISTER_CLASS(aoi::SurfaceBuffers);
    GDREGISTER_CLASS(aoi::PickHit);
    GDREGISTER_CLASS(aoi::PolyMesh);
    GDREGISTER_CLASS(aoi::CodecResult);
    GDREGISTER_CLASS(aoi::ObjCodec);
}

void uninitialize_aoistudio_module(godot::ModuleInitializationLevel p_level) {
    if (p_level != godot::MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT aoistudio_library_init(
        GDExtensionInterfaceGetProcAddress p_get_proc_address,
        const GDExtensionClassLibraryPtr p_library,
        GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_aoistudio_module);
    init_obj.register_terminator(uninitialize_aoistudio_module);
    init_obj.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}
