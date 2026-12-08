#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>
#include <glm/glm.hpp>

struct Settings {
    std::string sceneFilePath;
    int shapeParameter1 = 1;
    int shapeParameter2 = 1;
    float nearPlane = 1;
    float farPlane = 1;
    bool perPixelFilter = false;
    bool kernelBasedFilter = false;
    bool extraCredit1 = false;
    bool extraCredit2 = false;
    bool extraCredit3 = false;
    bool extraCredit4 = false;

    // project 6 controls
    bool normalMapping = true;
    bool flatNormal = false;
    float normalStrength = 1.f;
    bool scrolling = true;
    float scrollSpeed = 1.f;
    bool verticalScroll = false;
    bool playPath = false;
    bool overheadPath = false;
    float pathSpeed = 1.f; // loops per thirty seconds; negative plays backward
    // Project 6: depth, fog, and shadows.
    bool showDepth = false;

    bool enableFog = false;
    float fogStart = 5.f;
    float fogEnd = 30.f;
    glm::vec3 fogColor = glm::vec3(0.12f, 0.12f, 0.18f);

    bool showShadowMap = false;

    bool enableShadows = false;
    float shadowBias = 0.0005f;

    bool enableBloom = false;
    float bloomStrength = 1.5f;
    bool enableDeferred = false;

    bool outlines = false;
    bool retro = false;
    bool colorGrading = false;
    int lutIndex = 0;
    float gradeIntensity = 1.f;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
