#include "../include/PhysicsWorld.h"
#include "../include/Collision.h"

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

    for (auto& body : m_bodies) {
        body->updateBounds();
        body->colliding = false;
    }

    // Broad Phase
    std::vector<CollisionPair> potentialPairs;

    for (size_t i = 0; i < m_bodies.size(); i++)
    {
        RigidBody* b1 = m_bodies[i].get();
        if (!b1->collider) continue;

        for (size_t j = i + 1; j < m_bodies.size(); ++j)
        {
            RigidBody* b2 = m_bodies[j].get();
            if (!b2->collider) continue;

            if (Collision::intersects(b1->worldAABB, b2->worldAABB)) {
                potentialPairs.push_back({ b1, b2 });
            }
        }
    }

    // Narrow Phase
    m_contacts.clear();

    for (const CollisionPair& pair : potentialPairs)
    {
        CollisionResult result = Collision::collide(pair.b1->worldOBB, pair.b2->worldOBB);
        if (!result.hit) continue;

        pair.b1->colliding = true;
        pair.b2->colliding = true;
        m_contacts.push_back({ pair.b1, pair.b2, result.normal, result.depth });
    }

    // Collision Resolution
}
