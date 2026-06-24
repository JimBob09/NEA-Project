#include "../include/PhysicsWorld.h"

RigidBody* PhysicsWorld::createBody()
{
    m_bodies.push_back(std::make_unique<RigidBody>());
    return m_bodies.back().get();
}

void PhysicsWorld::step(float dt)
{
    for (auto& body : m_bodies)
    {
        if (body->inverseMass > 0.0f)
            body->applyForce(gravity * body->mass);

        body->integrate(dt);
    }
}
