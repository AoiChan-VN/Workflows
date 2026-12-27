#pragma once

#include <cstdint>
#include <glm/vec3.hpp>
#include "core/aoi_bmesh.h"

namespace aoi {

enum class SculptBrush : int32_t {
	DRAW = 0,
	CLAY = 1,
	SMOOTH = 2,
	INFLATE = 3,
	GRAB = 4,
	PINCH = 5,
};

class AoiSculpt {
public:
	static bool apply_brush(
		AoiBMesh& mesh,
		int32_t brush_mode,
		const glm::vec3& local_hit,
		const glm::vec3& local_normal,
		const glm::vec3& local_delta,
		float radius,
		float strength
	);
};

} // namespace aoi
