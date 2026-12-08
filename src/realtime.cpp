#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include "settings.h"
#include "utils/shaderloader.h"
#include "shapes/Cylinder.h"
#include <utility>
#include "shapes/Cube.h"
#include "shapes/Sphere.h"
#include "shapes/Cone.h"
#include "gearup/cityscene.h"
#include <cmath>
#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <limits>

static GLuint createColorTexture(int width, int height, GLint internalFormat, GLint filter) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent): QOpenGLWidget(parent) {

    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;

    // If you must use this function, do not edit anything above this
}


//stop the timer and delete the meshes and shader while the opengl context is active

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here

    for (auto &entry : m_meshes) { // FREE THE MESH! FREE THE SHADER! (active)

        entry.second.destroy();
    }
    m_meshes.clear();
    m_textures.destroy();
    glDeleteProgram(m_shader);
    m_shader = 0;

    glDeleteProgram(m_texture_shader);
    glDeleteVertexArrays(1, &m_fullscreen_vao);
    glDeleteBuffers(1, &m_fullscreen_vbo);

    m_texture_shader = 0;
    m_fullscreen_vao = 0;
    m_fullscreen_vbo = 0;

    glDeleteTextures(1, &m_fbo_texture);
    glDeleteTextures(1, &m_depth_texture);
    glDeleteFramebuffers(1, &m_fbo);

    m_fbo_texture = 0;
    m_depth_texture = 0;
    m_fbo = 0;

    glDeleteProgram(m_shadow_shader);
    glDeleteTextures(1, &m_shadow_texture);
    glDeleteFramebuffers(1, &m_shadow_fbo);

    m_shadow_shader = 0;
    m_shadow_texture = 0;
    m_shadow_fbo = 0;

    glDeleteTextures(1, &m_point_shadow_texture);
    glDeleteFramebuffers(1, &m_point_shadow_fbo);

    m_point_shadow_texture = 0;
    m_point_shadow_fbo = 0;

    glDeleteProgram(m_blur_shader);
    glDeleteProgram(m_lighting_shader);
    m_blur_shader = 0;
    m_lighting_shader = 0;
    deleteBloomTargets();
    deleteGBuffer();

    deletePostTargets();
    glDeleteProgram(m_outline_shader);
    glDeleteProgram(m_retro_shader);
    glDeleteProgram(m_grade_shader);
    glDeleteTextures(GLsizei(m_luts.size()), m_luts.data());

    this->doneCurrent();
}


// initialize opengl, load the shaders, cache uniform locations, and upload the starting meshes

void Realtime::initializeGL() {

    m_devicePixelRatio = this->devicePixelRatio();
    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();

    if (err != GLEW_OK) {

        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }

    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here

    glClearColor(0.f, 0.f, 0.f, 1.f); // black background

    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert",":/resources/shaders/default.frag"); // load the shaders from qt resources
    m_viewLocation = glGetUniformLocation(m_shader, "view"); // find the camera uniforms once
    m_projectionLocation = glGetUniformLocation(m_shader, "projection");
    m_modelLocation = glGetUniformLocation(m_shader, "model");
    m_normalLocation = glGetUniformLocation(m_shader, "normalMatrix");
    m_kaLocation = glGetUniformLocation(m_shader, "k_a");
    m_ambientLocation = glGetUniformLocation(m_shader, "ambientColor");
    m_kdLocation = glGetUniformLocation(m_shader, "k_d");
    m_diffuseLocation = glGetUniformLocation(m_shader, "diffuseColor");
    m_ksLocation = glGetUniformLocation(m_shader, "k_s");
    m_specularLocation = glGetUniformLocation(m_shader, "specularColor");
    m_shininessLocation = glGetUniformLocation(m_shader, "shininess");
    m_cameraPositionLocation = glGetUniformLocation(m_shader, "cameraPosition");

    m_textureLocations.surface = glGetUniformLocation(m_shader,"surface");
    m_textureLocations.repeat = glGetUniformLocation(m_shader,"textureRepeat");
    m_textureLocations.offset = glGetUniformLocation(m_shader,"scrollOffset");
    m_textureLocations.emission = glGetUniformLocation(m_shader,"emission");
    m_textureLocations.enabled = glGetUniformLocation(m_shader,"normalMapping");
    m_textureLocations.strength = glGetUniformLocation(m_shader,"normalStrength");
    glUseProgram(m_shader);
    glUniform1i(glGetUniformLocation(m_shader,"colorMap"),0);
    glUniform1i(glGetUniformLocation(m_shader,"normalMap"),1);
    glUseProgram(0);
    m_blur_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert", ":/resources/shaders/blur.frag");
    m_lighting_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert", ":/resources/shaders/lighting.frag");
    glUseProgram(m_blur_shader);
    glUniform1i(glGetUniformLocation(m_blur_shader, "image"), 0);
    glUseProgram(m_lighting_shader);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "gPosition"), 0);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "gNormal"), 1);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "gGeoNormal"), 2);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "gAlbedo"), 3);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "gSpecular"), 4);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "shadowMap"), 5);
    glUniform1i(glGetUniformLocation(m_lighting_shader, "pointShadowMap"), 6);
    glUseProgram(0);

    m_textures.initialize();
    m_streetPath.setPoints(streetPath());
    m_overheadPath.setPoints(overheadPath());

    {  // find the single-light uniforms once

        std::string prefix = "light.";
        auto &locations = m_lightLocations;

        locations.type = glGetUniformLocation(m_shader, (prefix + "type").c_str());
        locations.color = glGetUniformLocation(m_shader, (prefix + "color").c_str());
        locations.position = glGetUniformLocation(m_shader, (prefix + "position").c_str());
        locations.direction = glGetUniformLocation(m_shader, (prefix + "direction").c_str());
        locations.attenuation = glGetUniformLocation(m_shader, (prefix + "attenuation").c_str());
        locations.angle = glGetUniformLocation(m_shader, (prefix + "angle").c_str());
        locations.penumbra = glGetUniformLocation(m_shader, (prefix + "penumbra").c_str());
    }


    SceneCameraData cameraData{}; // use a temporary camera until we load one from a scene
    cameraData.pos = glm::vec4(1.5f, 1.f, 2.f, 1.f);
    cameraData.look = glm::vec4(-1.5f, -1.f, -2.f, 0.f);
    cameraData.up = glm::vec4(0.f, 1.f, 0.f, 0.f);
    cameraData.heightAngle = glm::radians(45.f);

    m_camera = std::make_unique<Camera>(cameraData, width(), height());
    m_texture_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/texture.vert",
        ":/resources/shaders/texture.frag"
        );
    //proj6
    m_shadow_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/shadow.vert",
        ":/resources/shaders/shadow.frag"
        );

    glUseProgram(m_texture_shader);
    glUniform1i(glGetUniformLocation(m_texture_shader, "imageTexture"), 0);
    glUniform1i(glGetUniformLocation(m_texture_shader, "depthTexture"), 1);
    glUniform1i(glGetUniformLocation(m_texture_shader, "shadowMap"), 2);
    glUniform1i(glGetUniformLocation(m_texture_shader, "pointShadowMap"), 3);
    glUniform1i(glGetUniformLocation(m_texture_shader, "bloomTexture"), 4);
    glUseProgram(0);

    m_outline_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert", ":/resources/shaders/stylize.frag");
    m_retro_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert", ":/resources/shaders/retro.frag");
    m_grade_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert", ":/resources/shaders/colorgrade.frag");

    glUseProgram(m_outline_shader);
    glUniform1i(glGetUniformLocation(m_outline_shader, "depthTex"), 1);
    glUseProgram(m_grade_shader);
    glUniform1i(glGetUniformLocation(m_grade_shader, "lut"), 5);
    glUseProgram(0);
    for (const char *name : LUT_FILES) {
        m_luts.push_back(loadLUT(QString(":/resources/luts/%1.png").arg(name)));
    }

    std::vector<GLfloat> fullscreen_quad_data = {
        // Position          // UV
        -1.0f,  1.0f, 0.0f,   0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f,   0.0f, 0.0f,
        1.0f, -1.0f, 0.0f,   1.0f, 0.0f,
        1.0f,  1.0f, 0.0f,   1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f,   0.0f, 1.0f,
        1.0f, -1.0f, 0.0f,   1.0f, 0.0f
    };

    glGenBuffers(1, &m_fullscreen_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_fullscreen_vbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        fullscreen_quad_data.size() * sizeof(GLfloat),
        fullscreen_quad_data.data(),
        GL_STATIC_DRAW
        );

    glGenVertexArrays(1, &m_fullscreen_vao);
    glBindVertexArray(m_fullscreen_vao);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        5 * sizeof(GLfloat),
        nullptr
        );

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        5 * sizeof(GLfloat),
        reinterpret_cast<void *>(3 * sizeof(GLfloat))
        );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    m_screen_width = qMax(1, qRound(size().width() * m_devicePixelRatio));
    m_screen_height = qMax(1, qRound(size().height() * m_devicePixelRatio));
    m_fbo_width = m_screen_width;
    m_fbo_height = m_screen_height;

    makeFBO();
    makeBloomTargets();
    makeGBuffer();
    makeShadowFBO();
    makePointShadowFBO();


    updateMeshes();
    loadCity();
}

