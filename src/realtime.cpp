#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <algorithm>
#include <cmath>
#include <iostream>
#include "settings.h"
#include "shapes/primitives.h"
#include "utils/shaderloader.h"
#include <QImage>   // BRYCE SCROLLS!!!!!
#include <limits>
#include "utils/transforms.h"

namespace {
    // Hand-written light matrices (same conventions as Camera; no glm::lookAt etc.)
    glm::mat4 lookAtMatrix(const glm::vec3 &eye, const glm::vec3 &target, glm::vec3 up) {
        glm::vec3 w = glm::normalize(eye - target);
        if (std::abs(glm::dot(up, w)) > 0.99f) up = glm::vec3(1.f, 0.f, 0.f);  // light pointing straight down
        glm::vec3 u = glm::normalize(glm::cross(up, w));
        glm::vec3 v = glm::cross(w, u);
        glm::mat4 rotation(
            u.x, v.x, w.x, 0.f,
            u.y, v.y, w.y, 0.f,
            u.z, v.z, w.z, 0.f,
            0.f, 0.f, 0.f, 1.f);
        return rotation * transforms::translate(-eye);
    }

    glm::mat4 orthoMatrix(float halfW, float halfH, float n, float f) {
        glm::mat4 m(1.f);
        m[0][0] = 1.f / halfW;
        m[1][1] = 1.f / halfH;
        m[2][2] = -2.f / (f - n);
        m[3][2] = -(f + n) / (f - n);
        return m;
    }

    glm::mat4 perspectiveMatrix(float fovY, float aspect, float n, float f) {
        float t = 1.f / std::tan(fovY / 2.f);
        glm::mat4 m(0.f);
        m[0][0] = t / aspect;
        m[1][1] = t;
        m[2][2] = (f + n) / (n - f);
        m[2][3] = -1.f;
        m[3][2] = 2.f * f * n / (n - f);
        return m;
    }
} // namespace

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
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

    // Indexed by shapeIndex(); no GL calls here, so this is safe in the constructor
    m_shapes[shapeIndex(PrimitiveType::PRIMITIVE_CUBE)]     = std::make_unique<Cube>();
    m_shapes[shapeIndex(PrimitiveType::PRIMITIVE_CONE)]     = std::make_unique<Cone>();
    m_shapes[shapeIndex(PrimitiveType::PRIMITIVE_CYLINDER)] = std::make_unique<Cylinder>();
    m_shapes[shapeIndex(PrimitiveType::PRIMITIVE_SPHERE)]   = std::make_unique<Sphere>();
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    for (auto &lods : m_shapeBuffers) {
        for (ShapeBuffer &buffer : lods) buffer.destroy();
    }
    glDeleteProgram(m_shader);

    destroySceneFBO();
    glDeleteBuffers(1, &m_quadVBO);
    glDeleteVertexArrays(1, &m_quadVAO);
    glDeleteProgram(m_postShader);

    destroyShadowFBO();
    glDeleteProgram(m_shadowShader);

    // SCROLLING BRYCE
    for (auto &[name, texture] : m_textures) {
        if (texture) glDeleteTextures(1, &texture);
    }
    m_textures.clear();
    // BRYCE

    m_particles.cleanup();   // BRYCE PARTICLES

    this->doneCurrent();
}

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
    glClearColor(0.f, 0.f, 0.f, 1.f);

    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/default.vert",
                                                 ":/resources/shaders/default.frag");
    m_uniforms.model     = glGetUniformLocation(m_shader, "modelMatrix");
    m_uniforms.normal    = glGetUniformLocation(m_shader, "normalMatrix");
    m_uniforms.view      = glGetUniformLocation(m_shader, "viewMatrix");
    m_uniforms.proj      = glGetUniformLocation(m_shader, "projMatrix");
    m_uniforms.cameraPos = glGetUniformLocation(m_shader, "cameraPosition");
    m_uniforms.cAmbient  = glGetUniformLocation(m_shader, "cAmbient");
    m_uniforms.cDiffuse  = glGetUniformLocation(m_shader, "cDiffuse");
    m_uniforms.cSpecular = glGetUniformLocation(m_shader, "cSpecular");
    m_uniforms.shininess = glGetUniformLocation(m_shader, "shininess");

    for (auto &lods : m_shapeBuffers) {
        for (ShapeBuffer &buffer : lods) buffer.create();
    }

    m_postShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                     ":/resources/shaders/postprocess.frag");
    glUseProgram(m_postShader);
    glUniform1i(glGetUniformLocation(m_postShader, "colorTex"), 0);
    glUniform1i(glGetUniformLocation(m_postShader, "depthTex"), 1);
    glUseProgram(0);
    createFullscreenQuad();

    m_shadowShader = ShaderLoader::createShaderProgram(":/resources/shaders/shadow.vert",
                                                       ":/resources/shaders/shadow.frag");
    glUseProgram(m_shader);
    glUniform1i(glGetUniformLocation(m_shader, "shadowMap"), 2);      // texture unit 2
    glUseProgram(m_postShader);
    glUniform1i(glGetUniformLocation(m_postShader, "shadowTex"), 2);
    glUseProgram(0);

    // BRYCE SCROLL
    glUseProgram(m_shader);
    glUniform1i(glGetUniformLocation(m_shader, "colorTexture"), kColorTextureUnit);
    glUseProgram(0);
    // END SCROLL

    m_particles.initialize(kMaxParticles);   // BRYCE STUFF

    m_camera.setAspectRatio(float(size().width()) / float(size().height()));
    m_camera.setClipPlanes(settings.nearPlane, settings.farPlane);

    m_glInitialized = true;
    updateTessellation();
}

