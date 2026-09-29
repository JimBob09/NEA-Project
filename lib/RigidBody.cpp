#include "../include/RigidBody.h"

void RigidBody::updateBounds()
{
    if (!collider) return;
	worldOBB = collider->getWorldOBB(position, orientation);
	worldAABB = worldOBB.toAABB();
}

void RigidBody::setMass(float m) noexcept 
{
	mass = m;
	inverseMass = (m > 0.0f) ? 1.0f / m : 0.0f;
}

void RigidBody::applyForce(const vec3& f) noexcept 
{
	force += f;
}

void RigidBody::applyTorque(const vec3& t) noexcept
{
	torque += t;
}

void RigidBody::clearAccumulators() noexcept 
{
	force = vec3{};
	torque = vec3{};
}

void RigidBody::integrate(float dt) noexcept
{
	if (inverseMass > 0.0f)
	{
		vec3 acceleration = force * inverseMass;
		velocity += acceleration * dt;
		velocity *= std::pow(linearDamping, dt * 60.0f);
		position += velocity * dt;
	}

	clearAccumulators();
}