// Upload one light for each additive pass; no fixed-size light array.
void Realtime::uploadLightUniforms(const SceneLightData &light, bool useShadows) {
    int type;

    if (light.type == LightType::LIGHT_DIRECTIONAL) {

        type = 0;
    } else if (light.type == LightType::LIGHT_POINT) {

        type = 1;
    } else if (light.type == LightType::LIGHT_SPOT) {

        type = 2;
    } else {

        return;
    }

    const auto &locations = m_lightLocations;

    glUniform1i(locations.type, type);
    glUniform3f(locations.color, light.color.r, light.color.g, light.color.b);
    glUniform3f(locations.position, light.pos.x, light.pos.y, light.pos.z);
    glUniform3f(locations.direction, light.dir.x, light.dir.y, light.dir.z);
    glUniform3f(locations.attenuation, light.function.x, light.function.y, light.function.z);
    glUniform1f(locations.angle, light.angle);
    glUniform1f(locations.penumbra, light.penumbra);


    glUniformMatrix4fv(
        glGetUniformLocation(m_shader, "lightSpaceMatrix"),
        1,
        GL_FALSE,
        &m_lightSpaceMatrix[0][0]
        );

    glUniform1i(
        glGetUniformLocation(m_shader, "enableShadows"),
        useShadows ? 1 : 0
        );

    glUniform1f(
        glGetUniformLocation(m_shader, "pointShadowFar"),
        m_point_shadow_far
        );

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_shadow_texture);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_point_shadow_texture);

    glActiveTexture(GL_TEXTURE0);
}

// clear the frame, upload camera and lighting settings, then draw each object with its transformation and material
void Realtime::paintGL() {
    if (!m_camera || m_shader == 0 || m_fbo == 0 ||
        settings.nearPlane <= 0.f || settings.farPlane <= settings.nearPlane) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return;
    }

    m_view = m_camera->getViewMatrix();
    m_proj = m_camera->getProjectionMatrix(settings.nearPlane, settings.farPlane);

    GLint outputFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &outputFBO);

    GLint outputViewport[4];
    glGetIntegerv(GL_VIEWPORT, outputViewport);

    m_hasShadowMap = false;
    m_shadowIsPoint = false;

    if (settings.enableDeferred) {
        renderDeferred();
    } else {
        renderForward();
    }

    glUseProgram(0);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    m_bloom_result = 0;
    if (settings.enableBloom) {
        m_bloom_result = runBloomBlur();
    }

    glDisable(GL_DEPTH_TEST);
    int next = 0;
    auto bindOutput = [&](bool toScreen) {
        if (toScreen) {
            glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
            glViewport(outputViewport[0], outputViewport[1], outputViewport[2], outputViewport[3]);
        } else {
            glBindFramebuffer(GL_FRAMEBUFFER, m_post_fbo[next]);
            glViewport(0, 0, m_fbo_width, m_fbo_height);
        }
    };

    // depth outlines
    GLuint sceneImage = m_fbo_texture;
    if (settings.outlines) {
        bindOutput(false);
        glUseProgram(m_outline_shader);
        glUniform1f(glGetUniformLocation(m_outline_shader, "nearPlane"), settings.nearPlane);
        glUniform1f(glGetUniformLocation(m_outline_shader, "farPlane"), settings.farPlane);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, m_depth_texture);
        drawFullscreenPass(m_outline_shader, sceneImage);
        sceneImage = m_post_texture[next];
        next = 1 - next;
    }

    // effects after composite
    std::vector<GLuint> after;
    if (settings.retro) after.push_back(m_retro_shader);
    if (settings.colorGrading && !m_luts.empty()) {
        glUseProgram(m_grade_shader);
        glUniform1f(glGetUniformLocation(m_grade_shader, "intensity"), settings.gradeIntensity);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_3D, m_luts[settings.lutIndex]);
        after.push_back(m_grade_shader);
    }

    bindOutput(after.empty());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintTexture(sceneImage, false);

    for (size_t i = 0; i < after.size(); i++) {
        GLuint input = m_post_texture[next];
        next = 1 - next;
        bindOutput(i + 1 == after.size());
        drawFullscreenPass(after[i], input);
    }
    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_3D, 0);
    glActiveTexture(GL_TEXTURE0);
    glEnable(GL_DEPTH_TEST);
}