void Realtime::paintGL() {
    // Draw into whatever FBO/viewport the caller set (Qt's widget FBO on screen,
    // the capture FBO in saveViewportImage), so Save Image and --batch still work.
    GLint outputFBO = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &outputFBO);
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    const int width = viewport[2], height = viewport[3];
    if (width <= 0 || height <= 0) return;

    if (width != m_sceneFBO.width || height != m_sceneFBO.height) {
        createSceneFBO(width, height);   // viewport is in pixels, so Retina is handled
    }

    if (settings.printFrameTime) m_frameTimer.start();

    // ---- Pass 0: shadow map from the light's point of view
    m_hasShadowLight = m_sceneLoaded && computeLightSpaceMatrix(m_lightSpaceMatrix);
    if (m_hasShadowLight && (settings.shadowsEnabled || settings.showShadowMap)) {
        if (m_shadowFBO.size != settings.shadowMapResolution) {
            createShadowFBO(settings.shadowMapResolution);
        }
        renderShadowPass(m_lightSpaceMatrix);
    }

    // Pass 1: scene -> offscreen FBO (color + depth texture)
    glBindFramebuffer(GL_FRAMEBUFFER, m_sceneFBO.fbo);
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_sceneLoaded) renderScenePass();

    // Pass 2: composite -> output
    glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
    glViewport(viewport[0], viewport[1], width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    renderCompositePass();



    if (settings.printFrameTime) {
        glFinish();   // wait for the GPU so the number is real render time
        m_frameTimeAccumMs += m_frameTimer.nsecsElapsed() / 1e6;
        if (++m_frameTimeCount == 60) {
            std::cout << "Frame time (avg of 60): " << m_frameTimeAccumMs / 60.0 << " ms" << std::endl;
            m_frameTimeAccumMs = 0.0;
            m_frameTimeCount = 0;
        }
    }
}

