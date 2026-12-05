#include <stdexcept>
#include "camera.h"
#include <algorithm>
#include <cmath>

Camera::Camera(const SceneCameraData &cameraData, int width, int height): m_cameraData(cameraData), m_aspectRatio(static_cast<float>(std::max(width, 1)) / std::max(height, 1)) {

    updateViewMatrix();
}

void Camera::updateViewMatrix() {

    glm::vec3 w = glm::normalize(-glm::vec3(m_cameraData.look)); // w is backwards cause camera space looks along negative z

    glm::vec3 up = glm::vec3(m_cameraData.up); // drops the w cause w = 0 ( up direction)

    glm::vec3 v = glm::normalize(up - glm::dot(up, w) * w);  // corrected camera's vertical axis perpendicular to w.

    glm::vec3 u = glm::cross(v, w); // The cross product gives the camera's rightward axis.

    glm::mat4 rotation(1.f); // Put u, v, and w into ROWS to convert world directions
    rotation[0][0] = u.x;
    rotation[1][0] = u.y;
    rotation[2][0] = u.z;

    rotation[0][1] = v.x;
    rotation[1][1] = v.y;
    rotation[2][1] = v.z;

    rotation[0][2] = w.x;
    rotation[1][2] = w.y;
    rotation[2][2] = w.z;

    glm::mat4 translation(1.f); // Move the camera position to the origin.
    translation[3] = glm::vec4(-glm::vec3(m_cameraData.pos), 1.f);

    m_viewMatrix = rotation * translation; // trans then rot
    m_inverseViewMatrix = glm::inverse(m_viewMatrix); // translate by the negative camera position to express positions relative to the camera.
}


// GETS
glm::mat4 Camera::getViewMatrix() const {
    // Optional TODO: implement the getter or make your own design
    return m_viewMatrix;
}

glm::mat4 Camera::getInverseViewMatrix() const {
    return m_inverseViewMatrix;
}

float Camera::getAspectRatio() const {
    // Optional TODO: implement the getter or make your own design
    return m_aspectRatio;
}
float Camera::getHeightAngle() const {
    // Optional TODO: implement the getter or make your own design
    return m_cameraData.heightAngle;
}

float Camera::getFocalLength() const {
    // Optional TODO: implement the getter or make your own design
    return m_cameraData.focalLength;
}

float Camera::getAperture() const {
    // Optional TODO: implement the getter or make your own design
    return m_cameraData.aperture;
}

glm::mat4 Camera::getProjectionMatrix(float nearPlane, float farPlane) const {

    if (nearPlane <= 0.f || farPlane <= nearPlane) { // clipping planes need to be positive and in order

        throw std::invalid_argument("invalid camera clipping planes");
    }

    float verticalScale = 1.f / glm::tan(m_cameraData.heightAngle / 2.f);
    float horizontalScale = verticalScale / m_aspectRatio;
    float depth = farPlane - nearPlane;

    glm::mat4 projection(0.f); // glm indexes matrices by column first

    projection[0][0] = horizontalScale;
    projection[1][1] = verticalScale;
    projection[2][2] = -(farPlane + nearPlane) / depth;
    projection[2][3] = -1.f;
    projection[3][2] = -(2.f * farPlane * nearPlane) / depth;

    return projection;
}

void Camera::setViewportSize(int width, int height) {

    m_aspectRatio = static_cast<float>(std::max(width, 1)) / std::max(height, 1); // keep the dimensions valid when the window is minimized
}

void Camera::move(float forward, float right,float vertical, float deltaTime) {

    if (deltaTime <= 0.f || (forward == 0.f && right == 0.f && vertical == 0.f)) {

        return;
    }

    glm::vec3 look = glm::normalize(glm::vec3(m_cameraData.look));
    glm::vec3 rightDirection = glm::normalize(glm::cross(look, glm::vec3(m_cameraData.up)));


    glm::vec3 movement = forward * look + right * rightDirection + vertical * glm::vec3(0.f, 1.f, 0.f); // vertical movement = world's y axis

    float movementLength = glm::length(movement);

    if (movementLength <= 0.f) {

        return;
    }

    movement /= movementLength; // constant speed
    m_cameraData.pos += glm::vec4(movement * 5.f * deltaTime, 0.f);

    updateViewMatrix();
}

glm::vec3 Camera::rotateVector(glm::vec3 vector, glm::vec3 axis, float angle) {

    axis = glm::normalize(axis);
    float cosine = glm::cos(angle); // rotate around an axis without using glm::rotate
    float sine = glm::sin(angle);

    return vector * cosine + glm::cross(axis, vector) * sine + axis * glm::dot(axis, vector) * (1.f - cosine);
}

void Camera::rotate(float yaw, float pitch) {

    glm::vec3 look(m_cameraData.look);
    glm::vec3 up(m_cameraData.up);
    glm::vec3 worldUp(0.f, 1.f, 0.f); // horizontal dragging rotates around the world's y axis

    look = rotateVector(look, worldUp, yaw);
    up = rotateVector(up, worldUp, yaw);

    glm::vec3 right = glm::normalize(glm::cross(look, up)); // vertical dragging rotates around the camera's right axis

    look = rotateVector(look, right, pitch);
    up = rotateVector(up, right, pitch);

    look = glm::normalize(look); // keep the camera basis perpendicular after rotating
    right = glm::normalize(glm::cross(look, up));
    up = glm::normalize(glm::cross(right, look));

    m_cameraData.look = glm::vec4(look, 0.f);
    m_cameraData.up = glm::vec4(up, 0.f);

    updateViewMatrix();
}

// use the same view-matrix code for both free movement and spline playback
// places the camera at a position facing a target, handles near-vertical
// viewing directions, and rebuilds the existing view matrices
void Camera::setPose(glm::vec3 position, glm::vec3 target) {
    glm::vec3 look = target - position;
    if (glm::dot(look, look) < 0.000001f) return;
    look = glm::normalize(look);
    glm::vec3 up(0.f, 1.f, 0.f);
    if (std::abs(glm::dot(look, up)) > 0.99f) up = glm::vec3(0.f, 0.f, 1.f);
    m_cameraData.pos = glm::vec4(position, 1.f);
    m_cameraData.look = glm::vec4(look, 0.f);
    m_cameraData.up = glm::vec4(up, 0.f);
    updateViewMatrix();
}
