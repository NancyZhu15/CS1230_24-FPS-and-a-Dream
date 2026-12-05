#pragma once

#ifdef __APPLE__
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#endif

#include <GL/glew.h>
#include <vector>

class Mesh {

public:
    Mesh() = default;
    Mesh(const Mesh &) = delete; // keep two meshes from owning the same gpu data
    Mesh &operator=(const Mesh &) = delete;

    void upload(const std::vector<float> &data, bool cubeUV = false);
    void draw() const;
    void destroy();

private:

    GLuint m_vbo = 0;
    GLuint m_vao = 0;
    GLsizei m_vertexCount = 0;
};