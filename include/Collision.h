#pragma once
#include "AABB.h"
#include <iostream>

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
}

struct ColliderAABB {
    AABB localAABB;

    AABB getWorldAABB(const vec3& pos, const quat& rot) const {
        mat4 model = mat4::translate(pos) * mat4::rotate(rot);
        return localAABB.recalculateAABB(model);
    }
};