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

        Contact contact{ pair.b1, pair.b2, result.normal, result.depth };
        contact.pointCount = result.pointCount;
        for (int i = 0; i < result.pointCount; i++) {
            contact.points[i] = result.contactPoints[i];
        }
        m_contacts.push_back(contact);
    }

    // Collision Resolution
    for (const Contact& contact : m_contacts) {
        float sum = contact.a->inverseMass + contact.b->inverseMass;
        if (sum == 0) continue;

        contact.a->position -= contact.normal * (std::max(contact.depth - 0.005f, 0.0f) * 0.8f) * (contact.a->inverseMass / sum);
        contact.b->position += contact.normal * (std::max(contact.depth - 0.005f, 0.0f) * 0.8f) * (contact.b->inverseMass / sum);
        
    }

    for (int i = 0; i < 8; i++) {
        for (const Contact& contact : m_contacts) {
            float sum = contact.a->inverseMass + contact.b->inverseMass;
            if (sum == 0) continue;

            float speedDif = vec3::dot(contact.b->velocity - contact.a->velocity, contact.normal);
            if (speedDif > 0) continue;
            
            float normalImpulse = (-(1 + std::min(contact.a->restitution, contact.b->restitution)) * speedDif) / sum;
            contact.a->velocity -= normalImpulse * contact.normal * contact.a->inverseMass;
            contact.b->velocity += normalImpulse * contact.normal * contact.b->inverseMass;

            vec3 relV = contact.b->velocity - contact.a->velocity;
            vec3 tangent = relV - (vec3::dot(relV, contact.normal) * contact.normal);

            if (tangent.length() < 1e-4) continue;
            tangent = tangent.normalise();

            float tangentImpulse = -vec3::dot(relV, tangent) / sum;
            float staticFriction = sqrt(contact.a->staticFriction * contact.b->staticFriction);
            float dynamicFriction = sqrt(contact.a->dynamicFriction * contact.b->dynamicFriction);

            if (std::fabs(tangentImpulse) > staticFriction * normalImpulse) tangentImpulse = -dynamicFriction * normalImpulse; 

            contact.a->velocity -= tangentImpulse * tangent * contact.a->inverseMass;
            contact.b->velocity += tangentImpulse * tangent * contact.b->inverseMass;
        }
    }
}