void Realtime::resizeGL(int w, int h) {
    if (w <= 0 || h <= 0) {
        return;
    }

    m_devicePixelRatio = this->devicePixelRatio();

    glDeleteTextures(1, &m_fbo_texture);
    glDeleteTextures(1, &m_depth_texture);
    glDeleteFramebuffers(1, &m_fbo);
    deleteBloomTargets();
    deleteGBuffer();
    deletePostTargets();

    m_screen_width = qMax(1, qRound(size().width() * m_devicePixelRatio));
    m_screen_height = qMax(1, qRound(size().height() * m_devicePixelRatio));
    m_fbo_width = m_screen_width;
    m_fbo_height = m_screen_height;

    makeFBO();
    makeBloomTargets();
    makeGBuffer();
    makePostTargets();

    glViewport(0, 0, m_screen_width, m_screen_height);

    // Students: anything requiring OpenGL calls when the program starts should be done here`
    if (m_camera) m_camera->setViewportSize(w, h);
}

void Realtime::sceneChanged() {

    RenderData sceneData{}; // parse separately so even if failed load still keeps the current scene

    if (!SceneParser::parse(settings.sceneFilePath, sceneData)) {

        std::cerr << "could not load scene: " << settings.sceneFilePath << std::endl;
        return;
    }

    auto camera = std::make_unique<Camera>(sceneData.cameraData, width(), height()); // use the camera stored in the scene

    m_demo = 2;
    settings.playPath = false;
    m_renderData = std::move(sceneData);
    m_camera = std::move(camera);
    updateShadowBounds();

    update(); // asks for a PaintGL() call to occur
}

// regenerate and upload the four shared shape meshes only when tessellation settings change
void Realtime::updateMeshes() {

    if (settings.shapeParameter1 == m_previousParam1 && settings.shapeParameter2 == m_previousParam2) {

        return;
    }

    int param1 = settings.shapeParameter1;
    int param2 = settings.shapeParameter2;

    Cube cube;// generate each shape once and reuse its gpu buffers
    cube.updateParams(param1);
    m_meshes[PrimitiveType::PRIMITIVE_CUBE].upload(cube.generateShape(), true);

    Sphere sphere;
    sphere.updateParams(param1, param2);
    m_meshes[PrimitiveType::PRIMITIVE_SPHERE].upload(sphere.generateShape());

    Cone cone;
    cone.updateParams(param1, param2);
    m_meshes[PrimitiveType::PRIMITIVE_CONE].upload(cone.generateShape());

    Cylinder cylinder;
    cylinder.updateParams(param1, param2);
    m_meshes[PrimitiveType::PRIMITIVE_CYLINDER].upload(cylinder.generateShape());

    m_previousParam1 = param1; // remember the settings
    m_previousParam2 = param2;
}

