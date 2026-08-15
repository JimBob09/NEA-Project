#include <glad/glad.h>
#include <limits>
#include <vector>
#include "../include/Mesh.h"
#include "../include/Shader.h"
#include "../include/vec.h"
#include "../include/Vertex.h"
#include "../include/mat.h"

void Mesh::setupMesh()
{
    // Create VAO, VBO and EBO and configure them
    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);
    glGenBuffers(1, &m_EBO);

    glBindVertexArray(m_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(Vertex), m_vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indices.size() * sizeof(unsigned int), m_indices.data(), GL_STATIC_DRAW);

    // Configure vertex attributes
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

Mesh::~Mesh()
{
    glDeleteVertexArrays(1, &m_VAO);
    glDeleteBuffers(1, &m_VBO);
    glDeleteBuffers(1, &m_EBO);
}

void Mesh::draw(const Shader* shader) const
{
    if (m_diffuse) {
        shader->setInt("uMaterial.diffuse", 0);
        m_diffuse->bind(0);
    }
    if (m_specular) {
        shader->setInt("uMaterial.specular", 1);
        m_specular->bind(1);
    }

    glBindVertexArray(m_VAO);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_indices.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Mesh::generateAABB()
{
    if (m_vertices.empty()) return;

    float maxFloat = std::numeric_limits<float>::max();
    float minFloat = -std::numeric_limits<float>::max();

    vec3 max = { minFloat, minFloat, minFloat };
    vec3 min = { maxFloat, maxFloat, maxFloat };

    for (const auto& vertex : m_vertices)
    {
        max.x = std::max(max.x, vertex.position.x);
        max.y = std::max(max.y, vertex.position.y);
        max.z = std::max(max.z, vertex.position.z);

        min.x = std::min(min.x, vertex.position.x);
        min.y = std::min(min.y, vertex.position.y);
        min.z = std::min(min.z, vertex.position.z);
    }

    localAABB = AABB(min, max);
}

void Mesh::generateOBB()
{
    if (m_vertices.empty()) return;

    // Find centre of points
    vec3 centre = { 0.0f, 0.0f, 0.0f };
    
    for (const auto& vertex : m_vertices) {
        centre += vertex.position;
    }

    centre /= m_vertices.size();

    // Centre points around origin
    std::vector<Vertex> zeroMeanDataset = m_vertices;

    for (auto& vertex : zeroMeanDataset) {
        vertex.position -= centre;
    }

    // Calculate eigenvalues and eigenvectors
    mat<float, 3, 3> covariance = mat<float, 3, 3>::covariance(m_vertices);
    mat<float, 3, 3> rotation = mat<float, 3, 3>::identity();
}
