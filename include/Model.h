#pragma once
#include <string>
#include <vector>
#include <memory>
#include <assimp/scene.h>
#include <limits>
#include "Mesh.h"
#include "Shader.h"
#include "Texture.h"

class Model {
public:
    Model(const std::string& path);
    void draw(const Shader* shader);

    const AABB& GetLocalAABB() const { return m_localAABB; }

private:
    void processNode(aiNode* node, const aiScene* scene);
    void processMesh(aiMesh* mesh, const aiScene* scene);

    std::unique_ptr<Texture> loadMaterialTexture(const aiMaterial* mat, aiTextureType type);

    std::vector<std::unique_ptr<Mesh>> m_meshes;
    std::string m_directory;

    AABB m_localAABB;

    float max = std::numeric_limits<float>::max();
    float min = -std::numeric_limits<float>::max();

    vec3 m_minBounds = vec3{ max, max, max };
    vec3 m_maxBounds = vec3{ min, min, min };
};