void Realtime::settingsChanged() {

    if (m_shader != 0) { // wait until opengl has been initialized :D

        makeCurrent();
        updateMeshes();
        doneCurrent();
    }

    update(); // asks for a PaintGL() call to occur
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {

    if (event->buttons().testFlag(Qt::LeftButton)) {
        setFocus();
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown && !settings.playPath) {

        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate

        if (m_camera) {

            float sensitivity = 0.005f;
            m_camera->rotate(-deltaX * sensitivity, -deltaY * sensitivity);
        }

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {

    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    // Use deltaTime and m_keyMap here to move around

    if (settings.scrolling) m_scrollPhase += double(deltaTime) * settings.scrollSpeed;
    if (settings.playPath && m_demo == 0) {

        // speed up walking, but keep the glances at their original pace
        bool walking = m_pathPhase < 0.30 || m_pathPhase >= 0.50;

        double speedMultiplier =
            !settings.overheadPath && walking ? 1.5 : 1.0;

        m_pathPhase += double(deltaTime) * settings.pathSpeed
                       * speedMultiplier / 30.0;
        m_pathPhase -= std::floor(m_pathPhase);
        updatePathCamera();
    }

    if (m_camera && hasFocus() && !settings.playPath) {

        float forward = float(m_keyMap[Qt::Key_W]) - float(m_keyMap[Qt::Key_S]);
        float right = float(m_keyMap[Qt::Key_D]) - float(m_keyMap[Qt::Key_A]);
        float vertical = float(m_keyMap[Qt::Key_Space]) - float(m_keyMap[Qt::Key_Control]);

        m_camera->move(forward, right, vertical, deltaTime);
    } else {

        for (auto &entry : m_keyMap) {

            entry.second = false;
        }
    }

    update(); // asks for a PaintGL() call to occur
}

// the demo uses the same render list, mesh drawing, lights, and camera as realtime
void Realtime::loadCity() {
    m_demo = 0;
    m_renderData = makeNeonCity();
    settings.playPath = false;
    resetCamera();
    updateShadowBounds();
    update();
}

void Realtime::loadMaterialTest() {
    m_demo = 1;
    m_renderData = makeMaterialTest();
    settings.playPath = false;
    resetCamera();
    updateShadowBounds();
    update();
}

void Realtime::resetCamera() {
    settings.playPath = false;
    m_camera = std::make_unique<Camera>(m_renderData.cameraData,width(),height());
    update();
}

void Realtime::restartAnimation() {
    m_scrollPhase = 0.0;
    m_pathPhase = 0.0;
    if (settings.playPath && m_demo == 0) updatePathCamera();
    update();
}


void Realtime::updatePathCamera() {
    if (!m_camera) return;

    float phase = float(m_pathPhase);
    const float rightTurn = glm::radians(60.f);

    if (settings.overheadPath) {

        m_camera->setPose( m_overheadPath.sample(phase),glm::vec3(0, 3, 0));
        return;
    }

    auto bezier = [](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, float t) {
        float u = 1.f - t;

        return u * u * u * a+ 3.f*u*u*t*b+ 3.f*u*t*t*c+ t*t*t*d;
    };

    auto tangent = [](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, float t) {
        float u = 1.f - t;

        return glm::normalize(3.f*u*u*(b-a)+ 6.f*u*t*(c-b)+ 3.f*t*t*(d-c));
    };

    auto smooth = [](float t) {
        return t*t*(3.f - 2.f*t);
    };

    glm::vec3 position(0, 3, 6.5f);
    glm::vec3 look(0, 0, -1);

    if (phase < 0.30f) {
        // approach the intersection and gently stop
        float t = smooth(phase / 0.30f);

        glm::vec3 a(0, 3, 22);
        glm::vec3 b(0, 3, 16);
        glm::vec3 c(0, 3, 8);
        glm::vec3 d(0, 3, 6.5f);

        position = bezier(a, b, c, d, t);
        look = tangent(a, b, c, d, t);

    } else if (phase < 0.50f) {
        float angle;
        float glance = glm::radians(45.f);

        if (phase < 0.35f) {
            // look left
            float t = smooth((phase - 0.30f) / 0.05f);
            angle = glm::mix(0.f, glance, t);

        } else if (phase < 0.45f) {
            // look across to the right
            float t = smooth((phase - 0.35f) / 0.10f);
            angle = glm::mix(glance, -glance, t);

        } else {
            // choose the right street and keep turning toward it
            float t = smooth((phase - 0.45f) / 0.05f);
            angle = glm::mix(-glance, -rightTurn, t);
        }

        look = glm::vec3(-std::sin(angle), 0.f, -std::cos(angle));

    } else {
        // start walking in the direction we are already facing
        float t = smooth((phase - 0.50f) / 0.50f);

        glm::vec3 a(0, 3, 6.5f);

        glm::vec3 b = a + 4.f * glm::vec3(std::sin(rightTurn), 0.f, -std::cos(rightTurn));

        // one continuous curve that finishes facing fully right
        glm::vec3 c(12, 3, 0);
        glm::vec3 d(18, 3, 0);

        position = bezier(a, b, c, d, t);

        glm::vec3 pathDirection = tangent(a, b, c, d, t);

        // find the direction to the camera's right
        glm::vec3 right = glm::normalize(glm::cross(pathDirection, glm::vec3(0, 1, 0)));

        // gradually turn our head toward the building on the right
        float rightLook = 0.35f * smooth(glm::clamp(t / 0.15f, 0.f, 1.f));

        look = glm::normalize(pathDirection + rightLook * right);
    }

    m_camera->setPose(position, position + look);
}

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint previousFbo = 0, previousPack = 4;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFbo);
    glGetIntegerv(GL_PACK_ALIGNMENT, &previousPack);
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, previousFbo);
        glDeleteTextures(1, &texture);
        glDeleteRenderbuffers(1, &rbo);
        glDeleteFramebuffers(1, &fbo);
        doneCurrent();
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_PACK_ALIGNMENT, previousPack);

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, previousFbo);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, fixedWidth * 3, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
    doneCurrent();
}

// save reproducible evidence using the real qt viewport, not a separate renderer
void Realtime::captureTests(const QString &directory) {
    QDir dir(directory);
    if (!dir.mkpath(".")) throw std::runtime_error("could not create capture directory");
    Settings previous = settings;
    settings.showDepth = false;
    settings.enableFog = false;
    settings.showShadowMap = false;
    settings.enableShadows = false;
    int previousDemo = m_demo;
    RenderData previousData = m_renderData;
    Camera previousCamera = *m_camera;
    double previousScroll = m_scrollPhase, previousPath = m_pathPhase;
    killTimer(m_timer);
    settings.playPath = false;
    settings.normalMapping = true;
    settings.flatNormal = false;
    settings.normalStrength = 1.f;
    settings.verticalScroll = false;
    settings.nearPlane = 0.1f;
    settings.farPlane = 100.f;
    settings.pathSpeed = 1.f;
    settings.overheadPath = false;
    QJsonArray cases;
    auto capture = [&](const QString &name) {
        auto image = grabFramebuffer();
        if (!image.save(dir.filePath(name + ".png"))) {
            throw std::runtime_error("could not save test image");
        }
        QJsonObject entry;
        entry["image"] = name + ".png";
        entry["normalMapping"] = settings.normalMapping;
        entry["flatNormal"] = settings.flatNormal;
        entry["normalStrength"] = settings.normalStrength;
        entry["scrollTime"] = m_scrollPhase;
        entry["pathPhase"] = m_pathPhase;
        cases.append(entry);
    };
    loadMaterialTest();
    m_scrollPhase = 0;
    settings.normalMapping = false; capture("normal_off");
    settings.normalMapping = true; capture("normal_on");
    settings.flatNormal = true; capture("normal_flat");
    settings.flatNormal = false;
    settings.normalStrength = 0; capture("normal_zero");
    settings.normalStrength = 2; capture("normal_strong");
    settings.normalStrength = 1;
    m_scrollPhase = 0; capture("scroll_t0");
    m_scrollPhase = 2.5; capture("scroll_t2_5");
    m_scrollPhase = -2.5; capture("scroll_reverse");
    m_scrollPhase = 10; capture("scroll_full_wrap");
    settings.verticalScroll = true;
    m_scrollPhase = 2.5; capture("scroll_vertical");
    settings.verticalScroll = false;
    loadCity();
    m_scrollPhase = 0;
    capture("city_free_camera");
    for (int i=0;i<4;i++) {
        m_pathPhase = i/4.0;
        updatePathCamera();
        capture("path_" + QString::number(i));
    }
    settings.overheadPath = true;
    m_pathPhase = 0.125;
    updatePathCamera();
    capture("path_overhead");
    QFile manifest(dir.filePath("cases.json"));
    if (!manifest.open(QIODevice::WriteOnly)) throw std::runtime_error("could not write capture manifest");
    manifest.write(QJsonDocument(cases).toJson());
    settings = previous;
    m_demo = previousDemo;
    m_renderData = std::move(previousData);
    *m_camera = previousCamera;
    m_scrollPhase = previousScroll;
    m_pathPhase = previousPath;
    updateShadowBounds();
    m_elapsedTimer.restart();
    m_timer = startTimer(1000/60);
    update();
}


