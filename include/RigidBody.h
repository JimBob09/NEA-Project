#pragma once
#include "vec.h"
#include "quat.h"

struct RigidBody
{
    // Linear state
    vec3 position{};
    vec3 velocity{};
    vec3 force{};

    // Angular state
    quat orientation = quat::identity();
    vec3 angularVelocity{};
    vec3 torque{};

    float mass = 1.0f;
    float inverseMass = 1.0f;

    void setMass(float m) noexcept;
    void applyForce(const vec3& f) noexcept;
    void applyTorque(const vec3& t) noexcept;
    void clearAccumulators() noexcept;
    void integrate(float dt) noexcept;
    void recalculateAABB();
};