#pragma once
#include <vector>
#include "vec.h"
#include "mat4.h"
#include "Vertex.h"

struct AABB
{
	vec3 min;
	vec3 max;

    std::vector<unsigned int> indices = { 
        // Front Face (using min.z plane)
        0, 3, 7,   0, 7, 5,

        // Back Face (using max.z plane)
        2, 6, 1,   2, 1, 4,

        // Left Face (using min.x plane)
        0, 2, 4,   0, 4, 3,

        // Right Face (using max.x plane)
        5, 7, 1,   5, 1, 6,

        // Top Face (using max.y plane)
        3, 4, 1,   3, 1, 7,

        // Bottom Face (using min.y plane)
        0, 5, 6,   0, 6, 2
    };

    // Using Arvo algorithm
	AABB recalculateAABB(const mat4& model) const
	{
		const float* m = model.data();

		vec3 newMin{ m[12], m[13], m[14] };
		vec3 newMax = newMin;

        for (int row = 0; row < 3; row++)
        {
            for (int col = 0; col < 3; col++)
            {
                float e = m[col * 4 + row];
                float a = e * min[col];
                float b = e * max[col];

                if (a < b) { newMin[row] += a; newMax[row] += b; }
                else { newMin[row] += b; newMax[row] += a; }
            }
        }

        return AABB(newMin, newMax);
	}

    std::vector<Vertex> getVertices() const
    {
        std::vector<Vertex> vertices = {
            { min, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { max, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { vec3{min.x, min.y, max.z}, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { vec3{min.x, max.y, min.z}, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { vec3{min.x, max.y, max.z}, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { vec3{max.x, min.y, min.z}, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { vec3{max.x, min.y, max.z}, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} },
            { vec3{max.x, max.y, min.z}, vec2{0.0f, 0.0f}, vec3{1.0f, 0.0f, 0.0f} }
        };

        return vertices;
    }
};
