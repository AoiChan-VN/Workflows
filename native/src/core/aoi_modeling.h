#pragma once

#include <cstdint>
#include <vector>
#include "core/aoi_bmesh.h"

namespace aoi {

class AoiModeling {
public:
	static bool extrude_faces(AoiBMesh& mesh, const std::vector<int32_t>& face_indices, float distance);
	static bool inset_faces(AoiBMesh& mesh, const std::vector<int32_t>& face_indices, float thickness, float depth);
	static bool subdivide_catmull_clark(AoiBMesh& mesh, int32_t levels);
	static int32_t weld_vertices_by_distance(AoiBMesh& mesh, float threshold);
};

} // namespace aoi