//shadows
void Realtime::paintTexture(GLuint texture, bool enableFilter) {
    glUseProgram(m_texture_shader);

    glUniform1i(
        glGetUniformLocation(m_texture_shader, "hasShadowMap"),
        m_hasShadowMap ? 1 : 0
        );

    glUniform1i(
        glGetUniformLocation(m_texture_shader, "enableFilter"),
        enableFilter ? 1 : 0
        );

    //depth
    glUniform1i(
        glGetUniformLocation(m_texture_shader, "showDepth"),
        settings.showDepth ? 1 : 0
        );


    glm::mat4 inverseProjection = glm::inverse(m_proj);
    glUniformMatrix4fv(
        glGetUniformLocation(m_texture_shader, "inverseProjection"),
        1,
        GL_FALSE,
        &inverseProjection[0][0]
        );

    glUniform1f(
        glGetUniformLocation(m_texture_shader, "depthDisplayFar"),
        settings.farPlane
        );

    //fog
    glUniform1i(
        glGetUniformLocation(m_texture_shader, "enableFog"),
        settings.enableFog ? 1 : 0
        );

    glUniform1f(
        glGetUniformLocation(m_texture_shader, "fogStart"),
        settings.fogStart
        );

    glUniform1f(
        glGetUniformLocation(m_texture_shader, "fogEnd"),
        settings.fogEnd
        );

    glUniform3fv(
        glGetUniformLocation(m_texture_shader, "fogColor"),
        1,
        &settings.fogColor[0]
        );

    //shadow mapping
    glUniform1i(
        glGetUniformLocation(m_texture_shader, "showShadowMap"),
        settings.showShadowMap ? 1 : 0
        );

    glUniform1i(
        glGetUniformLocation(m_texture_shader, "shadowIsPoint"),
        m_shadowIsPoint ? 1 : 0
        );

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_point_shadow_texture);

    glBindVertexArray(m_fullscreen_vao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_depth_texture);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_shadow_texture);

    bool bloomOn = settings.enableBloom && m_bloom_result != 0;

    glUniform1i(
        glGetUniformLocation(m_texture_shader, "enableBloom"),
        bloomOn ? 1 : 0
        );

    glUniform1f(
        glGetUniformLocation(m_texture_shader, "bloomStrength"),
        settings.bloomStrength
        );

    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, bloomOn ? m_bloom_result : 0);

    glDrawArrays(GL_TRIANGLES, 0, 6);

    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(0);
    glUseProgram(0);
}

void Realtime::drawFullscreenPass(GLuint shader, GLuint input) {
    glUseProgram(shader);
    glBindVertexArray(m_fullscreen_vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glUseProgram(0);
}

void Realtime::makeFBO(){
    GLint previousFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);
    // Task 19: Generate and bind an empty texture, set its min/mag filter interpolation, then unbind
    glGenTextures(1, &m_fbo_texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_fbo_texture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA16F,
        m_fbo_width,
        m_fbo_height,
        0,
        GL_RGBA,
        GL_FLOAT,
        nullptr
        );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    //depth textures
    glGenTextures(1, &m_depth_texture);
    glBindTexture(GL_TEXTURE_2D, m_depth_texture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_DEPTH_COMPONENT24,
        m_fbo_width,
        m_fbo_height,
        0,
        GL_DEPTH_COMPONENT,
        GL_UNSIGNED_INT,
        nullptr
        );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glBindTexture(GL_TEXTURE_2D, 0);

    //create the FBO and attach both textures.
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D,
        m_fbo_texture,
        0
        );

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_2D,
        m_depth_texture,
        0
        );

    //check our FBO
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);
}



void Realtime::makeShadowFBO() {
    GLint previousFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);
    glGenTextures(1, &m_shadow_texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_shadow_texture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_DEPTH_COMPONENT24,
        m_shadow_size,
        m_shadow_size,
        0,
        GL_DEPTH_COMPONENT,
        GL_UNSIGNED_INT,
        nullptr
        );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

    float borderColor[] = {1.f, 1.f, 1.f, 1.f};
    glTexParameterfv(
        GL_TEXTURE_2D,
        GL_TEXTURE_BORDER_COLOR,
        borderColor
        );

    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &m_shadow_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_shadow_fbo);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_2D,
        m_shadow_texture,
        0
        );

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Shadow framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);
}


void Realtime::makePointShadowFBO() {
    GLint previousFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);
    glGenTextures(1, &m_point_shadow_texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_point_shadow_texture);

    for (int face = 0; face < 6; ++face) {
        glTexImage2D(
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
            0,
            GL_DEPTH_COMPONENT24,
            m_point_shadow_size,
            m_point_shadow_size,
            0,
            GL_DEPTH_COMPONENT,
            GL_UNSIGNED_INT,
            nullptr
            );
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE, GL_NONE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    glGenFramebuffers(1, &m_point_shadow_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_point_shadow_fbo);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_CUBE_MAP_POSITIVE_X,
        m_point_shadow_texture,
        0
        );

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Point shadow framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);
}


void Realtime::uploadFrameUniforms() {
    glUseProgram(m_shader);
    glUniform1i(m_textureLocations.enabled, settings.normalMapping);
    glUniform1f(m_textureLocations.strength, settings.normalStrength);

    glUniform1f(m_kaLocation, m_renderData.globalData.ka); //global lighting coefficients
    glUniform1f(m_kdLocation, m_renderData.globalData.kd);
    glUniform1f(m_ksLocation, m_renderData.globalData.ks);

    glm::vec3 cameraPosition(m_camera->getInverseViewMatrix()[3]); // the inverse view matrix stores the camera's world position
    glUniform3f(m_cameraPositionLocation, cameraPosition.x, cameraPosition.y, cameraPosition.z);

    glUniformMatrix4fv(m_viewLocation, 1, GL_FALSE, &m_view[0][0]); // the camera is shared by every object in this frame
    glUniformMatrix4fv(m_projectionLocation, 1, GL_FALSE, &m_proj[0][0]);

    glUniform1f(
        glGetUniformLocation(m_shader, "shadowBias"),
        settings.shadowBias
        );

    glUniform1f(
        glGetUniformLocation(m_shader, "pointShadowFar"),
        m_point_shadow_far
        );

    glUniform1i(glGetUniformLocation(m_shader, "shadowMap"), 2);
    glUniform1i(glGetUniformLocation(m_shader, "pointShadowMap"), 3);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_shadow_texture);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_point_shadow_texture);

    glActiveTexture(GL_TEXTURE0);
}

