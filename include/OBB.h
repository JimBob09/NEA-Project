#pragma once
#include "vec.h"
#include "quat.h"

struct OBB {
	vec3 centre;
	vec3 extents;
	quat orientation;
};
