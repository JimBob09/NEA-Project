#include <vector>
#include "../include/PhysicsWorld.h"
#include "../include/Collision.h"

struct CollisionPair {
    RigidBody* b1;
    RigidBody* b2;
};

static bool isActive(const RigidBody* body)
{
    return body->inverseMass > 0.0f && !body->asleep;
}

static float activeInverseMass(const RigidBody* body)
{
    return isActive(body) ? body->inverseMass : 0.0f;
}

static mat3 activeInverseInertia(const RigidBody* body)
{
    return isActive(body) ? body->worldInverseInertiaTensor : mat3::zero();
}

static void tangentBasis(const vec3& n, vec3& t1, vec3& t2)
{
    if (std::abs(n.x) >= 0.57735f) t1 = vec3{ n.y, -n.x, 0.0f }.normalise();
    else t1 = vec3{ 0.0f, n.z, -n.y }.normalise();
    t2 = cross(n, t1);
}

static vec3 relativeVelocity(const RigidBody* a, const RigidBody* b, const vec3& rA, const vec3& rB)
{
    return (b->velocity + cross(b->angularVelocity, rB)) - (a->velocity + cross(a->angularVelocity, rA));
}

static float denominator(const RigidBody* a, const RigidBody* b, const vec3& rA, const vec3& rB, const vec3& dir)
{
    return activeInverseMass(a) + activeInverseMass(b)
         + vec3::dot(dir, cross(activeInverseInertia(a) * cross(rA, dir), rA)
                        + cross(activeInverseInertia(b) * cross(rB, dir), rB));
}

