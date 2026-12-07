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

#include <array>
#include <map>        // Bryce SCROLL
#include <string>     // Bryce SCROLL
#include <memory>
#include <vector>
#include "camera/camera.h"
#include "gl/shapebuffer.h"
#include "shapes/shape.h"
#include "utils/sceneparser.h"
#include "particles/particlesystem.h"   // Bryce PARTICLE

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void sceneChanged();
    void settingsChanged();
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

    struct UniformLocations { GLint model, normal, view, proj, cameraPos, cAmbient, cDiffuse, cSpecular, shininess; };

    // ---- Final project: render passes ----
    struct SceneFBO {
        GLuint fbo = 0;
        GLuint colorTex = 0;
        GLuint depthTex = 0;      // Depth Buffers: sampleable depth
        int width = 0, height = 0;
    };
    void createSceneFBO(int width, int height);
    void destroySceneFBO();
    void createFullscreenQuad();
    void renderScenePass();
    void renderCompositePass();

    SceneFBO m_sceneFBO;
    GLuint m_postShader = 0;
    GLuint m_quadVAO = 0, m_quadVBO = 0;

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

    static constexpr int kNumShapeTypes = 4; // cube, cone, cylinder, sphere
    static constexpr int kNumLodLevels = 3;  // full, 1/2, 1/4 tessellation
    static constexpr int kMaxLights = 8;
    static constexpr int kObjectBudget = 30; // count LOD starts reducing detail above this
    bool m_glInitialized = false, m_sceneLoaded = false;
    TessellationKey m_tessKey;
    GLuint m_shader = 0;
    UniformLocations m_uniforms{};
    std::array<std::unique_ptr<Shape>, kNumShapeTypes> m_shapes;
    // m_shapeBuffers[type][lod]. Without distance LOD only level 0 holds data.
    std::array<std::array<ShapeBuffer, kNumLodLevels>, kNumShapeTypes> m_shapeBuffers;
    Camera m_camera;
    RenderData m_renderData;
    std::vector<DrawObject> m_objects;

    //Bryce SCROLL -------------------------------------------------
    float m_seconds = 0.f;                       // seconds since start (same name as McCormick's)
    std::map<std::string, GLuint> m_textures;    // loaded once per file; 0 = failed to load
    GLuint loadTexture(const std::string &filename);
    void setTextureUniforms(const SceneMaterial &material);
    static constexpr int kColorTextureUnit = 5;  // shadows use 2, McCormick's normal maps 2-4


    // Bryce PARTICLE
    ParticleSystem m_particles;
    static constexpr int kMaxParticles = 10000;
    void uploadFireworkLights();   // adds firework lights after the scene's lights, every frame


    // Bryce FOG
    void setFogUniforms();
    // end BRYCE ---------------------------
};
