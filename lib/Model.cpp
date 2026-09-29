#include <iostream>
#include <filesystem>
#include <memory>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "../include/Model.h"
#include "../include/Mesh.h"
#include "../include/Texture.h"
#include "../include/Shader.h"
#include "../include/OBBFit.h"

Model::Model(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path,
        aiProcess_Triangulate |
        aiProcess_JoinIdenticalVertices |
        aiProcess_SortByPType);

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cerr << "Failed to load model: " << importer.GetErrorString() << "\n";
        return;
    }

    m_directory = std::filesystem::path(path).parent_path().string();
    processNode(scene->mRootNode, scene);

    m_localAABB = AABB{ m_minBounds, m_maxBounds };
    m_localOBB = fitOBB(m_positions, m_localAABB);
    m_positions.clear();
}

void Model::processNode(aiNode* node, const aiScene* scene) {
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        processMesh(mesh, scene);
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++) {
        processNode(node->mChildren[i], scene);
    }
}

void Model::processMesh(aiMesh* mesh, const aiScene* scene) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;

        // Positions
        vertex.position = vec3{ mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };
        m_positions.push_back(vertex.position);

        // Extremes for AABB
        if (vertex.position.x < m_minBounds.x) m_minBounds.x = vertex.position.x;
        if (vertex.position.y < m_minBounds.y) m_minBounds.y = vertex.position.y;
        if (vertex.position.z < m_minBounds.z) m_minBounds.z = vertex.position.z;

        if (vertex.position.x > m_maxBounds.x) m_maxBounds.x = vertex.position.x;
        if (vertex.position.y > m_maxBounds.y) m_maxBounds.y = vertex.position.y;
        if (vertex.position.z > m_maxBounds.z) m_maxBounds.z = vertex.position.z;

        // Normals
        if (mesh->HasNormals()) {
            vertex.normal = vec3{ mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };
        }
        else {
            vertex.normal = vec3{ 0.0f, 0.0f, 0.0f };
        }

        // Texture Coordinates
        if (mesh->mTextureCoords[0]) {
            vertex.texCoord = vec2{ mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y };
        }
        else {
            vertex.texCoord = vec2{ 0.0f, 0.0f };
        }

        vertices.push_back(vertex);
    }

    // Indices
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++) {
            indices.push_back(face.mIndices[j]);
        }
    }

    // Materials
    std::unique_ptr<Texture> diffuse = nullptr;
    std::unique_ptr<Texture> specular = nullptr;

    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
    
    diffuse = loadMaterialTexture(material, aiTextureType_DIFFUSE);
    specular = loadMaterialTexture(material, aiTextureType_SPECULAR);

    m_meshes.push_back(
        std::make_unique<Mesh>(vertices, indices,
        std::move(diffuse),
        std::move(specular))
    );
}

std::unique_ptr<Texture> Model::loadMaterialTexture(const aiMaterial* mat, aiTextureType type) {
    if (mat->GetTextureCount(type) > 0) {
        aiString str;
        mat->GetTexture(type, 0, &str);

        std::string texPath = str.C_Str();

        std::filesystem::path p = std::filesystem::path(m_directory) / texPath;
        p = p.lexically_normal();
        std::string fullPath = p.string();

        return std::make_unique<Texture>(fullPath);
    }
    return nullptr;
}

void Model::draw(const Shader* shader) {
    for (auto& mesh : m_meshes) {
        mesh->draw(shader);
    }
}
