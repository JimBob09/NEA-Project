#pragma once
#include <cmath>
#include <limits>
#include "AABB.h"
#include "OBB.h"

struct CollisionResult {
    bool hit = false;
    vec3 normal{ 0.0f, 0.0f, 0.0f };
    float depth = 0.0f;
};

namespace Collision {
    inline bool intersects(const AABB& a, const AABB& b)
    {
        return a.min.x <= b.max.x && a.max.x >= b.min.x &&
               a.min.y <= b.max.y && a.max.y >= b.min.y &&
               a.min.z <= b.max.z && a.max.z >= b.min.z;
    }

    /*
    bool intersects(const AABB& a, const Sphere& s)
    {

    }

    bool intersects(const Sphere& a, const Sphere& b)
    {

    }
    */

    inline float projectedRadius(const OBB& box, const mat3& boxAxes, const vec3& axis)
    {
        return box.extents.x * std::abs(vec3::dot(boxAxes.getCol(0), axis))
             + box.extents.y * std::abs(vec3::dot(boxAxes.getCol(1), axis))
             + box.extents.z * std::abs(vec3::dot(boxAxes.getCol(2), axis));
    }

    inline CollisionResult collide(const OBB& a, const OBB& b)
    {
        const mat3 axesA = a.axes();
        const mat3 axesB = b.axes();
        const vec3 d = b.centre - a.centre;

        vec3 axes[15];
        int count = 0;
        for (int i = 0; i < 3; i++) axes[count++] = axesA.getCol(i);
        for (int i = 0; i < 3; i++) axes[count++] = axesB.getCol(i);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                axes[count++] = cross(axesA.getCol(i), axesB.getCol(j));
            }
        }

        CollisionResult result;
        result.depth = std::numeric_limits<float>::max();

        for (vec3 axis : axes) {
            float lengthSq = vec3::dot(axis, axis);
            if (lengthSq < 1e-6f) continue;
            axis = axis / std::sqrt(lengthSq);

            float distance = vec3::dot(d, axis);
            float overlap = projectedRadius(a, axesA, axis)
                          + projectedRadius(b, axesB, axis)
                          - std::abs(distance);

            if (overlap < 0.0f) return {};

            if (overlap < result.depth) {
                result.depth = overlap;
                result.normal = (distance < 0.0f) ? -axis : axis;
            }
        }

        result.hit = true;
        return result;
    }
}

enum class ShapeType {
    Box /*,
    Sphere */
};

struct Collider {
    ShapeType type = ShapeType::Box;
    OBB localOBB;

    OBB getWorldOBB(const vec3& pos, const quat& rot) const
    {
        quat r = rot.normalise();
        return OBB{
            pos + quat::rotate(r, localOBB.centre),
            localOBB.extents,
            (r * localOBB.orientation).normalise()
        };
    }
};
