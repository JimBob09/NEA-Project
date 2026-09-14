#include "../include/PhysicsWorld.h"
#include "../include/Collision.h"
#include <iostream>

struct CollisionPair {
    RigidBody* b1;
    RigidBody* b2;
};

RigidBody* PhysicsWorld::createBody()
{
    m_bodies.push_back(std::make_unique<RigidBody>());
    return m_bodies.back().get();
}

void PhysicsWorld::step(float dt)
{
    // Integration
    for (auto& body : m_bodies)
    {
        if (body->inverseMass > 0.0f)
            body->applyForce(gravity * body->mass);

        body->integrate(dt);
    }

    // Broad Phase
    std::vector<CollisionPair> potentialPairs;

    for (size_t i = 0; i < m_bodies.size(); i++)
    {
        for (size_t j = i + 1; j < m_bodies.size(); ++j)
        {
            RigidBody* b1 = m_bodies[i].get();
            RigidBody* b2 = m_bodies[j].get();

            if (!b1->collider || !b2->collider)
                continue;

            AABB a = b1->collider->getWorldAABB(b1->position, b1->orientation);
            AABB b = b2->collider->getWorldAABB(b2->position, b2->orientation);

            if (Collision::intersects(a, b)) {
                potentialPairs.push_back({ b1, b2 });
            }
        }
    }

    // Narrow Phase

    // Collision Resolution
}
