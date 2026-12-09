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
#include <functional>

#include <array>
#include <map>        // Bryce SCROLL
#include <string>     // Bryce SCROLL
#include <memory>
#include <vector>
#include "camera/camera.h"
#include "gl/shapebuffer.h"
#include "shapes/shape.h"
#include "utils/sceneparser.h"
#include "camera/camerapath.h"
#include "lsystem/trees.h"
#include "postprocessing/colorgrading.h"
#include "particles/particlesystem.h"   // Bryce PARTICLE

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();
    void settingsChanged();
    void saveViewportImage(std::string filePath);

    // ---- Record mode (main.cpp --record): fixed time step, scripted camera
    void setManualTime(bool on) { m_manualTime = on; }
    void advance(float dt);
    void startCameraPath();
    void setCameraPose(const glm::vec3 &pos, const glm::vec3 &look);
    void launchFireworkAt(const glm::vec3 &pos, bool big);

    std::function<void()> onTogglesChanged;
    bool isCameraPathPlaying() const { return m_cameraPath. isPlaying(); }
    void setCameraPathPlaying(bool play);
    void restartCameraPath();
    void setInstancing(bool on);
    void setLSystemTrees(bool on);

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

    struct DrawObject {
        int shapeIndex;
        glm::mat4 modelMatrix;
        glm::mat3 normalMatrix;
        SceneMaterial material;
        glm::vec3 center;        // world-space centre (for distance LOD)
        float radius;            // world-space bounding-sphere radius (for distance LOD)
    };

    // Everything the shape buffers depend on; buffers are rebuilt only when it changes
    struct TessellationKey {
        int param1 = -1, param2 = -1;
        bool distanceLod = false, countLod = false;
        size_t objectCount = 0;  // only meaningful when countLod is on
        bool operator==(const TessellationKey &) const = default;
    };

    struct UniformLocations {
        GLint model, normal, view, proj, cameraPos;
        GLint cAmbient, cDiffuse, cSpecular, shininess, cEmissive;
        GLint sphereMapping, useInstancing;
        GLint time, isWater, normalMapping;
    };

    // ---- Final project: render passes ----
    struct SceneFBO {
        GLuint fbo = 0;
        GLuint colorTex = 0;
        GLuint depthTex = 0;      // Depth Buffers: sampleable depth
        int width = 0, height = 0;
    };
    GLuint createColorTexture(int width, int height);
    void createFBO(SceneFBO &target, int width, int height, bool hasDepth);
    void destroyFBO(SceneFBO &target);
    SceneFBO &getNextPostProcessFBO(GLuint inputTexture);
    void createFullscreenQuad();

    void renderScenePass();
    void beginPostProcessPass(GLuint shader, GLuint colorTex, GLuint depthTex, GLuint outputFBO, int width, int height, int x = 0, int y = 0);
    void renderCompositePass(GLuint colorTex, GLuint outputFBO, int width, int height, int x, int y);
    void endPostProcessPass();

    SceneFBO m_sceneFBO;
    SceneFBO m_postProcessFBOs[2]; // one to read, one to write

    GLuint m_postShader = 0;
    GLuint m_quadVAO = 0, m_quadVBO = 0;

    // reflections:
    SceneFBO m_reflectionFBO;
    glm::mat4 m_reflectionViewProj{1.f};
    bool m_renderingReflection = false;
    void renderReflectionPass();
    glm::mat4 m_reflectionView{1.f};
    glm::vec3 m_reflectionCameraPos{0.f};
    float m_waterHeight = 0.07f;

    static constexpr int kReflectionTextureUnit = 7;
    // sky:
    GLuint m_skyShader = 0;
    void renderSkyPass(const glm::mat4 &view, const glm::mat4 &proj, const glm::vec3 &cameraPos, int width, int height);

    // ---- Shadow Mapping ----
    struct ShadowFBO { GLuint fbo = 0; GLuint depthTex = 0; int size = 0; };
    void createShadowFBO(int size);
    void destroyShadowFBO();
    bool computeLightSpaceMatrix(glm::mat4 &out) const;  // false if no shadow-casting light
    void renderShadowPass(const glm::mat4 &lightSpace);

    ShadowFBO m_shadowFBO;
    GLuint m_shadowShader = 0;
    int m_shadowLightIndex = -1;        // first directional light, else first spot light
    glm::vec3 m_sceneCenter{0.f};
    float m_sceneRadius = 1.f;
    glm::mat4 m_lightSpaceMatrix{1.f};
    bool m_hasShadowLight = false;

    // Frame timing (soft shadow performance tests)
    QElapsedTimer m_frameTimer;
    double m_frameTimeAccumMs = 0.0;
    int m_frameTimeCount = 0;

    void loadScene();
    void uploadSceneUniforms();
    void updateTessellation();
    int lodLevel(const DrawObject &obj) const;   // extra credit: distance-based LOD
    static int shapeIndex(PrimitiveType type);
    void setupCameraPath();
    void renderObjectsOneByOne();
    void renderObjectsInstanced();
    void addLSystemTrees(const std::vector<TreePlacement> &scenePlants);

    static constexpr float kCameraPathSpeed = 1.2f;
    static constexpr int kNumShapeTypes = 8;
    static constexpr int kPlantSphereIndex = 6;
    static constexpr int kPlantCylinderIndex = 7;
    static constexpr int kGeodesicIndex = 4;
    static constexpr int kLagoonIndex = 5;
    static constexpr int kNumLodLevels = 3;  // full, 1/2, 1/4 tessellation
    static constexpr int kMaxLights = 8;
    static constexpr int kObjectBudget = 30; // count LOD starts reducing detail above this
    static constexpr int kNormalMapUnit = 2;
    static constexpr int kWaterNormalUnit = 3;
    static constexpr int kGroundNormalUnit = 4;
    static constexpr int kTreeIterations = 4;
    static constexpr float kPlantDetail = 0.5f;
    static constexpr float kMinCameraHeight = 1.5f;

    QElapsedTimer m_fpsTimer;
    int m_frameCount = 0;
    int m_drawCalls = 0;
    double m_renderMs = 0.0;
    GLuint m_detailNormalMap = 0;
    GLuint m_waterNormalMap = 0;
    GLuint m_groundNormalMap = 0;
    float m_seconds = 0.f;
    bool m_manualTime = false;   // record mode: only advance() moves time
    bool m_glInitialized = false, m_sceneLoaded = false;
    TessellationKey m_tessKey;
    GLuint m_shader = 0;
    UniformLocations m_uniforms{};
    std::array<std::unique_ptr<Shape>, kNumShapeTypes> m_shapes;
    // m_shapeBuffers[type][lod]. Without distance LOD only level 0 holds data.
    std::array<std::array<ShapeBuffer, kNumLodLevels>, kNumShapeTypes> m_shapeBuffers;
    std::array<std::array<std::vector<float>, kNumLodLevels>, kNumShapeTypes> m_instanceData;
    bool m_instancesDirty = true;
    bool m_lastDistanceLod = false;
    Camera m_camera;
    CameraPath m_cameraPath;
    glm::vec3 m_pathCenter = glm::vec3(0.f);
    float m_pathRadius = 1.f;
    RenderData m_renderData;
    std::vector<DrawObject> m_objects;

    // Color Grading
    ColorGrading m_colorGrading;
    GLuint m_colorGradingShader = 0;
    GLuint renderColorGradingPass(GLuint inputTexture);

    // HDR
    GLuint m_toneMappingShader = 0;
    GLuint renderDynamicRangePass(GLuint inputTexture, bool enableHDR);

    // Bloom
    GLuint m_bloomExtractShader = 0;
    GLuint renderBloomExtractPass(GLuint inputTexture);
    GLuint m_bloomBlurShader = 0;
    void renderBloomBlurPass(GLuint inputTexture, SceneFBO &target, bool horizontal);
    GLuint m_bloomDownsampleShader = 0;
    void renderBloomDownsamplePass(GLuint inputTexture, SceneFBO &target);
    GLuint m_bloomCombineShader = 0;
    GLuint renderBloomCombinePass(GLuint inputTexture);

    static constexpr int BLOOM_LEVELS = 3;
    struct BloomLevel {
        SceneFBO buffer;
        SceneFBO temp;
    };
    SceneFBO m_bloomExtractFBO;
    BloomLevel m_bloomLevels[BLOOM_LEVELS];

    void createBloomFBOs(int width, int height);
    void destroyBloomFBOs();
    void generateBloomTextures(GLuint inputTexture);

    //Bryce SCROLL -------------------------------------------------
    std::map<std::string, GLuint> m_textures;    // loaded once per file; 0 = failed to load
    GLuint loadTexture(const std::string &filename);
    void setTextureUniforms(const SceneMaterial &material);
    void drawSingleObject(const DrawObject &obj);   // one non-instanced draw (textured objects)
    static constexpr int kColorTextureUnit = 5;  // McCormick's normal maps use 2-4
    static constexpr int kShadowMapUnit = 6;     // Khadija's shadow map (was 2, clashed with normalMap)


    // Bryce PARTICLE
    void renderParticlePass();
    ParticleSystem m_particles;
    static constexpr int kMaxParticles = 10000;
    void uploadFireworkLights();   // adds firework lights after the scene's lights, every frame


    // Bryce FOG
    GLuint renderFogPass(GLuint inputTexture);
    void setFogUniforms(bool enabled);
    // end BRYCE ---------------------------
};
