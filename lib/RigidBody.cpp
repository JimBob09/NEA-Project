#include "../include/RigidBody.h"

void RigidBody::updateBounds()
{
    if (!collider) return;
	worldOBB = collider->getWorldOBB(position, orientation);
	worldAABB = worldOBB.toAABB();

    mat3 R = quat::quatToMat(orientation * collider->localOBB.orientation);
    worldInverseInertiaTensor = R * localInverseInertiaTensor * R.transpose(); 
}

void RigidBody::setMass(float m) noexcept 
{
	mass = m;
	inverseMass = (m > 0.0f) ? 1.0f / m : 0.0f;
    if (!collider) return;

    localInverseInertiaTensor.at(0, 0) = 3.0f * inverseMass / (collider->localOBB.extents.y * collider->localOBB.extents.y + collider->localOBB.extents.z * collider->localOBB.extents.z);
    localInverseInertiaTensor.at(1, 1) = 3.0f * inverseMass / (collider->localOBB.extents.x * collider->localOBB.extents.x + collider->localOBB.extents.z * collider->localOBB.extents.z);
    localInverseInertiaTensor.at(2, 2) = 3.0f * inverseMass / (collider->localOBB.extents.x * collider->localOBB.extents.x + collider->localOBB.extents.y * collider->localOBB.extents.y);

}

void RigidBody::applyForce(const vec3& f) noexcept
{
	force += f;
	wake();
}

void RigidBody::applyTorque(const vec3& t) noexcept
{
	torque += t;
	wake();
}

void RigidBody::wake() noexcept
{
	asleep = false;
	sleepTimer = 0.0f;
}

void RigidBody::clearAccumulators() noexcept 
{
	force = vec3{};
	torque = vec3{};
}

void RigidBody::integrate(float dt) noexcept
{
	if (inverseMass > 0.0f && !asleep)
	{
        // Linear
		vec3 acceleration = force * inverseMass;
		velocity += acceleration * dt;
		velocity *= std::pow(linearDamping, dt * 60.0f);
		position += velocity * dt;

        // Rotational
        vec3 angularAcceleration = worldInverseInertiaTensor * torque;
        angularVelocity += angularAcceleration * dt;
		angularVelocity *= std::pow(angularDamping, dt * 60.0f);

        quat q{0, angularVelocity.x, angularVelocity.y, angularVelocity.z};
        orientation += q * orientation * 0.5f * dt;
        orientation = orientation.normalise();
	}

	clearAccumulators();
}
