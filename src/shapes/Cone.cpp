#include "Cone.h"
#include <algorithm>

//TAKEN FROM LAB DIRECTLY with minimum parameter limits and less vertex data copying

void Cone::updateParams(int param1, int param2) {
    m_vertexData.clear();
    m_param1 = std::max(1, param1); // keep at least one subdivision and three wedges
    m_param2 = std::max(3, param2);

    setVertexData();
}

// Task 8: create function(s) to make tiles which you can call later on
// Note: Consider your makeTile() functions from Sphere and Cube


void Cone::makeCapSlice(float currentTheta, float nextTheta) {
    // Task 8: create a slice of the cap face using your
    //         make tile function(s)
    // Note: think about how param 1 comes into play here!

    float radiusStep = 0.5f / m_param1;

    // get a point on the bottom at this radius and angle
    auto getPoint = [](float radius, float theta) {
        return glm::vec3(radius * glm::cos(theta),
                         -0.5f,
                         radius * glm::sin(theta));
    };

    // build tiles from the center out to the edge
    for (int i = 0; i < m_param1; i++) {
        float innerRadius = i * radiusStep;
        float outerRadius = (i + 1) * radiusStep;

        makeCapTile(getPoint(innerRadius, currentTheta),
                    getPoint(innerRadius, nextTheta),
                    getPoint(outerRadius, currentTheta),
                    getPoint(outerRadius, nextTheta));
    }
}

void Cone::makeCapTile(glm::vec3 innerCurrent,
                       glm::vec3 innerNext,
                       glm::vec3 outerCurrent,
                       glm::vec3 outerNext) {
    glm::vec3 normal(0.f, -1.f, 0.f); // bottom faces down

    // first triangle
    insertVec3(m_vertexData, innerCurrent);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, outerCurrent);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, outerNext);
    insertVec3(m_vertexData, normal);

    // second triangle fills in the rest
    insertVec3(m_vertexData, innerCurrent);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, outerNext);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, innerNext);
    insertVec3(m_vertexData, normal);
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta) {
    // Task 9: create a single sloped face using your make
    //         tile function(s)
    // Note: think about how param 1 comes into play here!

    // get a point on the side, with the radius shrinking toward the tip
    auto getPoint = [](float y, float theta) {
        float radius = (0.5f - y) * 0.5f;

        return glm::vec3(radius * glm::cos(theta),
                         y,
                         radius * glm::sin(theta));
    };

    // side normals point outward and slightly up
    glm::vec3 currentNormal = glm::normalize(glm::vec3(
        glm::cos(currentTheta), 0.5f, glm::sin(currentTheta)));

    glm::vec3 nextNormal = glm::normalize(glm::vec3(
        glm::cos(nextTheta), 0.5f, glm::sin(nextTheta)));

    // tip gets a normal halfway between the two edge normals
    glm::vec3 tipNormal = glm::normalize(currentNormal + nextNormal);

    // add a position and its normal together
    auto addVertex = [this](glm::vec3 position, glm::vec3 normal) {
        insertVec3(m_vertexData, position);
        insertVec3(m_vertexData, normal);
    };

    float heightStep = 1.f / m_param1;

    // build tiles from the tip down to the bottom
    for (int i = 0; i < m_param1; i++) {
        float topY = 0.5f - i * heightStep;
        float bottomY = 0.5f - (i + 1) * heightStep;

        glm::vec3 topCurrent = getPoint(topY, currentTheta);
        glm::vec3 topNext = getPoint(topY, nextTheta);
        glm::vec3 bottomCurrent = getPoint(bottomY, currentTheta);
        glm::vec3 bottomNext = getPoint(bottomY, nextTheta);

        // use the special normal when the top corners are at the tip
        glm::vec3 topCurrentNormal = (i == 0) ? tipNormal : currentNormal;
        glm::vec3 topNextNormal = (i == 0) ? tipNormal : nextNormal;

        // first triangle
        addVertex(topCurrent, topCurrentNormal);
        addVertex(topNext, topNextNormal);
        addVertex(bottomCurrent, currentNormal);

        // second triangle fills in the rest
        addVertex(topNext, topNextNormal);
        addVertex(bottomNext, nextNormal);
        addVertex(bottomCurrent, currentNormal);
    }
}

void Cone::makeWedge(float currentTheta, float nextTheta) {
    // Task 10: create a single wedge of the Cone using the
    //          makeCapSlice() and makeSlopeSlice() functions you
    //          implemented in Task 5

    // put the bottom and side together
    makeCapSlice(currentTheta, nextTheta);
    makeSlopeSlice(currentTheta, nextTheta);
}

void Cone::setVertexData() {
    // Task 10: create a full cone using the makeWedge() function you
    //          just implemented
    // Note: think about how param 2 comes into play here!

    float thetaStep = glm::radians(360.f / m_param2);

    // add wedges all the way around the cone
    for (int i = 0; i < m_param2; i++) {
        float currentTheta = i * thetaStep;
        float nextTheta = (i + 1) * thetaStep;

        makeWedge(currentTheta, nextTheta);
    }
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cone::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

//Builds each wedge from a bottom slice and a sloped side slice. makeCapSlice() creates tiles
//from the bottom’s center to its outer edge, with normals pointing downward. makeSlopeSlice()
//creates tiles from the tip to the base, increasing the radius as it moves down. Side normals
//point outward and slightly upward, and the tip uses an average of the wedge’s two edge normals.
//Parameter 1 controls subdivisions; parameter 2 controls how many wedges form the cone.
