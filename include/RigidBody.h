#pragma once
#include <memory>
#include "vec.h"
#include "quat.h"
#include "OBB.h"
#include "Collision.h"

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
    mat3 localInverseInertiaTensor = mat3::identity();
    mat3 worldInverseInertiaTensor = mat3::identity();

    // Mass
    float mass = 1.0f;
    float inverseMass = 1.0f;

    float linearDamping = 0.99f;
    float angularDamping = 0.99f;
    float restitution = 0.3f;

    float staticFriction = 0.6f;
    float dynamicFriction = 0.4f;

    std::unique_ptr<Collider> collider;
    bool colliding = false;

    bool asleep = false;
    float sleepTimer = 0.0f;

    OBB worldOBB;
    AABB worldAABB;
    
    void updateBounds();
    void setMass(float m) noexcept;
    void applyForce(const vec3& f) noexcept;
    void applyTorque(const vec3& t) noexcept;
    void clearAccumulators() noexcept;
    void wake() noexcept;
    void integrate(float dt) noexcept;
};
