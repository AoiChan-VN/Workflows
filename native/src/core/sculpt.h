#pragma once

#include <cstdint>
#include "core/bmesh.h"

namespace studio {

enum class SculptBrush : int32_t {
	DRAW = 0,
	CLAY = 1,
	SMOOTH = 2,
	INFLATE = 3,
	GRAB = 4,
	PINCH = 5,
};

class Sculpt {
public:
	static bool apply_brush(
		BMesh& mesh,
		int32_t brush_mode,
		const Vec3& local_hit,
		const Vec3& local_normal,
		const Vec3& local_delta,
		float radius,
		float strength
	);
};

} // namespace studio
