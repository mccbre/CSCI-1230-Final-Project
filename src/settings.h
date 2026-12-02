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
    // ---- Final project feature toggles ----
    bool showDepth = false;   // Depth Buffers: show linearized depth instead of color
    bool enablePostProcess = false; // Post Processing
    bool enableColorGrading = false; // Color Grading
    float gradingTime = 1.f; // Set Night as default
    bool enableHDR = false;
    float exposure = 1.0f;
    bool enableBloom = false;
    float bloomIntensity = 0.8f;
    float bloomThreshold = 0.7f;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
