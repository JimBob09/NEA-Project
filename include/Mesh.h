#pragma once
#include <span>
#include <memory>
#include <vector>
#include "vec.h"
#include "Texture.h"
#include "Shader.h"

struct Vertex
{
	vec3 position;
	vec2 texCoord;
	vec3 normal;
};

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
        : m_vertices(vertices), m_indices(indices)
    {
        setupMesh();
    }
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, std::unique_ptr<Texture> diffuse, std::unique_ptr<Texture> specular)
        : m_vertices(vertices), m_indices(indices), m_diffuse(std::move(diffuse)), m_specular(std::move(specular))
    {
        setupMesh();
    }
    ~Mesh();

    void draw(Shader* shader) const;

private:
    std::vector<Vertex> m_vertices;
    std::vector<unsigned int> m_indices;

    std::unique_ptr<Texture> m_diffuse;
    std::unique_ptr<Texture> m_specular;

    unsigned int m_VAO, m_VBO, m_EBO;

    void setupMesh();
};