void Realtime::renderScenePass() {
    glUseProgram(m_shader);

    glUniformMatrix4fv(m_uniforms.view, 1, GL_FALSE, &m_camera.getViewMatrix()[0][0]);
    glUniformMatrix4fv(m_uniforms.proj, 1, GL_FALSE, &m_camera.getProjectionMatrix()[0][0]);
    glm::vec3 camPos = m_camera.getPosition();
    glUniform3fv(m_uniforms.cameraPos, 1, &camPos[0]);

    // Shadow Mapping + Soft Shadows uniforms
    bool useShadows = settings.shadowsEnabled && m_hasShadowLight;
    glUniform1i(glGetUniformLocation(m_shader, "shadowsEnabled"), useShadows);
    glUniform1i(glGetUniformLocation(m_shader, "shadowLightIndex"), useShadows ? m_shadowLightIndex : -1);
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "lightSpaceMatrix"), 1, GL_FALSE, &m_lightSpaceMatrix[0][0]);
    glUniform1f(glGetUniformLocation(m_shader, "shadowBias"), settings.shadowBias);
    glUniform1i(glGetUniformLocation(m_shader, "softShadowMode"), settings.softShadowMode);
    glUniform1i(glGetUniformLocation(m_shader, "pcfRadius"), settings.pcfRadius);
    glUniform1f(glGetUniformLocation(m_shader, "lightSize"), settings.lightSize);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, useShadows ? m_shadowFBO.depthTex : 0);
    glActiveTexture(GL_TEXTURE0);

    // BRYCE SCROLL
    glUniform1f(glGetUniformLocation(m_shader, "time"), m_seconds);
    // END SCROLL

    uploadFireworkLights();   // INHALE THE BRYCE PARTICLESSSSSS!!!

    // Extra credit 3: wireframe view, to make tessellation/LOD changes visible
    glPolygonMode(GL_FRONT_AND_BACK, settings.extraCredit3 ? GL_LINE : GL_FILL);

    for (const DrawObject &obj : m_objects) {
        glUniformMatrix4fv(m_uniforms.model, 1, GL_FALSE, &obj.modelMatrix[0][0]);
        glUniformMatrix3fv(m_uniforms.normal, 1, GL_FALSE, &obj.normalMatrix[0][0]);
        glUniform3fv(m_uniforms.cAmbient,  1, &obj.material.cAmbient[0]);
        glUniform3fv(m_uniforms.cDiffuse,  1, &obj.material.cDiffuse[0]);
        glUniform3fv(m_uniforms.cSpecular, 1, &obj.material.cSpecular[0]);
        glUniform1f(m_uniforms.shininess, obj.material.shininess);
        setTextureUniforms(obj.material);   // BRYCE SCROLL
        int lod = settings.extraCredit1 ? lodLevel(obj) : 0;
        m_shapeBuffers[obj.shapeIndex][lod].draw();
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // BRYCE TEXTURES
    glActiveTexture(GL_TEXTURE0 + kColorTextureUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    // END OF ME!!!

    glUseProgram(0);
}

void Realtime::renderCompositePass() {
    glDisable(GL_DEPTH_TEST);
    glUseProgram(m_postShader);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_sceneFBO.colorTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_sceneFBO.depthTex);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_shadowFBO.depthTex);

    glUniform1i(glGetUniformLocation(m_postShader, "showDepth"), settings.showDepth);
    glUniform1i(glGetUniformLocation(m_postShader, "showShadowMap"),
                settings.showShadowMap && m_hasShadowLight);
    glUniform1f(glGetUniformLocation(m_postShader, "nearPlane"), settings.nearPlane);
    glUniform1f(glGetUniformLocation(m_postShader, "farPlane"),  settings.farPlane);
    setFogUniforms();   // FOGGY BRYCE

    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    // Bryce Particles
    // drawn after fog so sparks against the sky stay visible; the scene's depth texture hides them behind objects
    bool debugView = settings.showDepth || (settings.showShadowMap && m_hasShadowLight);
    if (settings.particlesEnabled && !debugView) {
        ParticleSystem::ParticleFog fog;
        fog.enabled = settings.fogEnabled;
        fog.mode = settings.fogMode;
        fog.start = settings.fogStart;
        fog.end = settings.fogEnd;
        fog.density = settings.fogDensity;
        m_particles.draw(m_camera, m_sceneFBO.depthTex, fog);
    }
    // INHALE THEM!!!!

    for (GLenum unit : {GL_TEXTURE2, GL_TEXTURE1, GL_TEXTURE0}) {
        glActiveTexture(unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}

void Realtime::createSceneFBO(int width, int height) {
    destroySceneFBO();
    m_sceneFBO.width = width;
    m_sceneFBO.height = height;

    glGenTextures(1, &m_sceneFBO.colorTex);
    glBindTexture(GL_TEXTURE_2D, m_sceneFBO.colorTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Depth as a TEXTURE (not a renderbuffer) so shaders can sample it
    glGenTextures(1, &m_sceneFBO.depthTex);
    glBindTexture(GL_TEXTURE_2D, m_sceneFBO.depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &m_sceneFBO.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_sceneFBO.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_sceneFBO.colorTex, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,  GL_TEXTURE_2D, m_sceneFBO.depthTex, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Scene FBO is incomplete!" << std::endl;
    }
}

void Realtime::destroySceneFBO() {
    if (m_sceneFBO.fbo) glDeleteFramebuffers(1, &m_sceneFBO.fbo);
    if (m_sceneFBO.colorTex) glDeleteTextures(1, &m_sceneFBO.colorTex);
    if (m_sceneFBO.depthTex) glDeleteTextures(1, &m_sceneFBO.depthTex);
    m_sceneFBO = SceneFBO{};
}

void Realtime::createFullscreenQuad() {
    // position (x, y), uv (u, v); CCW so culling keeps it
    const std::vector<GLfloat> quad = {
        -1.f,  1.f,  0.f, 1.f,
        -1.f, -1.f,  0.f, 0.f,
        1.f, -1.f,  1.f, 0.f,
        -1.f,  1.f,  0.f, 1.f,
        1.f, -1.f,  1.f, 0.f,
        1.f,  1.f,  1.f, 1.f,
    };
    glGenVertexArrays(1, &m_quadVAO);
    glGenBuffers(1, &m_quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
    glBufferData(GL_ARRAY_BUFFER, quad.size() * sizeof(GLfloat), quad.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), reinterpret_cast<void *>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                          reinterpret_cast<void *>(2 * sizeof(GLfloat)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ================== Shadow Mapping

void Realtime::createShadowFBO(int size) {
    destroyShadowFBO();
    m_shadowFBO.size = size;

    glGenTextures(1, &m_shadowFBO.depthTex);
    glBindTexture(GL_TEXTURE_2D, m_shadowFBO.depthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // Outside the map = depth 1.0 = "nothing in the way" = lit
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[] = {1.f, 1.f, 1.f, 1.f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &m_shadowFBO.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_shadowFBO.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_shadowFBO.depthTex, 0);
    glDrawBuffer(GL_NONE);   // depth only
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Shadow FBO is incomplete!" << std::endl;
    }
}

void Realtime::destroyShadowFBO() {
    if (m_shadowFBO.fbo) glDeleteFramebuffers(1, &m_shadowFBO.fbo);
    if (m_shadowFBO.depthTex) glDeleteTextures(1, &m_shadowFBO.depthTex);
    m_shadowFBO = ShadowFBO{};
}

bool Realtime::computeLightSpaceMatrix(glm::mat4 &out) const {
    if (m_shadowLightIndex < 0) return false;
    const SceneLightData &light = m_renderData.lights[m_shadowLightIndex];
    const glm::vec3 dir = glm::normalize(glm::vec3(light.dir));
    const glm::vec3 up(0.f, 1.f, 0.f);
    const float R = std::max(m_sceneRadius, 0.01f);

    if (light.type == LightType::LIGHT_DIRECTIONAL) {
        // Orthographic box that tightly contains the scene's bounding sphere
        glm::vec3 eye = m_sceneCenter - dir * (2.f * R);
        out = orthoMatrix(R, R, 0.5f * R, 3.5f * R) * lookAtMatrix(eye, m_sceneCenter, up);
    } else {
        // Spot light: perspective frustum matching the cone
        glm::vec3 pos = glm::vec3(light.pos);
        float fov = std::min(2.f * light.angle + 0.1f, glm::radians(170.f));
        float farPlane = glm::length(m_sceneCenter - pos) + R;
        out = perspectiveMatrix(fov, 1.f, 0.1f, farPlane) * lookAtMatrix(pos, pos + dir, up);
    }
    return true;
}

void Realtime::renderShadowPass(const glm::mat4 &lightSpace) {
    glBindFramebuffer(GL_FRAMEBUFFER, m_shadowFBO.fbo);
    glViewport(0, 0, m_shadowFBO.size, m_shadowFBO.size);
    glClear(GL_DEPTH_BUFFER_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glUseProgram(m_shadowShader);
    glUniformMatrix4fv(glGetUniformLocation(m_shadowShader, "lightSpaceMatrix"), 1, GL_FALSE, &lightSpace[0][0]);
    GLint modelLoc = glGetUniformLocation(m_shadowShader, "modelMatrix");
    for (const DrawObject &obj : m_objects) {
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &obj.modelMatrix[0][0]);
        int lod = settings.extraCredit1 ? lodLevel(obj) : 0;   // match the scene pass's geometry
        m_shapeBuffers[obj.shapeIndex][lod].draw();
    }
    glUseProgram(0);
}

void Realtime::resizeGL(int w, int h) {
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    if (h > 0) m_camera.setAspectRatio(float(w) / float(h));
}

void Realtime::sceneChanged() {
    if (m_glInitialized) {
        makeCurrent();
        loadScene();
        doneCurrent();
    }
    update(); // asks for a PaintGL() call to occur
}

void Realtime::settingsChanged() {
    // MainWindow sets its initial slider values before the GL context exists.
    // Those values live in `settings` and are picked up in initializeGL().
    if (m_glInitialized) {
        m_camera.setClipPlanes(settings.nearPlane, settings.farPlane);
        makeCurrent();
        updateTessellation();
        doneCurrent();
    }
    update(); // asks for a PaintGL() call to occur
}

// ================== Scene setup helpers

int Realtime::shapeIndex(PrimitiveType type) {
    switch (type) {
    case PrimitiveType::PRIMITIVE_CUBE:     return 0;
    case PrimitiveType::PRIMITIVE_CONE:     return 1;
    case PrimitiveType::PRIMITIVE_CYLINDER: return 2;
    case PrimitiveType::PRIMITIVE_SPHERE:   return 3;
    default:                                return -1; // meshes are not supported
    }
}

void Realtime::loadScene() {
    RenderData data;
    if (!SceneParser::parse(settings.sceneFilePath, data)) {
        std::cerr << "Failed to parse scene: " << settings.sceneFilePath << std::endl;
        return;
    }
    m_renderData = std::move(data);

    m_objects.clear();
    m_objects.reserve(m_renderData.shapes.size());
    for (const RenderShapeData &shape : m_renderData.shapes) {
        int index = shapeIndex(shape.primitive.type);
        if (index < 0) {
            std::cerr << "Skipping unsupported primitive (mesh)" << std::endl;
            continue;
        }
        glm::mat3 normalMatrix = glm::inverse(glm::transpose(glm::mat3(shape.ctm)));
        glm::vec3 center = glm::vec3(shape.ctm * glm::vec4(0.f, 0.f, 0.f, 1.f));
        // Every primitive fits in a sphere of radius sqrt(3)/2 (the cube's corners);
        // scale that by the largest axis scale in the CTM.
        float maxScale = std::max({glm::length(glm::vec3(shape.ctm[0])),
                                   glm::length(glm::vec3(shape.ctm[1])),
                                   glm::length(glm::vec3(shape.ctm[2]))});
        float radius = 0.866f * maxScale;
        m_objects.push_back({index, shape.ctm, normalMatrix, shape.primitive.material, center, radius});
    }

    // Shadow Mapping: scene bounds (to fit the light frustum) + which light casts shadows
    m_sceneCenter = glm::vec3(0.f);
    m_sceneRadius = 1.f;
    if (!m_objects.empty()) {
        glm::vec3 lo(std::numeric_limits<float>::max()), hi(-std::numeric_limits<float>::max());
        for (const DrawObject &o : m_objects) {
            lo = glm::min(lo, o.center - glm::vec3(o.radius));
            hi = glm::max(hi, o.center + glm::vec3(o.radius));
        }
        m_sceneCenter = 0.5f * (lo + hi);
        m_sceneRadius = 0.5f * glm::length(hi - lo);
    }
    m_shadowLightIndex = -1;
    int usableLights = std::min(int(m_renderData.lights.size()), kMaxLights);
    for (LightType wanted : {LightType::LIGHT_DIRECTIONAL, LightType::LIGHT_SPOT}) {
        for (int i = 0; i < usableLights && m_shadowLightIndex < 0; i++) {
            if (m_renderData.lights[i].type == wanted) m_shadowLightIndex = i;
        }
    }

    m_camera.setFromScene(m_renderData.cameraData);

    // Hello there BRYCE PARTICLES
    m_particles.clear();
    for (const RenderFireworkData &fw : m_renderData.fireworks) {
        m_particles.addLauncher(fw.position, fw.data);
    }
    // DIE!!!!!!!
    uploadSceneUniforms();
    updateTessellation(); // object count may have changed (count-based LOD)
    m_sceneLoaded = true;
}

void Realtime::uploadSceneUniforms() {
    glUseProgram(m_shader);

    glUniform1f(glGetUniformLocation(m_shader, "ka"), m_renderData.globalData.ka);
    glUniform1f(glGetUniformLocation(m_shader, "kd"), m_renderData.globalData.kd);
    glUniform1f(glGetUniformLocation(m_shader, "ks"), m_renderData.globalData.ks);

    int numLights = int(m_renderData.lights.size());
    if (numLights > kMaxLights) {
        std::cerr << "Scene has " << numLights << " lights; only the first "
                  << kMaxLights << " are used." << std::endl;
        numLights = kMaxLights;
    }
    glUniform1i(glGetUniformLocation(m_shader, "numLights"), numLights);

    for (int i = 0; i < numLights; i++) {
        const SceneLightData &light = m_renderData.lights[i];
        auto loc = [&](const char *field) {
            std::string name = "lights[" + std::to_string(i) + "]." + field;
            return glGetUniformLocation(m_shader, name.c_str());
        };
        glUniform1i(loc("type"), int(light.type));
        glUniform3fv(loc("color"), 1, &light.color[0]);
        glUniform3fv(loc("position"), 1, &light.pos[0]);
        glUniform3fv(loc("direction"), 1, &light.dir[0]);
        glUniform3fv(loc("attenuation"), 1, &light.function[0]);
        glUniform1f(loc("angle"), light.angle);
        glUniform1f(loc("penumbra"), light.penumbra);
    }

    glUseProgram(0);
}

void Realtime::updateTessellation() {
    TessellationKey key;
    key.param1      = settings.shapeParameter1;
    key.param2      = settings.shapeParameter2;
    key.distanceLod = settings.extraCredit1;
    key.countLod    = settings.extraCredit2;
    key.objectCount = key.countLod ? m_objects.size() : 0;
    if (key == m_tessKey) return;
    m_tessKey = key;

    // Extra credit 2: object-count LOD. Triangles per shape grow with
    // param1 * param2, so scaling each parameter by sqrt(budget / count)
    // keeps the scene's total triangle count roughly constant once it has
    // more than kObjectBudget objects.
    float countScale = 1.f;
    if (key.countLod && key.objectCount > size_t(kObjectBudget)) {
        countScale = std::sqrt(float(kObjectBudget) / float(key.objectCount));
    }
    int base1 = std::max(1, int(std::lround(key.param1 * countScale)));
    int base2 = std::max(1, int(std::lround(key.param2 * countScale)));

    // Extra credit 1: distance LOD. Level L uses 1/2^L of the base parameters.
    // Levels that are not in use are emptied so they hold no memory.
    int levels = key.distanceLod ? kNumLodLevels : 1;
    for (int i = 0; i < kNumShapeTypes; i++) {
        for (int lod = 0; lod < kNumLodLevels; lod++) {
            if (lod < levels) {
                int p1 = std::max(1, base1 >> lod);
                int p2 = std::max(1, base2 >> lod);
                m_shapeBuffers[i][lod].upload(m_shapes[i]->generate(p1, p2));
            } else {
                m_shapeBuffers[i][lod].upload({});
            }
        }
    }

    std::cout << "Tessellation: sliders (" << key.param1 << ", " << key.param2 << ")";
    if (key.countLod) {
        std::cout << " -> count LOD (" << base1 << ", " << base2 << ") for "
                  << key.objectCount << " objects";
    }
    if (key.distanceLod) {
        std::cout << " -> distance LOD levels (" << base1 << "," << base2 << ") ("
                  << std::max(1, base1 >> 1) << "," << std::max(1, base2 >> 1) << ") ("
                  << std::max(1, base1 >> 2) << "," << std::max(1, base2 >> 2) << ")";
    }
    std::cout << std::endl;
}

// Extra credit 1: choose a detail level from the object's apparent size,
// i.e. its bounding radius divided by its distance from the camera.
int Realtime::lodLevel(const DrawObject &obj) const {
    float distance = glm::length(obj.center - m_camera.getPosition());
    if (distance <= obj.radius) return 0;          // camera is inside / touching it
    float apparentSize = obj.radius / distance;
    if (apparentSize > 0.08f) return 0;            // close: full detail
    if (apparentSize > 0.03f) return 1;            // mid-range: half
    return 2;                                      // far: quarter
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;

    // ---------- Particle Systems (Bryce) ----------
    // F: firework, B: big firework with trails (McCormick uses P R K I N G)
    if (event->key() == Qt::Key_F && !event->isAutoRepeat()) {
        m_particles.launchFirework(glm::vec3(0.f));
    }
    if (event->key() == Qt::Key_B && !event->isAutoRepeat()) {
        m_particles.launchBigFirework(glm::vec3(0.f));
    }
    // ---------- end Particle Systems ----------
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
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
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate
        const float radiansPerPixel = 0.005f;
        m_camera.rotate(glm::vec3(0.f, 1.f, 0.f), -deltaX * radiansPerPixel);
        m_camera.rotate(m_camera.getRight(), -deltaY * radiansPerPixel);

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();
    m_seconds += deltaTime;   // Scrolling Textures (Bryce)
    if (settings.particlesEnabled) m_particles.update(deltaTime);   // Particle Systems (Bryce)

    // Use deltaTime and m_keyMap here to move around
    const float speed = 5.f; // world-space units per second
    glm::vec3 look  = glm::normalize(m_camera.getLook());
    glm::vec3 right = m_camera.getRight();
    glm::vec3 worldUp(0.f, 1.f, 0.f);

    glm::vec3 direction(0.f);
    if (m_keyMap[Qt::Key_W])       direction += look;
    if (m_keyMap[Qt::Key_S])       direction -= look;
    if (m_keyMap[Qt::Key_D])       direction += right;
    if (m_keyMap[Qt::Key_A])       direction -= right;
    if (m_keyMap[Qt::Key_Space])   direction += worldUp;
    if (m_keyMap[Qt::Key_Control]) direction -= worldUp;

    if (direction != glm::vec3(0.f)) {
        m_camera.translate(speed * deltaTime * direction);
    }

    update(); // asks for a PaintGL() call to occur
}

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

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
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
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
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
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
}

// Bryce Texture

// Bind this object's texture (loading it the first time), or turn texturing off.
// Runs for every object because uniforms keep their last value.
void Realtime::setTextureUniforms(const SceneMaterial &material) {
    GLuint texture = material.textureMap.isUsed ? loadTexture(material.textureMap.filename) : 0;
    glUniform1i(glGetUniformLocation(m_shader, "useTexture"), texture != 0);
    if (texture == 0) return;

    glActiveTexture(GL_TEXTURE0 + kColorTextureUnit);
    glBindTexture(GL_TEXTURE_2D, texture);
    glActiveTexture(GL_TEXTURE0);
    glUniform2f(glGetUniformLocation(m_shader, "textureScale"), material.textureMap.repeatU, material.textureMap.repeatV);
    glUniform2f(glGetUniformLocation(m_shader, "scrollSpeed"), material.textureMap.scrollU, material.textureMap.scrollV);
    glUniform1f(glGetUniformLocation(m_shader, "textureBlend"), material.blend);
}

GLuint Realtime::loadTexture(const std::string &filename) {
    auto it = m_textures.find(filename);
    if (it != m_textures.end()) return it->second;

    QImage image(QString::fromStdString(filename));
    if (image.isNull()) {
        std::cerr << "Scrolling Textures: could not load " << filename << std::endl;
        m_textures[filename] = 0;
        return 0;
    }
    // OpenGL expects the first row at the bottom
    image = image.convertToFormat(QImage::Format_RGBA8888).mirrored();

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width(), image.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, image.bits());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // repeat so scrolled coordinates wrap around
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);

    m_textures[filename] = texture;
    return texture;
}


// CANT SEE ITS TOO FIGGY BRYCE

void Realtime::setFogUniforms() {
    glUniform1i(glGetUniformLocation(m_postShader, "fogEnabled"), settings.fogEnabled);
    glUniform3fv(glGetUniformLocation(m_postShader, "fogColor"), 1, settings.fogColor);
    glUniform1i(glGetUniformLocation(m_postShader, "fogMode"), settings.fogMode);
    glUniform1f(glGetUniformLocation(m_postShader, "fogStart"), settings.fogStart);
    glUniform1f(glGetUniformLocation(m_postShader, "fogEnd"), settings.fogEnd);
    glUniform1f(glGetUniformLocation(m_postShader, "fogDensity"), settings.fogDensity);
}

//PARTICLES FROM BRYCE
// Scene lights are uploaded once in uploadSceneUniforms; this adds the firework
// lights after them every frame (scene lights keep their indices, so
// shadowLightIndex still points at the right light).
void Realtime::uploadFireworkLights() {
    int count = std::min(int(m_renderData.lights.size()), kMaxLights);
    if (settings.particlesEnabled) {
        for (const SceneLightData &light : m_particles.getLights()) {
            if (count >= kMaxLights) break;
            auto loc = [&](const char *field) {
                std::string name = "lights[" + std::to_string(count) + "]." + field;
                return glGetUniformLocation(m_shader, name.c_str());
            };
            glUniform1i(loc("type"), int(light.type));
            glUniform3fv(loc("color"), 1, &light.color[0]);
            glUniform3fv(loc("position"), 1, &light.pos[0]);
            glUniform3fv(loc("direction"), 1, &light.dir[0]);
            glUniform3fv(loc("attenuation"), 1, &light.function[0]);
            glUniform1f(loc("angle"), light.angle);
            glUniform1f(loc("penumbra"), light.penumbra);
            count++;
        }
    }
    glUniform1i(glGetUniformLocation(m_shader, "numLights"), count);
}

//  END OF BRYCE
