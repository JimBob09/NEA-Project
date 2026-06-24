#pragma once
#include "Model.h"
#include "Mesh.h"
#include "Texture.h"
#include "Shader.h"
#include "RigidBody.h"
#include "vec.h"
#include "mat4.h"
#include "quat.h"

struct RenderObject {
    Mesh* mesh = nullptr;
    Model* model = nullptr;
    Texture* diffuseMap;
    Texture* specularMap;
    Shader* shader;
    RigidBody* body = nullptr;

    vec3 position;
    quat rotation;
    vec3 scale{ 1.0f, 1.0f, 1.0f };
    vec3 color{ 1.0f, 1.0f, 1.0f };

    mat4 getModelMatrix() const {
        vec3 finalPos = body ? body->position : position;
        quat finalRot = body ? body->orientation : rotation;

        return mat4::translate(finalPos) * mat4::rotate(finalRot) * mat4::scale(scale);
    }
};
