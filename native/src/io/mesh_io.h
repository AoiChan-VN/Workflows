#pragma once

#include <string>
#include "core/bmesh.h"

namespace studio {

class MeshIO {
public:
	static bool parse_obj_from_memory(const std::string& obj_text, BMesh& out_mesh);
	static std::string serialize_obj_to_memory(const BMesh& mesh);
	static bool optimize_mesh_topology(BMesh& mesh);
};

} // namespace studio
