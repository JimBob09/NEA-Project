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
    std::vector<std::unique_ptr<RigidBody>> m_snapshot;
    std::vector<Contact> m_contacts;
    std::vector<Contact> m_previousContacts;
};
