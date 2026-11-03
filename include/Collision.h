#pragma once
#include <cmath>
#include <limits>
#include <algorithm>
#include "AABB.h"
#include "OBB.h"

enum CollisionType {
    FACE_A,
    FACE_B,
    EDGE
};

struct Face {
    vec3 centre;
    vec3 normal;
    vec3 u, v;
    float halfU;
    float halfV;
};

struct ContactPoint {
    vec3 pos;
    float depth;
    float normalImpulse = 0.0f;
    float tangentImpulse[2] = { 0.0f, 0.0f };
    float bounce = 0.0f;
};

struct CollisionResult {
    bool hit = false;
    vec3 normal{ 0.0f, 0.0f, 0.0f };
    float depth = 0.0f;
    CollisionType type = CollisionType::FACE_A;
    int axisIndex = -1;
    Face reference{};
    Face incident{};
    ContactPoint contactPoints[4];
    int pointCount = 0;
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

    inline Face getFace(const OBB& box, const mat3& boxAxes, int axis, const vec3& outward)
    {
        int uAxis = (axis + 1) % 3;
        int vAxis = (axis + 2) % 3;
        float sign = (vec3::dot(boxAxes.getCol(axis), outward) > 0.0f) ? 1.0f : -1.0f;

        Face face;
        face.normal = boxAxes.getCol(axis) * sign;
        face.centre = box.centre + face.normal * box.extents[axis];
        face.u = boxAxes.getCol(uAxis);
        face.v = boxAxes.getCol(vAxis);
        face.halfU = box.extents[uAxis];
        face.halfV = box.extents[vAxis];
        return face;
    }

    inline Face getIncidentFace(const OBB& box, const mat3& boxAxes, const vec3& referenceNormal)
    {
        int best = 0;
        float bestDot = 0.0f;
        for (int i = 0; i < 3; i++) {
            float dot = std::abs(vec3::dot(boxAxes.getCol(i), referenceNormal));
            if (dot > bestDot) {
                bestDot = dot;
                best = i;
            }
        }
        return getFace(box, boxAxes, best, -referenceNormal);
    }

    inline int clipPlane(const vec3* input, int inputCount, const vec3& planeNormal, float planeOffset, vec3* output) {
        int outputCount = 0;

        for (int i = 0; i < inputCount; i++) {
            vec3 p1 = input[i];
            vec3 p2 = input[(i + 1) % inputCount];
            
            float dist1 = vec3::dot(planeNormal, p1) - planeOffset;
            float dist2 = vec3::dot(planeNormal, p2) - planeOffset;

            if (dist1 <= 0.0f && dist2 <= 0.0f) {
                output[outputCount++] = p2;
            }
            else if (dist1 <= 0.0f && dist2 > 0.0f) {
                float t = dist1 / (dist1 - dist2);
                output[outputCount++] = p1 + (p2 - p1) * t;
            }
            else if (dist1 > 0.0f && dist2 <= 0.0f) {
                float t = dist1 / (dist1 - dist2);
                output[outputCount++] = p1 + (p2 - p1) * t;
                output[outputCount++] = p2;
            }
        }

        return outputCount;
    }

    inline void getFaceContacts(CollisionResult& result)
    {
        const Face& ref = result.reference;
        const Face& inc = result.incident;

        vec3 polygon[8];
        polygon[0] = inc.centre + inc.u * inc.halfU + inc.v * inc.halfV;
        polygon[1] = inc.centre + inc.u * inc.halfU - inc.v * inc.halfV;
        polygon[2] = inc.centre - inc.u * inc.halfU - inc.v * inc.halfV;
        polygon[3] = inc.centre - inc.u * inc.halfU + inc.v * inc.halfV;
        int count = 4;

        vec3 planeNormals[4] = { ref.u, -ref.u, ref.v, -ref.v };
        float halfSizes[4] = { ref.halfU, ref.halfU, ref.halfV, ref.halfV };

        vec3 clipped[8];
        for (int i = 0; i < 4 && count > 0; i++) {
            float offset = vec3::dot(planeNormals[i], ref.centre) + halfSizes[i];
            count = clipPlane(polygon, count, planeNormals[i], offset, clipped);

            for (int j = 0; j < count; j++) polygon[j] = clipped[j];
        }
        
        ContactPoint candidates[8];
        int candidateCount = 0;
        float refDepth = vec3::dot(ref.normal, ref.centre);
        for (int i = 0; i < count; i++) {
            float depth = refDepth - vec3::dot(ref.normal, polygon[i]); 
            if (depth >= 0.0f) candidates[candidateCount++] = { polygon[i], depth };
        }

        if (candidateCount <= 4) {
            for (int i = 0; i < candidateCount; i++) result.contactPoints[i] = candidates[i];
            result.pointCount = candidateCount;
        } else {
            for (int i = 0; i < 4; i++) result.contactPoints[i] = candidates[i * candidateCount / 4];
            result.pointCount = 4;
        }
    }