void Realtime::drawScene() {
    for (const RenderShapeData &shape : m_renderData.shapes) {

        auto mesh = m_meshes.find(shape.primitive.type);

        if (mesh == m_meshes.end()) {  // skip primitive types we have not implemented
            continue;
        }

        glm::mat3 linearTransform(shape.ctm);

        if (glm::determinant(linearTransform) == 0.f) { // a flattened object = no valid inverse normal matrix

            continue;
        }

        glm::mat3 normalMatrix = glm::transpose(glm::inverse(linearTransform));

        glUniformMatrix4fv(m_modelLocation, 1, GL_FALSE, &shape.ctm[0][0]);
        glUniformMatrix3fv(m_normalLocation, 1, GL_FALSE, &normalMatrix[0][0]);
        const auto &material = shape.primitive.material;
        glUniform3f(m_ambientLocation, material.cAmbient.r, material.cAmbient.g, material.cAmbient.b);
        glUniform3f(m_diffuseLocation, material.cDiffuse.r, material.cDiffuse.g, material.cDiffuse.b);
        glUniform3f(m_specularLocation, material.cSpecular.r, material.cSpecular.g, material.cSpecular.b);
        glUniform1f(m_shininessLocation, material.shininess);

        m_textures.bind(shape.surface, settings.flatNormal);
        glUniform1i(m_textureLocations.surface, shape.surface);
        glUniform2f(m_textureLocations.repeat, shape.repeat.x, shape.repeat.y);
        glm::vec2 velocity = shape.scrollVelocity;
        if (settings.verticalScroll && (shape.surface == 3 || shape.surface == 4)) {
            velocity = glm::vec2(0.f, velocity.x != 0.f ? velocity.x : velocity.y);
        }
        // reduce both coordinates before sending them to the shader to keep precision
        double u = m_scrollPhase * velocity.x;
        double v = m_scrollPhase * velocity.y;
        glUniform2f(m_textureLocations.offset, float(u-std::floor(u)), float(v-std::floor(v)));
        glUniform3f(m_textureLocations.emission, shape.emission.r, shape.emission.g, shape.emission.b);
        mesh->second.draw();
    }

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D,0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,0);
    glUseProgram(0);
}



bool Realtime::renderShadowMap(const SceneLightData &light) {
    bool isPoint = light.type == LightType::LIGHT_POINT;
    bool isDirectional = light.type == LightType::LIGHT_DIRECTIONAL;
    bool isSpot = light.type == LightType::LIGHT_SPOT;

    if (!isPoint && !isDirectional && !isSpot) {
        return false;
    }

    if (!isPoint && glm::length(glm::vec3(light.dir)) <= 0.0001f) {
        return false;
    }

    if (isSpot && (light.angle <= 0.f ||
                   light.angle >= glm::radians(90.f))) {
        return false;
    }

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    glActiveTexture(GL_TEXTURE0);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    m_shadowIsPoint = isPoint;
    m_point_shadow_far = glm::max(50.f,
        glm::length(glm::vec3(light.pos) - m_shadow_center) + m_shadow_radius + 1.f
        );

    if (isPoint) {
        renderPointShadowMap(light);
        m_hasShadowMap = true;
        return true;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_shadow_fbo);
    glViewport(0, 0, m_shadow_size, m_shadow_size);
    glClear(GL_DEPTH_BUFFER_BIT);

    glm::vec3 lightDirection = glm::normalize(glm::vec3(light.dir));
    glm::vec3 up(0.f, 1.f, 0.f);

    if (glm::abs(glm::dot(lightDirection, up)) > 0.99f) {
        up = glm::vec3(0.f, 0.f, 1.f);
    }

    glm::mat4 lightView(1.f);
    glm::mat4 lightProjection(1.f);

    if (light.type == LightType::LIGHT_DIRECTIONAL) {
        glm::vec3 center = m_shadow_center;
        float extent = glm::max(10.f, m_shadow_radius);
        glm::vec3 lightPosition = center - lightDirection * glm::max(20.f, m_shadow_radius + 2.f);

        lightView = glm::lookAt(lightPosition, center, up);

        lightProjection = glm::ortho(
            -extent, extent,
            -extent, extent,
            0.1f, glm::max(50.f, 2.f * m_shadow_radius + 4.f)
            );
    } else {
        glm::vec3 lightPosition = glm::vec3(light.pos);

        lightView = glm::lookAt(
            lightPosition,
            lightPosition + lightDirection,
            up
            );

        lightProjection = glm::perspective(
            2.f * light.angle,
            1.f,
            0.1f,
            m_point_shadow_far
            );
    }

    m_lightSpaceMatrix = lightProjection * lightView;

    glUseProgram(m_shadow_shader);

    glUniform1i(
        glGetUniformLocation(m_shadow_shader, "pointShadowPass"),
        0
        );

    glUniformMatrix4fv(
        glGetUniformLocation(m_shadow_shader, "lightSpaceMatrix"),
        1,
        GL_FALSE,
        &m_lightSpaceMatrix[0][0]
        );

    drawShadowScene();

    glUseProgram(0);
    m_hasShadowMap = true;
    return true;
}

