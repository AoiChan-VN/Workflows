#pragma once

#include "core/mesh_store.h"

namespace studio {

class Kernel {
public:
	static constexpr const char* CLASS_NAME = "Kernel";
	static constexpr const char* PARENT_NAME = "RefCounted";

	static void register_to_engine();

	MeshStore store;
};

} // namespace studio
