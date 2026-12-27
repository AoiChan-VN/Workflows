#pragma once

#include "core/mesh_store.h"

namespace studio {

class Kernel {
public:
	static constexpr const char* CLASS_NAME = "Kernel";
	static void register_class_and_methods();

private:
	MeshStore _store;

	static GDExtensionObjectPtr create_instance(void* userdata, GDExtensionBool notify_postinitialize);
	static void free_instance(void* userdata, GDExtensionClassInstancePtr instance);
};

} // namespace studio
