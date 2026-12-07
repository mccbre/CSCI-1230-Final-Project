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
    // Shadow Mapping
    bool shadowsEnabled = false;
    int shadowMapResolution = 2048;
    float shadowBias = 0.005f;
    bool showShadowMap = false;     // debug: show the light's depth map
    // Realtime Soft Shadows
    int softShadowMode = 0;         // 0 = hard, 1 = PCF, 2 = PCSS
    int pcfRadius = 1;              // PCF kernel = (2r+1) x (2r+1)
    float lightSize = 0.02f;        // PCSS light size (shadow-map UV units)
    // Performance tests
    bool printFrameTime = false;


    // Bryce FOG
    bool fogEnabled = false;
    int fogMode = 0;                // 0 linear, 1 exponential, 2 exponential squared
    float fogColor[3] = {0.08f, 0.09f, 0.13f};
    float fogStart = 2.f;
    float fogEnd = 10.f;
    float fogDensity = 0.25f;

    // Bryce Particles
    bool particlesEnabled = true;
    // END BRYCES
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
