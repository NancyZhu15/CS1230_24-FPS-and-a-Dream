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
    m_lightCountLocation = glGetUniformLocation(m_shader, "lightCount");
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
    m_textures.initialize();
    m_streetPath.setPoints(streetPath());
    m_overheadPath.setPoints(overheadPath());

    for (int i = 0; i < 8; i++) {  // find the light uniforms once

        std::string prefix = "lights[" + std::to_string(i) + "].";
        auto &locations = m_lightLocations[i];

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
    updateMeshes();
    loadCity();
}

// send up to eight lights and their properties to the active shader as uniforms
void Realtime::uploadLights() {

    int count = 0;

    for (const SceneLightData &light : m_renderData.lights) {

        if (count == 8) {

            break;
        }

        int type;

        if (light.type == LightType::LIGHT_DIRECTIONAL) {

            type = 0;
        } else if (light.type == LightType::LIGHT_POINT) {

            type = 1;
        } else if (light.type == LightType::LIGHT_SPOT) {

            type = 2;
        } else {

            continue;
        }

        const auto &locations = m_lightLocations[count];

        glUniform1i(locations.type, type);
        glUniform3f(locations.color, light.color.r, light.color.g, light.color.b);
        glUniform3f(locations.position, light.pos.x, light.pos.y, light.pos.z);
        glUniform3f(locations.direction, light.dir.x, light.dir.y, light.dir.z);
        glUniform3f(locations.attenuation, light.function.x, light.function.y, light.function.z);
        glUniform1f(locations.angle, light.angle);
        glUniform1f(locations.penumbra, light.penumbra);

        count++;
    }

    glUniform1i(m_lightCountLocation, count);
}

// clear the frame, upload camera and lighting settings, then draw each object with its transformation and material
void Realtime::paintGL() {

    // Students: anything requiring OpenGL calls every frame should be done here

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!m_camera || m_shader == 0) {
        return;
    }

    float nearPlane = settings.nearPlane;  // avoid an invalid projection while changing the clipping sliders
    float farPlane = settings.farPlane;

    if (nearPlane <= 0.f || farPlane <= nearPlane) {

        return;
    }

    glm::mat4 view = m_camera->getViewMatrix();
    glm::mat4 projection = m_camera->getProjectionMatrix(nearPlane, farPlane);

    glUseProgram(m_shader);
    glUniform1i(m_textureLocations.enabled, settings.normalMapping);
    glUniform1f(m_textureLocations.strength, settings.normalStrength);

    glUniform1f(m_kaLocation, m_renderData.globalData.ka); //global lighting coefficients
    glUniform1f(m_kdLocation, m_renderData.globalData.kd);
    glUniform1f(m_ksLocation, m_renderData.globalData.ks);

    glm::vec3 cameraPosition(m_camera->getInverseViewMatrix()[3]); // the inverse view matrix stores the camera's world position
    glUniform3f(m_cameraPositionLocation, cameraPosition.x, cameraPosition.y, cameraPosition.z);

    if (m_lightsDirty) { // the scene lights stay the same while the camera moves

        uploadLights();
        m_lightsDirty = false;
    }

    glUniformMatrix4fv(m_viewLocation, 1, GL_FALSE, &view[0][0]); // the camera is shared by every object in this frame
    glUniformMatrix4fv(m_projectionLocation, 1, GL_FALSE, &projection[0][0]);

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

void Realtime::resizeGL(int w, int h) {
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here

    if (m_camera) { // keep the projection matched to the window dimensions

        m_camera->setViewportSize(w, h);
    }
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
    m_lightsDirty = true;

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
    m_lightsDirty = true;
    update();
}

void Realtime::loadMaterialTest() {
    m_demo = 1;
    m_renderData = makeMaterialTest();
    settings.playPath = false;
    resetCamera();
    m_lightsDirty = true;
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
    m_lightsDirty = true;
    m_elapsedTimer.restart();
    m_timer = startTimer(1000/60);
    update();
}
