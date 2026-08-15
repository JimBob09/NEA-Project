#pragma once
#include "Model.h"
#include "Mesh.h"
#include "Texture.h"
#include "Shader.h"
#include "RigidBody.h"
#include "vec.h"
#include "mat4.h"
#include "quat.h"

struct Transform {
    vec3 position{ 0.0f, 0.0f, 0.0f };
    quat rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
    vec3 scale{ 1.0f, 1.0f, 1.0f };

    mat4 getMatrix() const { return mat4::translate(position) * mat4::rotate(rotation) * mat4::scale(scale); }
};

struct RenderObject {
    Mesh* mesh = nullptr;
    Model* model = nullptr;
    Texture* diffuseMap;
    Texture* specularMap;
    Shader* shader;
    RigidBody* body = nullptr;

    Transform transform;
    vec3 color{ 1.0f, 1.0f, 1.0f };

    mat4 getModelMatrix() const {
        if (body != nullptr) {
            return mat4::translate(body->position) * mat4::rotate(body->orientation) * mat4::scale(transform.scale);
        }
        return transform.getMatrix();
    }
};
