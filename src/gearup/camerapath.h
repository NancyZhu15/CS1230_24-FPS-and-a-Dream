#pragma once
#include <glm/glm.hpp>
#include <vector>

// a closed catmull-rom spline with an approximate arc-length table
class CameraPath {
public:
    void setPoints(const std::vector<glm::vec3> &points);
    glm::vec3 sample(float phase) const;
    bool valid() const { return m_points.size() >= 4 && m_length > 0.f; }
private:
    glm::vec3 evaluate(float parameter) const;
    std::vector<glm::vec3> m_points;
    std::vector<float> m_distances;
    float m_length = 0.f;
};
