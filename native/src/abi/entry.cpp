#include "abi/gdext.h"
#include "abi/kernel.h"

#if defined(_WIN32)
#define AOI_EXPORT __declspec(dllexport)
#else
#define AOI_EXPORT __attribute__((visibility("default")))
#endif

namespace {

void initialize_module(void*, GDExtensionInitializationLevel level) {
	if (level == GDEXTENSION_INITIALIZATION_SCENE) {
		studio::Kernel::register_class_and_methods();
	}
}

void uninitialize_module(void*, GDExtensionInitializationLevel) {}

} // namespace

extern "C" {

AOI_EXPORT GDExtensionBool aoi_library_init(
	GDExtensionInterfaceGetProcAddress p_get_proc_address,
	GDExtensionClassLibraryPtr p_library,
	GDExtensionInitialization* r_initialization
) {
	if (!r_initialization || !gdext::init(p_get_proc_address, p_library)) {
		return 0;
	}
	r_initialization->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
	r_initialization->userdata = nullptr;
	r_initialization->initialize = initialize_module;
	r_initialization->deinitialize = uninitialize_module;
	return 1;
}

} // extern "C"
