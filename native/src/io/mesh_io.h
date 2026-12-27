#pragma once

#include <string>
#include "core/bmesh.h"

namespace studio {

class MeshIO {
public:
	static bool parse_obj(const std::string& obj_text, BMesh& out_mesh);
	static std::string serialize_obj(const BMesh& mesh);
	static bool optimize_cache(BMesh& mesh);
};

} // namespace studio