static void applyImpulse(RigidBody* a, RigidBody* b, const vec3& rA, const vec3& rB, const vec3& J)
{
    if (isActive(a)) {
        a->velocity -= J * a->inverseMass;
        a->angularVelocity -= a->worldInverseInertiaTensor * cross(rA, J);
    }
    if (isActive(b)) {
        b->velocity += J * b->inverseMass;
        b->angularVelocity += b->worldInverseInertiaTensor * cross(rB, J);
    }
}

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
        if (isActive(body.get()))
            body->force += gravity * body->mass;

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

    bool woke = true;
    while (woke) {
        woke = false;
        for (Contact& contact : m_contacts) {
            if (isActive(contact.a) && contact.b->asleep) { contact.b->wake(); woke = true; }
            if (isActive(contact.b) && contact.a->asleep) { contact.a->wake(); woke = true; }
        }
    }

    for (Contact& contact : m_contacts) {
        for (const Contact& previous : m_previousContacts) {
            if (previous.a != contact.a || previous.b != contact.b) continue;

            for (int p = 0; p < contact.pointCount; p++) {
                for (int q = 0; q < previous.pointCount; q++) {
                    vec3 offset = contact.points[p].pos - previous.points[q].pos;
                    if (vec3::dot(offset, offset) < 0.0004f) {
                        contact.points[p].normalImpulse = previous.points[q].normalImpulse;
                        contact.points[p].tangentImpulse[0] = previous.points[q].tangentImpulse[0];
                        contact.points[p].tangentImpulse[1] = previous.points[q].tangentImpulse[1];
                        break;
                    }
                }
            }
            break;
        }
    }

    // Collision Resolution
    for (Contact& contact : m_contacts) {
        RigidBody* a = contact.a;
        RigidBody* b = contact.b;
        if (!isActive(a) && !isActive(b)) continue;

        float sum = activeInverseMass(a) + activeInverseMass(b);
        a->position -= contact.normal * (std::max(contact.depth - 0.005f, 0.0f) * 0.8f) * (activeInverseMass(a) / sum);
        b->position += contact.normal * (std::max(contact.depth - 0.005f, 0.0f) * 0.8f) * (activeInverseMass(b) / sum);

        const vec3& n = contact.normal;
        vec3 tangents[2];
        tangentBasis(n, tangents[0], tangents[1]);
        float restitution = std::min(a->restitution, b->restitution);

        for (int p = 0; p < contact.pointCount; p++) {
            ContactPoint& point = contact.points[p];
            vec3 rA = point.pos - a->position;
            vec3 rB = point.pos - b->position;

            float speedDif = vec3::dot(relativeVelocity(a, b, rA, rB), n);
            point.bounce = (speedDif < -1.0f) ? -restitution * speedDif : 0.0f;

            vec3 J = n * point.normalImpulse + tangents[0] * point.tangentImpulse[0] + tangents[1] * point.tangentImpulse[1];
            applyImpulse(a, b, rA, rB, J);
        }
    }

    for (int i = 0; i < 10; i++) {
        for (Contact& contact : m_contacts) {
            RigidBody* a = contact.a;
            RigidBody* b = contact.b;
            if (!isActive(a) && !isActive(b)) continue;

            const vec3& n = contact.normal;
            vec3 tangents[2];
            tangentBasis(n, tangents[0], tangents[1]);
            float friction = sqrt(a->staticFriction * b->staticFriction);

            for (int p = 0; p < contact.pointCount; p++) {
                ContactPoint& point = contact.points[p];
                vec3 rA = point.pos - a->position;
                vec3 rB = point.pos - b->position;

                float speedDif = vec3::dot(relativeVelocity(a, b, rA, rB), n);
                float normalImpulse = (point.bounce - speedDif) / denominator(a, b, rA, rB, n);

                float oldNormal = point.normalImpulse;
                point.normalImpulse = std::max(oldNormal + normalImpulse, 0.0f);
                applyImpulse(a, b, rA, rB, n * (point.normalImpulse - oldNormal));

                float maxFriction = friction * point.normalImpulse;
                for (int k = 0; k < 2; k++) {
                    float slide = vec3::dot(relativeVelocity(a, b, rA, rB), tangents[k]);
                    float tangentImpulse = -slide / denominator(a, b, rA, rB, tangents[k]);

                    float oldTangent = point.tangentImpulse[k];
                    point.tangentImpulse[k] = std::clamp(oldTangent + tangentImpulse, -maxFriction, maxFriction);
                    applyImpulse(a, b, rA, rB, tangents[k] * (point.tangentImpulse[k] - oldTangent));
                }
            }
        }
    }

    m_previousContacts = m_contacts;

    for (auto& body : m_bodies) {
        if (!isActive(body.get())) continue;

        bool still = vec3::dot(body->velocity, body->velocity) < 0.0025f
                  && vec3::dot(body->angularVelocity, body->angularVelocity) < 0.0025f;
        body->sleepTimer = still ? body->sleepTimer + dt : 0.0f;
    }

    bool blocked = true;
    while (blocked) {
        blocked = false;
        for (const Contact& contact : m_contacts) {
            if (!isActive(contact.a) || !isActive(contact.b)) continue;

            if (contact.a->sleepTimer <= 0.5f && contact.b->sleepTimer > 0.5f) { contact.b->sleepTimer = 0.5f; blocked = true; }
            if (contact.b->sleepTimer <= 0.5f && contact.a->sleepTimer > 0.5f) { contact.a->sleepTimer = 0.5f; blocked = true; }
        }
    }

    for (auto& body : m_bodies) {
        if (isActive(body.get()) && body->sleepTimer > 0.5f) {
            body->asleep = true;
            body->velocity = vec3{ 0.0f, 0.0f, 0.0f };
            body->angularVelocity = vec3{ 0.0f, 0.0f, 0.0f };
        }
    }
}

void PhysicsWorld::saveState()
{
    m_snapshot.clear();
    for (size_t i = 0; i < m_bodies.size(); i++) {
        BodyState bodyState;
        bodyState.position = m_bodies[i]->position;
        bodyState.orientation = m_bodies[i]->orientation;
        bodyState.velocity = m_bodies[i]->velocity;
        bodyState.angularVelocity = m_bodies[i]->angularVelocity;
        bodyState.asleep = m_bodies[i]->asleep;
        bodyState.sleepTimer = m_bodies[i]->sleepTimer;
        m_snapshot.push_back(bodyState);
    }
}

void PhysicsWorld::restoreState()
{
    for (size_t i = 0; i < m_bodies.size(); i++) {
        m_bodies[i]->position = m_snapshot[i].position;
        m_bodies[i]->orientation = m_snapshot[i].orientation;
        m_bodies[i]->velocity = m_snapshot[i].velocity;
        m_bodies[i]->angularVelocity = m_snapshot[i].angularVelocity;
        m_bodies[i]->asleep = m_snapshot[i].asleep;
        m_bodies[i]->sleepTimer = m_snapshot[i].sleepTimer;

        m_bodies[i]->force = vec3{};
        m_bodies[i]->torque = vec3{};

        m_bodies[i]->updateBounds();
    }

    m_contacts.clear();
    m_previousContacts.clear();
}