void Realtime::renderPointShadowMap(const SceneLightData &light) {
    glm::vec3 lightPosition = glm::vec3(light.pos);

    glm::mat4 lightProjection = glm::perspective(
        glm::radians(90.f),
        1.f,
        0.1f,
        m_point_shadow_far
        );

    glm::vec3 directions[6] = {
        glm::vec3( 1.f,  0.f,  0.f),
        glm::vec3(-1.f,  0.f,  0.f),
        glm::vec3( 0.f,  1.f,  0.f),
        glm::vec3( 0.f, -1.f,  0.f),
        glm::vec3( 0.f,  0.f,  1.f),
        glm::vec3( 0.f,  0.f, -1.f)
    };

    glm::vec3 upDirections[6] = {
        glm::vec3(0.f, -1.f,  0.f),
        glm::vec3(0.f, -1.f,  0.f),
        glm::vec3(0.f,  0.f,  1.f),
        glm::vec3(0.f,  0.f, -1.f),
        glm::vec3(0.f, -1.f,  0.f),
        glm::vec3(0.f, -1.f,  0.f)
    };

    glBindFramebuffer(GL_FRAMEBUFFER, m_point_shadow_fbo);
    glViewport(0, 0, m_point_shadow_size, m_point_shadow_size);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    glUseProgram(m_shadow_shader);

    glUniform1i(
        glGetUniformLocation(m_shadow_shader, "pointShadowPass"),
        1
        );

    glUniform3fv(
        glGetUniformLocation(m_shadow_shader, "pointLightPosition"),
        1,
        &lightPosition[0]
        );

    glUniform1f(
        glGetUniformLocation(m_shadow_shader, "pointShadowFar"),
        m_point_shadow_far
        );

    for (int face = 0; face < 6; ++face) {
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
            m_point_shadow_texture,
            0
            );

        glClear(GL_DEPTH_BUFFER_BIT);

        glm::mat4 lightView = glm::lookAt(
            lightPosition,
            lightPosition + directions[face],
            upDirections[face]
            );

        glm::mat4 lightSpaceMatrix = lightProjection * lightView;

        glUniformMatrix4fv(
            glGetUniformLocation(m_shadow_shader, "lightSpaceMatrix"),
            1,
            GL_FALSE,
            &lightSpaceMatrix[0][0]
            );

        drawShadowScene();
    }

    glUseProgram(0);
}

void Realtime::drawShadowScene() {
    for (const RenderShapeData &shape : m_renderData.shapes) {
        auto mesh = m_meshes.find(shape.primitive.type);
        if (mesh == m_meshes.end() ||
            glm::determinant(glm::mat3(shape.ctm)) == 0.f) {
            continue;
        }
        glUniformMatrix4fv(
            glGetUniformLocation(m_shadow_shader, "model"),
            1,
            GL_FALSE,
            &shape.ctm[0][0]
            );
        mesh->second.draw();
    }
}

void Realtime::updateShadowBounds() {
    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());
    bool hasShape = false;
    for (const RenderShapeData &shape : m_renderData.shapes) {
        if (m_meshes.find(shape.primitive.type) == m_meshes.end() || glm::determinant(glm::mat3(shape.ctm)) == 0.f) {
            continue;
        }
        for (int x : {-1, 1}) for (int y : {-1, 1}) for (int z : {-1, 1}) {
            glm::vec3 corner = glm::vec3(shape.ctm * glm::vec4(
                0.5f * x, 0.5f * y, 0.5f * z, 1.f
                ));
            minimum = glm::min(minimum, corner);
            maximum = glm::max(maximum, corner);
        }
        hasShape = true;
    }
    m_shadow_center = hasShape ? (minimum + maximum) * 0.5f : glm::vec3(0.f);
    m_shadow_radius = hasShape ? glm::length(maximum - minimum) * 0.5f + 1.f : 1.f;
}

void Realtime::makeBloomTargets() {
    GLint previousFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);
    m_bright_texture = createColorTexture(m_fbo_width, m_fbo_height, GL_RGBA16F, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, m_bright_texture, 0);
    GLenum sceneBuffers[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, sceneBuffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "error: scene framebuffer (w glow output) is not complete" << std::endl;
    }

    m_blur_width = std::max(1, m_fbo_width / 2);
    m_blur_height = std::max(1, m_fbo_height / 2);

    for (int i = 0; i < 2; i++) {
        m_blur_texture[i] = createColorTexture(m_blur_width, m_blur_height, GL_RGBA16F, GL_LINEAR);
        glGenFramebuffers(1, &m_blur_fbo[i]);
        glBindFramebuffer(GL_FRAMEBUFFER, m_blur_fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_blur_texture[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::cerr << "error: blur framebuffer is not complete" << std::endl;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);
}

void Realtime::deleteBloomTargets() {
    glDeleteTextures(1, &m_bright_texture);
    glDeleteTextures(2, m_blur_texture);
    glDeleteFramebuffers(2, m_blur_fbo);

    m_bright_texture = 0;
    m_blur_texture[0] = 0;
    m_blur_texture[1] = 0;
    m_blur_fbo[0] = 0;
    m_blur_fbo[1] = 0;
}

GLuint Realtime::runBloomBlur() {
    glViewport(0, 0, m_blur_width, m_blur_height);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(m_blur_shader);
    glBindVertexArray(m_fullscreen_vao);
    glActiveTexture(GL_TEXTURE0);

    GLint horizontalLocation = glGetUniformLocation(m_blur_shader, "horizontal");
    GLuint source = m_bright_texture;
    int target = 0;
    bool horizontal = true;

    for (int pass = 0; pass < 10; pass++) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_blur_fbo[target]);
        glUniform1i(horizontalLocation, horizontal ? 1 : 0);
        glBindTexture(GL_TEXTURE_2D, source);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        source = m_blur_texture[target];
        target = 1 - target;
        horizontal = !horizontal;
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);

    return source;
}

void Realtime::makeGBuffer() {
    GLint previousFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);

    m_gbuffer_texture[0] = createColorTexture(m_fbo_width, m_fbo_height, GL_RGBA32F, GL_NEAREST);
    for (int i = 1; i < 5; i++) {
        m_gbuffer_texture[i] = createColorTexture(m_fbo_width, m_fbo_height, GL_RGBA16F, GL_NEAREST);
    }

    glGenFramebuffers(1, &m_gbuffer_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_gbuffer_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_fbo_texture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, m_bright_texture, 0);
    for (int i = 0; i < 5; i++) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2 + i, GL_TEXTURE_2D, m_gbuffer_texture[i], 0);
    }
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth_texture, 0);

    GLenum buffers[7] = {
        GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3,
        GL_COLOR_ATTACHMENT4, GL_COLOR_ATTACHMENT5, GL_COLOR_ATTACHMENT6
    };
    glDrawBuffers(7, buffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "error: G-buffer framebuffer is not complete" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);
}

void Realtime::deleteGBuffer() {
    glDeleteTextures(5, m_gbuffer_texture);
    glDeleteFramebuffers(1, &m_gbuffer_fbo);

    for (int i = 0; i < 5; i++) {
        m_gbuffer_texture[i] = 0;
    }
    m_gbuffer_fbo = 0;
}

