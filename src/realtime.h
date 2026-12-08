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


    GLint m_kdLocation = -1;
    GLint m_diffuseLocation = -1;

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
    LightLocations m_lightLocations{};

    // Project 6: offscreen rendering, fog, and shadow resources.
    glm::mat4 m_view = glm::mat4(1.f);
    glm::mat4 m_proj = glm::mat4(1.f);
    GLuint m_texture_shader = 0;
    GLuint m_fullscreen_vbo = 0;
    GLuint m_fullscreen_vao = 0;

    GLuint m_fbo = 0;
    GLuint m_fbo_texture = 0;

    //proj6
    GLuint m_depth_texture = 0;

    GLuint m_shadow_fbo = 0;
    GLuint m_shadow_texture = 0;
    GLuint m_shadow_shader = 0;
    glm::mat4 m_lightSpaceMatrix = glm::mat4(1.f);
    bool m_hasShadowMap = false;
    int m_shadow_size = 2048;

    GLuint m_point_shadow_fbo = 0;
    GLuint m_point_shadow_texture = 0;

    int m_point_shadow_size = 1024;
    float m_point_shadow_far = 50.f;
    bool m_shadowIsPoint = false;

    void makePointShadowFBO();
    void renderPointShadowMap(const SceneLightData &light);

    bool renderShadowMap(const SceneLightData &light);
    void makeShadowFBO();

    void drawScene();
    void drawShadowScene();
    void updateShadowBounds();
    glm::vec3 m_shadow_center{0.f};
    float m_shadow_radius = 1.f;
    void uploadLightUniforms(const SceneLightData &light, bool useShadows);


    int m_screen_width = 1;
    int m_screen_height = 1;
    int m_fbo_width = 1;
    int m_fbo_height = 1;

    void makeFBO();

    void paintTexture(GLuint texture, bool enableFilter);

    void uploadFrameUniforms();

    void makeBloomTargets();
    void deleteBloomTargets();
    GLuint runBloomBlur();
    void makeGBuffer();
    void deleteGBuffer();
    void renderForward();
    void renderDeferred();
    void uploadDeferredLight(const SceneLightData &light, bool useShadows);
    GLuint m_bright_texture = 0;
    GLuint m_blur_shader = 0;
    GLuint m_blur_fbo[2] = {0, 0};
    GLuint m_blur_texture[2] = {0, 0};
    int m_blur_width = 1;
    int m_blur_height = 1;
    GLuint m_bloom_result = 0;
    GLuint m_lighting_shader = 0;
    GLuint m_gbuffer_fbo = 0;
    GLuint m_gbuffer_texture[5] = {0, 0, 0, 0, 0};

    void makePostTargets();
    void deletePostTargets();
    void drawFullscreenPass(GLuint shader, GLuint input);
    GLuint loadLUT(const QString &path);
    static constexpr const char *LUT_FILES[] = {"identity", "invert", "grayscale", "cyberpunk_neon"};
    GLuint m_post_fbo[2] = {0, 0};
    GLuint m_post_texture[2] = {0, 0};
    GLuint m_outline_shader = 0;
    GLuint m_retro_shader = 0;
    GLuint m_grade_shader = 0;
    std::vector<GLuint> m_luts;
};
