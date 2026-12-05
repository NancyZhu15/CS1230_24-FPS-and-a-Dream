#pragma once
#include <GL/glew.h>
#include <array>

class CityTextures {
public:
    void initialize();
    void destroy();
    void bind(int surface, bool flatNormal) const;

private:
    std::array<GLuint,7> m_ids{};
};
