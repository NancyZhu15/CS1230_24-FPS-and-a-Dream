#pragma once

#include <glm/glm.hpp>
#include "utils/scenedata.h"

// A class representing a virtual camera.

// Feel free to make your own design choices for Camera class, the functions below are all optional / for your convenience.
// You can either implement and use these getters, or make your own design.
// If you decide to make your own design, feel free to delete these as TAs won't rely on them to grade your assignments.

class Camera {
public:
    // Returns the view matrix for the current camera settings.
    // You might also want to define another function that return the inverse of the view matrix.
    glm::mat4 getViewMatrix() const;

    glm::mat4 getInverseViewMatrix() const;


    Camera(const SceneCameraData &cameraData, int width, int height);// Store the scene's camera settings and image dimensions.


    // Returns the aspect ratio of the camera.
    float getAspectRatio() const;

    // Returns the height angle of the camera in RADIANS.
    float getHeightAngle() const;

    // Returns the focal length of this camera.
    // This is for the depth of field extra-credit feature only;
    // You can ignore if you are not attempting to implement depth of field.
    float getFocalLength() const;

    // Returns the focal length of this camera.
    // This is for the depth of field extra-credit feature only;
    // You can ignore if you are not attempting to implement depth of field.
    float getAperture() const;

    //NEW ADD

    glm::mat4 getProjectionMatrix(float nearPlane, float farPlane) const;  // project the camera view onto the screen
    void setViewportSize(int width, int height); // update the aspect ratio when the window changes
    void move(float forward, float right, float vertical, float deltaTime);
    void rotate(float yaw, float pitch);
    void setPose(glm::vec3 position, glm::vec3 target);



    private:
        SceneCameraData m_cameraData;
        float m_aspectRatio;
        glm::mat4 m_viewMatrix;// Calculate these once so no rebuilding
        glm::mat4 m_inverseViewMatrix;

        //NEW
        void updateViewMatrix();
        static glm::vec3 rotateVector(glm::vec3 vector, glm::vec3 axis, float angle);
};


