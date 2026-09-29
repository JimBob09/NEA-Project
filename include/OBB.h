#pragma once
#include "vec.h"
#include "quat.h"
#include "mat.h"
#include "AABB.h"

struct OBB {
	vec3 centre;
	vec3 extents;
	quat orientation;

    float volume() const { return 8.0f * extents.x * extents.y * extents.z; }

	mat3 axes() const { return quat::quatToMat(orientation); }

	static OBB fromAABB(const AABB& box)
	{
		return OBB{ (box.min + box.max) * 0.5f, (box.max - box.min) * 0.5f, quat::identity() };
	}

	AABB toAABB() const
	{
		mat3 r = axes();
		vec3 half = r.getCol(0).abs() * extents.x
		          + r.getCol(1).abs() * extents.y
		          + r.getCol(2).abs() * extents.z;
		return AABB{ centre - half, centre + half };
	}
};
