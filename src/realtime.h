#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>
#include "mesh.h"
#include "camera.h"
#include <memory>
#include "utils/sceneparser.h"
#include <map>
#include <array>
#include "gearup/textures.h"
#include "gearup/camerapath.h"

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();
    void settingsChanged();
    void loadCity();
    void loadMaterialTest();
    void restartAnimation();
    void resetCamera();
    void captureTests(const QString &directory);
    void saveViewportImage(std::string filePath);

public slots:
    void tick(QTimerEvent* event);                      // Called once per tick of m_timer

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes

private:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void timerEvent(QTimerEvent *event) override;

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;

    CityTextures m_textures;
    CameraPath m_streetPath;
    CameraPath m_overheadPath;
    double m_pathPhase = 0.0;
    double m_scrollPhase = 0.0;
    int m_demo = 0; // 0 = city, 1 = material test, 2 = uploaded scene
    void updatePathCamera();

    struct TextureLocations {
        GLint surface = -1, repeat = -1, offset = -1, emission = -1;
        GLint enabled = -1, strength = -1;
    } m_textureLocations;

    // shader program and shared shape meshes
    GLuint m_shader = 0;
    std::map<PrimitiveType, Mesh> m_meshes; // share one mesh for each primitive type

    void updateMeshes();

    int m_previousParam1 = -1;
    int m_previousParam2 = -1;

    std::unique_ptr<Camera> m_camera;

    GLint m_viewLocation = -1; // remember the shader uniform locations :D
    GLint m_projectionLocation = -1;
    GLint m_modelLocation = -1;
    GLint m_normalLocation = -1;
    GLint m_kaLocation = -1;
    GLint m_ambientLocation = -1;

    RenderData m_renderData{}; // keep the loaded scene data

    void uploadLights();

    bool m_lightsDirty = true; // upload lights again ONLY when another scene is loaded not per frame

    GLint m_kdLocation = -1;
    GLint m_diffuseLocation = -1;
    GLint m_lightCountLocation = -1;

    struct LightLocations { // cache each light's uniform locations
        GLint type = -1;
        GLint color = -1;
        GLint position = -1;
        GLint direction = -1;
        GLint attenuation = -1;
        GLint angle = -1;
        GLint penumbra = -1;
    };

    GLint m_ksLocation = -1;
    GLint m_specularLocation = -1;
    GLint m_shininessLocation = -1;
    GLint m_cameraPositionLocation = -1;
    std::array<LightLocations, 8> m_lightLocations{};

};
