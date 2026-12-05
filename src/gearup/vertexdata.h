#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <stdexcept>

namespace GearUp {
// add uv coordinates and a tangent frame without changing the old shape generators
inline std::vector<float> texturedVertices(const std::vector<float> &data, bool cubeUV) {
    if (data.size() % 6 != 0) {

        throw std::invalid_argument("mesh data must contain positions and normals");
    }
    // yes yes i know i prolly should have move this to a cpp class but i was lazy.....
    // i hope this is ok....

    //extra info for extra texture wrapping and lighting bumps
    std::vector<float> result;
    result.reserve(data.size() / 6 * 14);

    for (size_t i = 0; i < data.size(); i += 6) {

        glm::vec3 p(data[i], data[i+1], data[i+2]);
        glm::vec3 n(data[i+3], data[i+4], data[i+5]);
        glm::vec3 t(1,0,0), b(0,1,0);
        glm::vec2 uv(0);

        if (cubeUV) {
            //which cube face the vertex belongs to
            glm::vec3 a = glm::abs(n);
            if (a.z >= a.x && a.z >= a.y) {

                t = glm::vec3(n.z > 0 ? 1.f : -1.f,0,0);
                b = glm::vec3(0,1,0);
            } else if (a.x >= a.y) {

                t = glm::vec3(0,0,n.x > 0 ? -1.f : 1.f);
                b = glm::vec3(0,1,0);
            } else {

                t = glm::vec3(1,0,0);
                b = glm::vec3(0,0,n.y > 0 ? -1.f : 1.f);
            }

            uv = glm::vec2(glm::dot(p,t), glm::dot(p,b)) + 0.5f; //This measures the vertex position along those two directions, then shifts the cube’s −0.5…+0.5 coordinates into 0…1
        }
        result.insert(result.end(), {p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y, t.x, t.y, t.z, b.x, b.y, b.z}); // return every vertex and stores postition, normal, uv coordinates, tangent, bitangent
    }
    return result;
}
}
