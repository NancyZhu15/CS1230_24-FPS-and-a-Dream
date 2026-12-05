#include "mesh.h"
#include <stdexcept>
#include "gearup/vertexdata.h"


//upload() copies positions and normals into a VBO and configures the VAO.
//draw() binds that VAO and draws the whole mesh without uploading it again.
//destroy() releases the GPU resources.”

void Mesh::upload(const std::vector<float> &data, bool cubeUV) {

    auto vertices = GearUp::texturedVertices(data, cubeUV); //data has the 6 floats per vertex, vertices 14 floates per vertex, cubev cube face calculations

    if (data.size() % 6 != 0) { // each vertex needs three position values and three normal values

        throw std::invalid_argument("mesh data must contain positions and normals");
    }

    if (m_vbo == 0) {  // reuse the buffers when the mesh changes

        glGenBuffers(1, &m_vbo);
    }
    if (m_vao == 0) {

        glGenVertexArrays(1, &m_vao);
    }

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW); // <- new vertices info

    glEnableVertexAttribArray(0); // position comes first in each vertex
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), nullptr); // now 14 cause new info used to be 6

    glEnableVertexAttribArray(1);  // normal comes after the position
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));

    // keep the old positions/normals and append uv, tangent, and bitangent
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), reinterpret_cast<void *>(6 * sizeof(float)));

    //tangent has three values
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), reinterpret_cast<void *>(8 * sizeof(float)));

    //bitangent has three values
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), reinterpret_cast<void *>(11 * sizeof(float)));

    m_vertexCount = static_cast<GLsizei>(data.size() / 6);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0); //Unbinds the objects after setup

}

void Mesh::draw() const {

    if (m_vao == 0 || m_vertexCount == 0) {

        return;
    }

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    glBindVertexArray(0);
}

void Mesh::destroy() {

    glDeleteBuffers(1, &m_vbo); // call this while the opengl context is active
    glDeleteVertexArrays(1, &m_vao);

    m_vbo = 0;
    m_vao = 0;
    m_vertexCount = 0;
}