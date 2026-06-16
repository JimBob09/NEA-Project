#pragma once
#include <string>
#include <vector>
#include <memory>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include "Mesh.h"
#include "Shader.h"
#include "Texture.h"

class Model {
public:
    Model(const std::string& path);
    void draw(Shader* shader);

private:
    void processNode(aiNode* node, const aiScene* scene);
    void processMesh(aiMesh* mesh, const aiScene* scene);

    std::unique_ptr<Texture> loadMaterialTexture(aiMaterial* mat, aiTextureType type);

    std::vector<std::unique_ptr<Mesh>> m_meshes;
    std::string m_directory;
};