void Realtime::makePostTargets() {
    GLint previousFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFBO);
    for (int i = 0; i < 2; i++) {
        m_post_texture[i] = createColorTexture(m_fbo_width, m_fbo_height, GL_RGBA16F, GL_NEAREST);
        glGenFramebuffers(1, &m_post_fbo[i]);
        glBindFramebuffer(GL_FRAMEBUFFER, m_post_fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_post_texture[i], 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, previousFBO);
}

void Realtime::deletePostTargets() {
    glDeleteTextures(2, m_post_texture);
    glDeleteFramebuffers(2, m_post_fbo);
    m_post_texture[0] = m_post_texture[1] = 0;
    m_post_fbo[0] = m_post_fbo[1] = 0;
}

GLuint Realtime::loadLUT(const QString &path) {
    QImage img = QImage(path).convertToFormat(QImage::Format_RGBA8888).mirrored();
    int n = img.height();
    std::vector<uchar> data(size_t(n) * n * n * 4);

    for (int b = 0; b < n; b++) { // blue slice
        for (int g = 0; g < n; g++) { // green row
            const uchar *row = img.constScanLine(g);
            std::memcpy(&data[size_t((b * n + g) * n) * 4], row + b * n * 4, n * 4); // red
        }
    }
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_3D, tex);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, n, n, n, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_3D, 0);
    return tex;
}

void Realtime::renderForward() {
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_fbo_width, m_fbo_height);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(m_shader);
    uploadFrameUniforms();
    glUniform1i(glGetUniformLocation(m_shader, "geometryPass"), 0);
    glUniform1i(glGetUniformLocation(m_shader, "ambientPass"), 1);
    glUniform1i(glGetUniformLocation(m_shader, "enableShadows"), 0);

    drawScene();

    for (const SceneLightData &light : m_renderData.lights) {
        if (light.type != LightType::LIGHT_DIRECTIONAL &&
            light.type != LightType::LIGHT_POINT && light.type != LightType::LIGHT_SPOT) {
            continue;
        }
        bool shadowReady = false;

        if (settings.enableShadows || settings.showShadowMap) {
            shadowReady = renderShadowMap(light);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glViewport(0, 0, m_fbo_width, m_fbo_height);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_EQUAL);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
        glUseProgram(m_shader);
        glUniform1i(glGetUniformLocation(m_shader, "ambientPass"), 0);

        uploadLightUniforms(
            light,
            settings.enableShadows && shadowReady
            );

        drawScene();
    }
}

void Realtime::renderDeferred() {
    glBindFramebuffer(GL_FRAMEBUFFER, m_gbuffer_fbo);
    glViewport(0, 0, m_fbo_width, m_fbo_height);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float zero[4] = {0.f, 0.f, 0.f, 0.f};
    for (int i = 2; i < 7; i++) {
        glClearBufferfv(GL_COLOR, i, zero);
    }

    glUseProgram(m_shader);
    uploadFrameUniforms();
    glUniform1i(glGetUniformLocation(m_shader, "geometryPass"), 1);
    glUniform1i(glGetUniformLocation(m_shader, "ambientPass"), 1);
    glUniform1i(glGetUniformLocation(m_shader, "enableShadows"), 0);
    drawScene();
    glUseProgram(m_shader);
    glUniform1i(glGetUniformLocation(m_shader, "geometryPass"), 0);
    glUseProgram(0);

    for (const SceneLightData &light : m_renderData.lights) {
        if (light.type != LightType::LIGHT_DIRECTIONAL &&
            light.type != LightType::LIGHT_POINT && light.type != LightType::LIGHT_SPOT) {
            continue;
        }
        bool shadowReady = false;

        if (settings.enableShadows || settings.showShadowMap) {
            shadowReady = renderShadowMap(light);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glViewport(0, 0, m_fbo_width, m_fbo_height);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
        glUseProgram(m_lighting_shader);
        uploadDeferredLight(light, settings.enableShadows && shadowReady);

        for (int i = 0; i < 5; i++) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, m_gbuffer_texture[i]);
        }
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, m_shadow_texture);
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_CUBE_MAP, m_point_shadow_texture);

        glBindVertexArray(m_fullscreen_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
    }
        glActiveTexture(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    for (int i = 5; i >= 0; i--) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glUseProgram(0);
}

void Realtime::uploadDeferredLight(const SceneLightData &light, bool useShadows) {
    int type = 1;
    if (light.type == LightType::LIGHT_DIRECTIONAL) {
        type = 0;
    }
    if (light.type == LightType::LIGHT_SPOT) {
        type = 2;
    }

    GLuint p = m_lighting_shader;

    glUniform1i(glGetUniformLocation(p, "light.type"), type);
    glUniform3f(glGetUniformLocation(p, "light.color"), light.color.r, light.color.g, light.color.b);
    glUniform3f(glGetUniformLocation(p, "light.position"), light.pos.x, light.pos.y, light.pos.z);
    glUniform3f(glGetUniformLocation(p, "light.direction"), light.dir.x, light.dir.y, light.dir.z);
    glUniform3f(glGetUniformLocation(p, "light.attenuation"), light.function.x, light.function.y, light.function.z);
    glUniform1f(glGetUniformLocation(p, "light.angle"), light.angle);
    glUniform1f(glGetUniformLocation(p, "light.penumbra"), light.penumbra);

    glUniform1f(glGetUniformLocation(p, "k_d"), m_renderData.globalData.kd);
    glUniform1f(glGetUniformLocation(p, "k_s"), m_renderData.globalData.ks);

    glm::vec3 cameraPosition(m_camera->getInverseViewMatrix()[3]);
    glUniform3f(glGetUniformLocation(p, "cameraPosition"), cameraPosition.x, cameraPosition.y, cameraPosition.z);

    glUniformMatrix4fv(glGetUniformLocation(p, "lightSpaceMatrix"), 1, GL_FALSE, &m_lightSpaceMatrix[0][0]);
    glUniform1i(glGetUniformLocation(p, "enableShadows"), useShadows ? 1 : 0);
    glUniform1f(glGetUniformLocation(p, "shadowBias"), settings.shadowBias);
    glUniform1f(glGetUniformLocation(p, "pointShadowFar"), m_point_shadow_far);
}
