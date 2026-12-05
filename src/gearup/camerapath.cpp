#include "camerapath.h"
#include <algorithm>
#include <cmath>


// stores the path's control points and samples the curve in small steps,
// recording the total distance traveled at each step so sample() can
// space camera positions more evenly along the route
void CameraPath::setPoints(const std::vector<glm::vec3> &points) {

    m_points = points;
    m_distances.clear();
    m_length = 0.f;

    if (points.size() < 4) return;

    // enough samples to keep speed reasonably even through the corners
    int steps = int(points.size()) * 128;

    m_distances.push_back(0.f);
    glm::vec3 previous = evaluate(0.f);

    for (int i = 1; i <= steps; i++) {

        glm::vec3 p = evaluate(float(i) / steps);
        m_length += glm::length(p - previous);
        m_distances.push_back(m_length);
        previous = p;
    }
}

// finds a position on the catmull-rom curve using four neighboring
// control points, wrapping around so the route forms a closed loop
glm::vec3 CameraPath::evaluate(float parameter) const {

    if (m_points.empty()) return glm::vec3(0);
    if (m_points.size() < 4) return m_points.front();

    float wrapped = parameter - std::floor(parameter);
    float scaled = wrapped * float(m_points.size());

    int i = int(scaled);
    float t = scaled - i;
    int n = int(m_points.size());

    const auto &p0 = m_points[(i+n-1)%n];
    const auto &p1 = m_points[i%n];
    const auto &p2 = m_points[(i+1)%n];
    const auto &p3 = m_points[(i+2)%n];

    return 0.5f * ((2.f * p1) + ( -p0 + p2) * t + (2.f * p0-5.f * p1+4.f * p2-p3) * t * t + ( -p0 +3.f * p1 -3.f * p2 + p3) * t * t * t);
}

// converts progress around the route into a distance, then uses the
// distance table to find a curve position for more even camera speed
glm::vec3 CameraPath::sample(float phase) const {

    if (!std::isfinite(phase)) return evaluate(0.f);
    if (!valid()) return evaluate(0.f);

    float distance = (phase - std::floor(phase)) * m_length;
    auto upper = std::upper_bound(m_distances.begin(), m_distances.end(), distance);
    size_t high = std::min(size_t(upper - m_distances.begin()), m_distances.size()-1);

    if (high == 0) return evaluate(0.f);
    size_t low = high-1;
    float span = m_distances[high] - m_distances[low];
    float blend = span > 0.f ? (distance-m_distances[low])/span : 0.f;

    return evaluate((float(low)+blend) / float(m_distances.size()-1));

}
