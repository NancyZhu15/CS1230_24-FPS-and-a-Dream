#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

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
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
