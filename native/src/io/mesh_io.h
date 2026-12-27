#pragma once

#include <cstdint>
#include <string>
#include "core/aoi_bmesh.h"

namespace aoi {

class AoiMeshIO {
public:
	static bool parse_obj_from_memory(const std::string& obj_text, AoiBMesh& out_mesh);
	static std::string serialize_obj_to_memory(const AoiBMesh& mesh);
	static bool optimize_mesh_topology(AoiBMesh& mesh);
};

} // namespace aoi
