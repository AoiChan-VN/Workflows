#include "abi/gdext.h"
#include "abi/kernel.h"

#if defined(_WIN32)
#define AOI_EXPORT __declspec(dllexport)
#else
#define AOI_EXPORT __attribute__((visibility("default")))
#endif

namespace {

void on_initialize(void* /*userdata*/, GDExtensionInitializationLevel level) {
	if (level == GDEXTENSION_INITIALIZATION_SCENE) {
		studio::Kernel::register_to_engine();
	}
}

void on_deinitialize(void* /*userdata*/, GDExtensionInitializationLevel /*level*/) {}

} // namespace

extern "C" {

AOI_EXPORT GDExtensionBool aoi_library_init(
	GDExtensionInterfaceGetProcAddress p_get_proc_address,
	GDExtensionClassLibraryPtr p_library,
	GDExtensionInitialization* r_initialization
) {
	if (!p_get_proc_address || !p_library || !r_initialization) {
		return 0;
	}
	if (!gdext::init(p_get_proc_address, p_library)) {
		return 0;
	}
	r_initialization->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
	r_initialization->userdata = nullptr;
	r_initialization->initialize = on_initialize;
	r_initialization->deinitialize = on_deinitialize;
	return 1;
}

} // extern "C"
