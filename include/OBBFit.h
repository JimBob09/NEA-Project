#pragma once
#include <vector>
#include <limits>
#include <algorithm>
#include "OBB.h"
#include "AABB.h"
#include "mat.h"

inline OBB fitOBB(const std::vector<vec3>& positions, const AABB& localAABB)
{
	OBB fallback = OBB::fromAABB(localAABB);
	if (positions.size() < 3) return fallback;

	vec3 mean{ 0.0f, 0.0f, 0.0f };
	for (const auto& p : positions) mean += p;
	mean /= static_cast<float>(positions.size());

	std::vector<vec3> centred;
	centred.reserve(positions.size());
	for (const auto& p : positions) centred.push_back(p - mean);

	mat3 covariance = mat3::covariance(centred);
	mat3 eigenvectors = mat3::getEigenvectors(covariance);

	vec3 axis0 = eigenvectors.getCol(0);
	vec3 axis1 = eigenvectors.getCol(1);
	vec3 axis2 = eigenvectors.getCol(2);

	float big = std::numeric_limits<float>::max();
	vec3 min{ big, big, big };
	vec3 max{ -big, -big, -big };

	for (const auto& p : centred) {
		vec3 proj{ vec3::dot(p, axis0), vec3::dot(p, axis1), vec3::dot(p, axis2) };
		min = vec3::min(min, proj);
		max = vec3::max(max, proj);
	}

	vec3 extents = (max - min) * 0.5f;
	for (int i = 0; i < 3; i++)
		extents[i] = std::max(extents[i], 0.0001f);

	vec3 mid = (max + min) * 0.5f;
	vec3 centre = mean + axis0 * mid.x + axis1 * mid.y + axis2 * mid.z;

	OBB fitted{ centre, extents, quat::matToQuat(eigenvectors) };

	for (int i = 0; i < 3; i++)
		fallback.extents[i] = std::max(fallback.extents[i], 0.0001f);

	return (fallback.volume() <= fitted.volume() * 1.0001f) ? fallback : fitted;
}
