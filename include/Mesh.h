#pragma once
#include <memory>
#include <vector>
#include "Texture.h"
#include "Shader.h"
#include "AABB.h"
#include "OBB.h"
#include "Vertex.h"

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
        : m_vertices(vertices), m_indices(indices)
    {
        setupMesh();
        generateAABB();
        generateOBB();
    }
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, std::unique_ptr<Texture> diffuse, std::unique_ptr<Texture> specular)
        : m_vertices(vertices), m_indices(indices), m_diffuse(std::move(diffuse)), m_specular(std::move(specular))
    {
        setupMesh();
        generateAABB();
        generateOBB();
    }
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw(const Shader* shader) const;

    void generateAABB();
    const AABB& GetLocalAABB() const { return localAABB; }

    void generateOBB();
    const OBB& GetLocalOBB() const { return localOBB; }

private:
    std::vector<Vertex> m_vertices;
    std::vector<unsigned int> m_indices;

    std::unique_ptr<Texture> m_diffuse;
    std::unique_ptr<Texture> m_specular;

    unsigned int m_VAO, m_VBO, m_EBO;

    AABB localAABB;
    OBB localOBB;

    void setupMesh();
};
