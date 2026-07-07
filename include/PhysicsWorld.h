#pragma once
#include <vector>
#include <memory>
#include "vec.h"
#include "RigidBody.h"

class PhysicsWorld
{
public:
    RigidBody* createBody();
    void step(float dt);

    vec3 gravity{ 0.0f, 0.0f, 0.0f };

private:
    std::vector<std::unique_ptr<RigidBody>> m_bodies; 
};