#include "Sphere.h"
#include <algorithm>

//TAKEN FROM LAB DIRECTLY with minimum parameter limits and less vertex data copying

void Sphere::updateParams(int param1, int param2) {
    m_vertexData.clear();
    m_param1 = std::max(2, param1); // keep enough rows and wedges to make a sphere
    m_param2 = std::max(3, param2);
    setVertexData();
}

void Sphere::makeTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight) {
    // Task 5: Implement the makeTile() function for a Sphere
    // Note: this function is very similar to the makeTile() function for Cube,
    //       but the normals are calculated in a different way!

    // each normal points from the center toward its vertex
    glm::vec3 topLeftNormal = glm::normalize(topLeft);
    glm::vec3 topRightNormal = glm::normalize(topRight);
    glm::vec3 bottomLeftNormal = glm::normalize(bottomLeft);
    glm::vec3 bottomRightNormal = glm::normalize(bottomRight);

    // first triangle, going counterclockwise
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, bottomLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);

    // second triangle fills in the rest of the tile
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, topRightNormal);
}

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    // Task 6: create a single wedge of the sphere using the
    //         makeTile() function you implemented in Task 5
    // Note: think about how param 1 comes into play here!

    float phiStep = glm::radians(180.f / m_param1);

    // convert the two angles into a point on the sphere
    auto getPoint = [](float phi, float theta) {
        return glm::vec3(
            0.5f * glm::sin(phi) * glm::cos(theta),
            0.5f * glm::cos(phi),
            -0.5f * glm::sin(phi) * glm::sin(theta)
            );
    };

    // go from the top of the sphere to the bottom
    for (int i = 0; i < m_param1; i++) {
        float currentPhi = i * phiStep;
        float nextPhi = (i + 1) * phiStep;

        glm::vec3 topLeft = getPoint(currentPhi, currentTheta);
        glm::vec3 topRight = getPoint(currentPhi, nextTheta);
        glm::vec3 bottomLeft = getPoint(nextPhi, currentTheta);
        glm::vec3 bottomRight = getPoint(nextPhi, nextTheta);

        makeTile(topLeft, topRight, bottomLeft, bottomRight);
    }
}

void Sphere::makeSphere() {
    // Task 7: create a full sphere using the makeWedge() function you
    //         implemented in Task 6
    // Note: think about how param 2 comes into play here!

    float thetaStep = glm::radians(360.f / m_param2);

    // add wedges all the way around the sphere
    for (int i = 0; i < m_param2; i++) {
        float currentTheta = i * thetaStep;
        float nextTheta = (i + 1) * thetaStep;

        makeWedge(currentTheta, nextTheta);
    }
}

void Sphere::setVertexData() {
    // Uncomment these lines to make a wedge for Task 6, then comment them out for Task 7:

    // float thetaStep = glm::radians(360.f / m_param2);
    // float currentTheta = 0 * thetaStep;
    // float nextTheta = 1 * thetaStep;
    // makeWedge(currentTheta, nextTheta);

    // Uncomment these lines to make sphere for Task 7:

    makeSphere();
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Sphere::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

//Uses spherical coordinates to calculate points on a sphere of radius 0.5. makeTile() connects four points
//with two triangles, giving each vertex a normal of normalize(position). makeWedge() builds a strip from the
//north pole to the south pole using parameter 1. makeSphere() repeats those strips around the sphere using parameter 2.