    inline void closestPointsOnSegments(const vec3& p1, const vec3& q1, const vec3& p2, const vec3& q2, vec3& closest1, vec3& closest2)
    {
        vec3 d1 = q1 - p1;
        vec3 d2 = q2 - p2;
        vec3 r = p1 - p2;

        float a = vec3::dot(d1, d1);
        float e = vec3::dot(d2, d2);
        float b = vec3::dot(d1, d2);
        float c = vec3::dot(d1, r);
        float f = vec3::dot(d2, r);
        float denom = a * e - b * b;

        float s = (denom > 1e-6f) ? std::clamp((b * f - c * e) / denom, 0.0f, 1.0f) : 0.5f;
        float t = std::clamp((b * s + f) / e, 0.0f, 1.0f);
        s = std::clamp((b * t - c) / a, 0.0f, 1.0f);

        closest1 = p1 + d1 * s;
        closest2 = p2 + d2 * t;
    }

    inline vec3 getEdgeMiddle(const OBB& box, const mat3& boxAxes, int edgeAxis, const vec3& direction)
    {
        vec3 middle = box.centre;
        for (int i = 0; i < 3; i++) {
            if (i == edgeAxis) continue;
            vec3 axis = boxAxes.getCol(i);
            float sign = (vec3::dot(axis, direction) > 0.0f) ? 1.0f : -1.0f;
            middle += axis * box.extents[i] * sign;
        }
        return middle;
    }

    inline void getEdgeContact(const OBB& a, const mat3& axesA, const OBB& b, const mat3& axesB, CollisionResult& result)
    {
        int edgeA = (result.axisIndex - 6) / 3;
        int edgeB = (result.axisIndex - 6) % 3;

        vec3 middleA = getEdgeMiddle(a, axesA, edgeA, result.normal);
        vec3 middleB = getEdgeMiddle(b, axesB, edgeB, -result.normal);
        vec3 halfA = axesA.getCol(edgeA) * a.extents[edgeA];
        vec3 halfB = axesB.getCol(edgeB) * b.extents[edgeB];

        vec3 closestA;
        vec3 closestB;
        closestPointsOnSegments(middleA - halfA, middleA + halfA, middleB - halfB, middleB + halfB, closestA, closestB);

        result.contactPoints[0] = { (closestA + closestB) * 0.5f, result.depth };
        result.pointCount = 1;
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

        float faceDepth = std::numeric_limits<float>::max();
        float edgeDepth = std::numeric_limits<float>::max();
        int faceAxis = -1;
        int edgeAxis = -1;
        vec3 faceNormal{ 0.0f, 0.0f, 0.0f };
        vec3 edgeNormal{ 0.0f, 0.0f, 0.0f };

        for (int i = 0; i < 15; i++) {
            float lengthSq = vec3::dot(axes[i], axes[i]);
            if (lengthSq < 1e-6f) continue;
            vec3 axis = axes[i] / std::sqrt(lengthSq);

            float distance = vec3::dot(d, axis);
            float overlap = projectedRadius(a, axesA, axis)
                          + projectedRadius(b, axesB, axis)
                          - std::abs(distance);

            if (overlap < 0.0f) return {};

            vec3 normal = (distance < 0.0f) ? -axis : axis;

            if (i < 6) {
                if (overlap < faceDepth) {
                    faceDepth = overlap;
                    faceAxis = i;
                    faceNormal = normal;
                }
            } else {
                if (overlap < edgeDepth) {
                    edgeDepth = overlap;
                    edgeAxis = i;
                    edgeNormal = normal;
                }
            }
        }

        CollisionResult result;
        result.hit = true;

        if (edgeAxis != -1 && edgeDepth < faceDepth * 0.95f) {
            result.type = CollisionType::EDGE;
            result.axisIndex = edgeAxis;
            result.normal = edgeNormal;
            result.depth = edgeDepth;
            getEdgeContact(a, axesA, b, axesB, result);
            return result;
        }

        result.axisIndex = faceAxis;
        result.normal = faceNormal;
        result.depth = faceDepth;

        if (faceAxis < 3) {
            result.type = CollisionType::FACE_A;
            result.reference = getFace(a, axesA, faceAxis, result.normal);
            result.incident = getIncidentFace(b, axesB, result.reference.normal);
        } else {
            result.type = CollisionType::FACE_B;
            result.reference = getFace(b, axesB, faceAxis - 3, -result.normal);
            result.incident = getIncidentFace(a, axesA, result.reference.normal);
        }

        getFaceContacts(result);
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
