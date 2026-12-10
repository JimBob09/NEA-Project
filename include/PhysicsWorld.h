#pragma once
#include <vector>
#include <memory>
#include "vec.h"
#include "RigidBody.h"

struct Contact {
    RigidBody* a;
    RigidBody* b;
    vec3 normal;
    float depth;
    ContactPoint points[4];
    int pointCount = 0;
};

struct BodyState {
    vec3 position{};
    quat orientation = quat::identity();
    vec3 velocity{};
    vec3 angularVelocity{};
    bool asleep = false;
    float sleepTimer = 0.0f;
};

class PhysicsWorld
{
public:
    RigidBody* createBody();
    void step(float dt);
    const std::vector<Contact>& contacts() const { return m_contacts; }

    void saveState();
    void restoreState();

    vec3 gravity{ 0.0f, -9.81f, 0.0f };

private:
    std::vector<std::unique_ptr<RigidBody>> m_bodies; 
    std::vector<BodyState> m_snapshot;
    std::vector<Contact> m_contacts;
    std::vector<Contact> m_previousContacts;
};
