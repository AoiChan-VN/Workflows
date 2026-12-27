#pragma once

#include <cstdint>
#include <vector>
#include "core/bmesh.h"

namespace studio {

class Modeling {
public:
	static bool extrude_faces(BMesh& mesh, const std::vector<int32_t>& face_indices, float distance);
	static bool inset_faces(BMesh& mesh, const std::vector<int32_t>& face_indices, float thickness, float depth);
	static bool subdivide_catmull_clark(BMesh& mesh, int32_t levels);
	static int32_t weld_vertices_by_distance(BMesh& mesh, float threshold);
};

} // namespace studio
