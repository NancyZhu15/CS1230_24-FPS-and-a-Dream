#include "Cylinder.h"
#include <algorithm>

void Cylinder::updateParams(int param1, int param2) {

    m_vertexData.clear();
    m_param1 = std::max(1, param1);// keep at least one subdivision and three wedges
    m_param2 = std::max(3, param2);
    setVertexData();
}

void Cylinder::setVertexData() {
    // TODO for Project 5: Lights, Camera

    float thetaStep = glm::radians(360.f / m_param2);

    for (int i = 0; i < m_param2; i++) { // build the sides and both caps one wedge at a time

        float currentTheta = i * thetaStep;
        float nextTheta = (i + 1) * thetaStep;

        makeSideSlice(currentTheta, nextTheta);
        makeCapSlice(currentTheta, nextTheta, true);
        makeCapSlice(currentTheta, nextTheta, false);
    }
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!

void Cylinder::insertVec3(std::vector<float> &data, glm::vec3 v) {

    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

void Cylinder::addVertex(glm::vec3 position, glm::vec3 normal) {

    insertVec3(m_vertexData, position);// store each position followed by its normal
    insertVec3(m_vertexData, normal);
}

void Cylinder::makeSideSlice(float currentTheta, float nextTheta) {

    float heightStep = 1.f / m_param1;

    glm::vec3 currentNormal(glm::cos(currentTheta), 0.f, glm::sin(currentTheta));  // side normals point straight out from the cylinder axis
    glm::vec3 nextNormal(glm::cos(nextTheta), 0.f, glm::sin(nextTheta));

    for (int i = 0; i < m_param1; i++) { // divide this wedge into rows from top to bottom

        float topY = 0.5f - i * heightStep;
        float bottomY = 0.5f - (i + 1) * heightStep;

        glm::vec3 topCurrent(m_radius * currentNormal.x, topY, m_radius * currentNormal.z);
        glm::vec3 topNext(m_radius * nextNormal.x, topY, m_radius * nextNormal.z);
        glm::vec3 bottomCurrent(m_radius * currentNormal.x, bottomY, m_radius * currentNormal.z);
        glm::vec3 bottomNext(m_radius * nextNormal.x, bottomY, m_radius * nextNormal.z);

        addVertex(topCurrent, currentNormal);// two triangles make one side tile
        addVertex(topNext, nextNormal);
        addVertex(bottomCurrent, currentNormal);

        addVertex(topNext, nextNormal);
        addVertex(bottomNext, nextNormal);
        addVertex(bottomCurrent, currentNormal);
    }
}

void Cylinder::makeCapSlice(float currentTheta, float nextTheta,bool top) {

    float y = top ? 0.5f : -0.5f;
    float radiusStep = m_radius / m_param1;
    glm::vec3 normal(0.f, top ? 1.f : -1.f, 0.f);

    auto getPoint = [y](float radius, float theta) { // find a point on this cap


        return glm::vec3(radius * glm::cos(theta), y, radius * glm::sin(theta));
    };

    for (int i = 0; i < m_param1; i++) { // divide the cap into rings from the center outward

        float innerRadius = i * radiusStep;
        float outerRadius = (i + 1) * radiusStep;

        glm::vec3 innerCurrent = getPoint(innerRadius, currentTheta);
        glm::vec3 innerNext = getPoint(innerRadius, nextTheta);
        glm::vec3 outerCurrent = getPoint(outerRadius, currentTheta);
        glm::vec3 outerNext = getPoint(outerRadius, nextTheta);

        if (top) { // reverse the order so each cap faces outward

            addVertex(innerCurrent, normal);
            addVertex(outerNext, normal);
            addVertex(outerCurrent, normal);

            if (i > 0) { // the center only needs one triangle

                addVertex(innerCurrent, normal);
                addVertex(innerNext, normal);
                addVertex(outerNext, normal);
            }
        } else {

            addVertex(innerCurrent, normal);
            addVertex(outerCurrent, normal);
            addVertex(outerNext, normal);

            if (i > 0) {

                addVertex(innerCurrent, normal);
                addVertex(outerNext, normal);
                addVertex(innerNext, normal);
            }
        }
    }
}
