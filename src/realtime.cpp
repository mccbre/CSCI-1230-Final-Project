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


#include "shapes/geodesicsphere.h"
#include "shapes/lagoon.h"
#include "gl/normalmap.h"
#include <glm/gtc/matrix_transform.hpp>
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
    m_shapes[kGeodesicIndex] = std::make_unique<GeodesicSphere>();
    m_shapes[kLagoonIndex] = std::make_unique<Lagoon>();
    m_shapes[kPlantSphereIndex] = std::make_unique<Sphere>();
    m_shapes[kPlantCylinderIndex] = std::make_unique<Cylinder>();
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    for (auto &lods : m_shapeBuffers) {
        for (ShapeBuffer &buffer : lods) buffer.destroy();
    }
    m_colorGrading.destroy();

    glDeleteProgram(m_shader);

    destroyFBO(m_sceneFBO);
    destroyFBO(m_reflectionFBO);
    for (auto &fbo : m_postProcessFBOs) {
        destroyFBO(fbo);
    }
    destroyBloomFBOs();
    glDeleteBuffers(1, &m_quadVBO);
    glDeleteVertexArrays(1, &m_quadVAO);
    glDeleteProgram(m_postShader);
    glDeleteTextures(1, &m_detailNormalMap);
    glDeleteTextures(1, &m_waterNormalMap);
    glDeleteTextures(1, &m_groundNormalMap);

    destroyShadowFBO();
    glDeleteProgram(m_shadowShader);

    glDeleteProgram(m_colorGradingShader);
    glDeleteProgram(m_toneMappingShader);
    glDeleteProgram(m_bloomExtractShader);
    glDeleteProgram(m_bloomBlurShader);
    glDeleteProgram(m_bloomDownsampleShader);
    glDeleteProgram(m_bloomCombineShader);
    glDeleteProgram(m_skyShader);
    m_colorGradingShader = 0;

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
    glClearColor(0.08f, 0.10f, 0.20f, 1.f);

    // Shader: Default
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
    m_uniforms.cEmissive = glGetUniformLocation(m_shader, "cEmissive");
    m_uniforms.sphereMapping = glGetUniformLocation(m_shader, "sphereMapping");
    m_uniforms.useInstancing = glGetUniformLocation(m_shader, "useInstancing");
    m_uniforms.time = glGetUniformLocation(m_shader, "time");
    m_uniforms.isWater = glGetUniformLocation(m_shader, "isWater");
    m_uniforms.normalMapping = glGetUniformLocation(m_shader, "normalMapping");
    m_fpsTimer.start();
    m_detailNormalMap = NormalMap::createDetailTexture();
    m_waterNormalMap = NormalMap::createRippleTexture();
    m_groundNormalMap = NormalMap::createTileTexture();
    glUseProgram(m_shader);
    glUniform1i(glGetUniformLocation(m_shader, "normalMap"), kNormalMapUnit);
    glUniform1i(glGetUniformLocation(m_shader, "waterNormalMap"), kWaterNormalUnit);
    glUniform1i(glGetUniformLocation(m_shader, "groundNormalMap"), kGroundNormalUnit);
    glUniform1i(glGetUniformLocation(m_shader, "reflectionTexture"), kReflectionTextureUnit);

    glUseProgram(0);

    for (auto &lods : m_shapeBuffers) {
        for (ShapeBuffer &buffer : lods) buffer.create();
    }
    // Shader: Post Processing
    m_postShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                     ":/resources/shaders/postprocess.frag");
    glUseProgram(m_postShader);
    glUniform1i(glGetUniformLocation(m_postShader, "colorTex"), 0);
    glUniform1i(glGetUniformLocation(m_postShader, "depthTex"), 1);
    glUseProgram(0);
    createFullscreenQuad();
    // Shader: Color Grading
    m_colorGradingShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                             ":/resources/shaders/colorgrading.frag");
    m_colorGrading.initialize();
    // Shader: Tone Mapping
    m_toneMappingShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                            ":/resources/shaders/tonemapping.frag");

    m_shadowShader = ShaderLoader::createShaderProgram(":/resources/shaders/shadow.vert",
                                                       ":/resources/shaders/shadow.frag");
    glUseProgram(m_shader);
    glUniform1i(glGetUniformLocation(m_shader, "shadowMap"), kShadowMapUnit);
    glUseProgram(m_postShader);
    glUniform1i(glGetUniformLocation(m_postShader, "shadowTex"), 2);
    glUseProgram(0);
    // Shader: Bloom
    m_bloomExtractShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                             ":/resources/shaders/bloomextract.frag");
    m_bloomBlurShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                          ":/resources/shaders/bloomblur.frag");
    m_bloomDownsampleShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                                ":/resources/shaders/bloomdownsample.frag");
    m_bloomCombineShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                             ":/resources/shaders/bloomcombine.frag");
    m_skyShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                    ":/resources/shaders/sky.frag"
                                                    );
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

    // Prepare Scene FBO: color + depth
    if (width != m_sceneFBO.width || height != m_sceneFBO.height) {
        createFBO(m_sceneFBO, width, height, true);  // viewport is in pixels, so Retina is handled
    }
    // Prepare Reflection FBO
    if (width != m_reflectionFBO.width ||
        height != m_reflectionFBO.height) {
        createFBO(m_reflectionFBO, width, height, true);
    }
    // Prepare Post-Processing FBOs: colors only
    for (auto &fbo : m_postProcessFBOs) {
        if (width != fbo.width || height != fbo.height) {
            createFBO(fbo, width, height, false);
        }
    }
    // Prepare Bloom Multi-Scale Texture FBO
    if (width != m_bloomExtractFBO.width || height != m_bloomExtractFBO.height){
        createBloomFBOs(width, height);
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
    // Pass 0.5: Planar Reflection
    if (m_sceneLoaded) {
        renderReflectionPass();
    }

    // Pass 1: scene -> offscreen FBO (color + depth texture)
    glBindFramebuffer(GL_FRAMEBUFFER, m_sceneFBO.fbo);
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    renderSkyPass(m_camera.getViewMatrix(), m_camera.getProjectionMatrix(), m_camera.getPosition(), width, height);

    if (m_sceneLoaded) renderScenePass();

    // Pass 1.1: Fog
    if (settings.fogEnabled) {
        SceneFBO &target = getNextPostProcessFBO(m_sceneFBO.colorTex);

        renderFogPass(m_sceneFBO.colorTex);

        // Copy fogged color back to Scene FBO
        glBindFramebuffer(GL_READ_FRAMEBUFFER, target.fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_sceneFBO.fbo);

        glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    }
    // Pass 1.2: Particles
    glBindFramebuffer(GL_FRAMEBUFFER, m_sceneFBO.fbo);
    glViewport(0, 0, width, height);

    if (m_sceneLoaded && settings.particlesEnabled) {
        renderParticlePass();
    }

    // Pass 2: Post-processing
    GLuint currentColorTexture = m_sceneFBO.colorTex;
    if (settings.enablePostProcess) {
        if (!settings.enableHDR && settings.enableBloom)
            currentColorTexture = renderDynamicRangePass(currentColorTexture, false);
        if (settings.enableBloom) {
            generateBloomTextures(currentColorTexture);
            currentColorTexture = renderBloomCombinePass(currentColorTexture);
        }
        currentColorTexture = renderDynamicRangePass(currentColorTexture, settings.enableHDR);
        if (settings.enableColorGrading)
            currentColorTexture = renderColorGradingPass(currentColorTexture);
    }

    // Pass 3: Final composite
    renderCompositePass(currentColorTexture, outputFBO, width, height, viewport[0], viewport[1]);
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
// PostProcess: Unified
void Realtime::beginPostProcessPass(GLuint shader, GLuint colorTexture, GLuint depthTexture,
                                    GLuint outputFBO, int width, int height, int x, int y) {
    // output target
    glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
    glViewport(x, y, width, height);

    // Post-processing rendering state
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glUseProgram(shader);

    // color texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTexture);
    glUniform1i(glGetUniformLocation(shader, "colorTex"), 0);

    // depth texture
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glUniform1i(glGetUniformLocation(shader, "depthTex"), 1);
}
void Realtime::endPostProcessPass() {
    // Render fullscreen quad
    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    // Cleanup (units 2 = shadow map / bloom level, 1 = depth, 0 = color)
    for (GLenum unit : {GL_TEXTURE2, GL_TEXTURE1, GL_TEXTURE0}) {
        glActiveTexture(unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    glUseProgram(0);
    // Restore scene rendering state
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}
void Realtime::renderReflectionPass() {
    // Reflection matrix across y = waterHeight
    glm::mat4 reflection(1.f);
    reflection[1][1] = -1.f;
    reflection[3][1] = 2.f * m_waterHeight;

    // Mirrored view and camera position
    m_reflectionView = m_camera.getViewMatrix() * reflection;
    m_reflectionCameraPos = glm::vec3(reflection * glm::vec4(m_camera.getPosition(), 1.f));
    m_reflectionViewProj = m_camera.getProjectionMatrix() * m_reflectionView;

    // Bind reflection target
    glBindFramebuffer(GL_FRAMEBUFFER, m_reflectionFBO.fbo);
    glViewport(0, 0, m_reflectionFBO.width, m_reflectionFBO.height );
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Reflection reverses triangle winding
    glDisable(GL_CULL_FACE);

    m_renderingReflection = true;
    renderSkyPass(
        m_reflectionView,
        m_camera.getProjectionMatrix(),
        m_reflectionCameraPos,
        m_reflectionFBO.width,
        m_reflectionFBO.height
        );

    renderScenePass();
    // Render fireworks into Reflection FBO
    ParticleSystem::ParticleFog fog;
    fog.enabled = false;
    m_particles.draw(m_reflectionView, m_camera.getProjectionMatrix(), 0, fog );
    m_renderingReflection = false;

    glEnable(GL_CULL_FACE);
}
// RenderPass: Phong
void Realtime::renderScenePass() {
    glUseProgram(m_shader);
    // Reflection clipping
    glUniform1i(glGetUniformLocation(m_shader, "renderingReflection"), m_renderingReflection);
    glUniform1f(glGetUniformLocation(m_shader, "waterHeight"), m_waterHeight);
    // Reflection texture
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "reflectionViewProj"), 1, GL_FALSE, &m_reflectionViewProj[0][0]);
    glActiveTexture(GL_TEXTURE0 + kReflectionTextureUnit);
    glBindTexture(GL_TEXTURE_2D, m_renderingReflection ? 0 : m_reflectionFBO.colorTex);
    glActiveTexture(GL_TEXTURE0);
    glUniform1f(glGetUniformLocation(m_shader, "gradingTime"), settings.gradingTime);

    glm::mat4 view = m_renderingReflection ? m_reflectionView : m_camera.getViewMatrix();
    glm::mat4 proj = m_camera.getProjectionMatrix();
    glm::vec3 camPos = m_renderingReflection ? m_reflectionCameraPos : m_camera.getPosition();

    glUniformMatrix4fv(m_uniforms.view, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(m_uniforms.proj, 1, GL_FALSE, &proj[0][0]);
    glUniform3fv(m_uniforms.cameraPos, 1, &camPos[0]);
    glUniform1f(m_uniforms.time, m_seconds);
    glUniform1i(m_uniforms.normalMapping, settings.normalMapping);
    glActiveTexture(GL_TEXTURE0 + kWaterNormalUnit);
    glBindTexture(GL_TEXTURE_2D, m_waterNormalMap);

    // Shadow Mapping + Soft Shadows uniforms
    bool useShadows = settings.shadowsEnabled && m_hasShadowLight;
    glUniform1i(glGetUniformLocation(m_shader, "shadowsEnabled"), useShadows);
    glUniform1i(glGetUniformLocation(m_shader, "shadowLightIndex"), useShadows ? m_shadowLightIndex : -1);
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "lightSpaceMatrix"), 1, GL_FALSE, &m_lightSpaceMatrix[0][0]);
    glUniform1f(glGetUniformLocation(m_shader, "shadowBias"), settings.shadowBias);
    glUniform1i(glGetUniformLocation(m_shader, "softShadowMode"), settings.softShadowMode);
    glUniform1i(glGetUniformLocation(m_shader, "pcfRadius"), settings.pcfRadius);
    glUniform1f(glGetUniformLocation(m_shader, "lightSize"), settings.lightSize);
    glActiveTexture(GL_TEXTURE0 + kShadowMapUnit);
    glBindTexture(GL_TEXTURE_2D, useShadows ? m_shadowFBO.depthTex : 0);
    glActiveTexture(GL_TEXTURE0);

    // BRYCE SCROLL
    glUniform1f(glGetUniformLocation(m_shader, "time"), m_seconds);
    // END SCROLL

    uploadFireworkLights();   // INHALE THE BRYCE PARTICLESSSSSS!!!
    // Extra credit 3: wireframe view, to make tessellation/LOD changes visible
    glPolygonMode(GL_FRONT_AND_BACK, settings.extraCredit3 ? GL_LINE : GL_FILL);

    glActiveTexture(GL_TEXTURE0 + kNormalMapUnit);
    glBindTexture(GL_TEXTURE_2D, m_detailNormalMap);

    glActiveTexture(GL_TEXTURE0 + kGroundNormalUnit);
    glBindTexture(GL_TEXTURE_2D, m_groundNormalMap);

    // Timer for CPU
    QElapsedTimer cpuTimer;
    cpuTimer.start();
    // Instanced rendering - 1 draw per shape and detail level
    if (settings.instancing) renderObjectsInstanced();
    else renderObjectsOneByOne();
    m_renderMs += cpuTimer.nsecsElapsed() * 1e-6;
    m_frameCount++;
    // Print every second
    if (m_fpsTimer.elapsed() >= 1000) {
        if (settings.printFrameTime) {
            double seconds = m_fpsTimer.elapsed()/1000.0;
            int frames = std::max (m_frameCount, 1);
            std::cout << "FPS " << int(m_frameCount / seconds)
                      << " | " << m_objects. size() << " objects, "
                      << m_drawCalls / frames << " draw calls/frame, "
                      << m_renderMs / frames << " ms CPU/frame"
                      << (settings. instancing ? " [instanced]": " [one by one]") << std::endl;
        }
        m_frameCount = 0;
        m_drawCalls = 0;
        m_renderMs = 0.0;
        m_fpsTimer.restart();
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + kWaterNormalUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + kNormalMapUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + kGroundNormalUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + kColorTextureUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + kShadowMapUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glActiveTexture(GL_TEXTURE0 + kReflectionTextureUnit);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glUseProgram(0);
}
void Realtime::renderParticlePass() {
    glEnable(GL_DEPTH_TEST);

    ParticleSystem::ParticleFog fog;
    fog.enabled = false;

    m_particles.draw(m_camera, 0, fog);
}
// One draw per object
void Realtime::renderObjectsOneByOne() {
    // Shader read matrices and materials from uniform
    glUniform1i(m_uniforms.useInstancing, 0);
    // Uniforms for each object
    for (const DrawObject &obj : m_objects) {
        if (m_renderingReflection &&
            obj.shapeIndex == kLagoonIndex) {
            continue;
        }
        glUniformMatrix4fv(m_uniforms.model, 1, GL_FALSE, &obj.modelMatrix[0][0]);
        glUniformMatrix3fv(m_uniforms.normal, 1, GL_FALSE, &obj.normalMatrix[0][0]);
        glUniform3fv(m_uniforms.cAmbient,  1, &obj.material.cAmbient[0]);
        glUniform3fv(m_uniforms.cDiffuse,  1, &obj.material.cDiffuse[0]);
        glUniform3fv(m_uniforms.cSpecular, 1, &obj.material.cSpecular[0]);
        glUniform3fv(m_uniforms.cEmissive, 1, &obj.material.cEmissive[0]);

        glUniform1f(m_uniforms.shininess, obj.material.shininess);

        bool normalMapped = settings.normalMapping && obj.shapeIndex == kGeodesicIndex;
        glUniform1i(m_uniforms.sphereMapping, normalMapped);
        glUniform1i(m_uniforms.isWater, obj.shapeIndex == kLagoonIndex);
        setTextureUniforms(obj.material);   // Bryce: scrolling textures

        int lod = settings.extraCredit1 ? lodLevel(obj) : 0;
        // One draw per object
        m_shapeBuffers[obj.shapeIndex][lod].draw();
        m_drawCalls++;
    }
}

// Instanced rendering
// Group objects by shape and detail level
// One draw call for each group
void Realtime::renderObjectsInstanced() {
    // Shader reads matrices/materials from per instance attributes
    glUniform1i(m_uniforms.useInstancing, 1);
    // Rebuild instances when dirty - scene or settings changed
    // or distance LOD
    bool rebuild = m_instancesDirty || settings.extraCredit1 || settings.extraCredit1 != m_lastDistanceLod;
    if (rebuild) {
        // Clear groups
        for (int i = 0; i < kNumShapeTypes; i++) {
            for (int lod = 0; lod < kNumLodLevels; lod++) {
                m_instanceData[i][lod].clear();
            }
        }
        // Sort objects into groups
        for (const DrawObject &obj : m_objects) {
            if (obj.material.textureMap.isUsed) continue;   // Bryce: textured objects drawn separately below
            int lod = settings.extraCredit1 ? lodLevel(obj) : 0;
            std::vector<float> &data = m_instanceData[obj.shapeIndex][lod];
            // 38 floats per object
            // Model matrix
            const float *model = &obj.modelMatrix[0][0];
            data.insert(data.end(), model, model + 16);
            // Normal Matrix
            const float *normal = &obj.normalMatrix[0][0];
            data.insert(data.end(), normal, normal + 9);
            // Ambient, diffuse, specular, shininess
            data.insert(data.end(), {
                                        obj.material.cAmbient[0], obj.material.cAmbient[1], obj.material.cAmbient[2],
                                        obj.material.cDiffuse[0], obj.material.cDiffuse[1], obj.material.cDiffuse[2],
                                        obj.material.cSpecular[0], obj.material.cSpecular[1], obj.material.cSpecular[2],
                                        obj.material.shininess,
                                        obj.material.cEmissive[0], obj.material.cEmissive[1], obj.material.cEmissive[2]
                                    });
        }
    }
    // Draw each group (instanced objects are never textured)
    glUniform1i(glGetUniformLocation(m_shader, "useTexture"), 0);
    for (int i = 0; i < kNumShapeTypes; i++) {
        for (int lod = 0; lod < kNumLodLevels; lod++) {
            const std::vector<float> &data = m_instanceData[i][lod];
            if (data.empty()) continue;
            // Number of objects in group
            GLsizei count = GLsizei(data.size() / ShapeBuffer::kFloatsPerInstance);
            // Uniforms for group
            glUniform1i(m_uniforms.sphereMapping, settings.normalMapping && i == kGeodesicIndex);
            glUniform1i(m_uniforms.isWater, i == kLagoonIndex);
            // If rebuilt, send data to GPU
            if (rebuild) m_shapeBuffers[i][lod].uploadInstances(data);
            // Skip drawing water in reflection pass
            if (m_renderingReflection && i == kLagoonIndex)
                continue;
            // Draw call for group
            m_shapeBuffers[i][lod].drawInstanced(count);
            m_drawCalls++;
        }
    }
    // Bryce: textured (scrolling) objects, one draw each with their own texture
    bool anyTextured = false;
    for (const DrawObject &obj : m_objects) {
        if (!obj.material.textureMap.isUsed) continue;
        if (!anyTextured) { glUniform1i(m_uniforms.useInstancing, 0); anyTextured = true; }
        drawSingleObject(obj);
    }
    // If change
    m_instancesDirty = false;
    m_lastDistanceLod = settings.extraCredit1;
}

// One non-instanced draw with this object's uniforms (used for textured objects)
void Realtime::drawSingleObject(const DrawObject &obj) {
    if (m_renderingReflection &&
        obj.shapeIndex == kLagoonIndex) {
        return;
    }
    glUniformMatrix4fv(m_uniforms.model, 1, GL_FALSE, &obj.modelMatrix[0][0]);
    glUniformMatrix3fv(m_uniforms.normal, 1, GL_FALSE, &obj.normalMatrix[0][0]);
    glUniform3fv(m_uniforms.cAmbient,  1, &obj.material.cAmbient[0]);
    glUniform3fv(m_uniforms.cDiffuse,  1, &obj.material.cDiffuse[0]);
    glUniform3fv(m_uniforms.cSpecular, 1, &obj.material.cSpecular[0]);
    glUniform3fv(m_uniforms.cEmissive, 1, &obj.material.cEmissive[0]);
    glUniform1f(m_uniforms.shininess, obj.material.shininess);
    glUniform1i(m_uniforms.sphereMapping, settings.normalMapping && obj.shapeIndex == kGeodesicIndex);
    glUniform1i(m_uniforms.isWater, obj.shapeIndex == kLagoonIndex);
    setTextureUniforms(obj.material);
    int lod = settings.extraCredit1 ? lodLevel(obj) : 0;
    m_shapeBuffers[obj.shapeIndex][lod].draw();
    m_drawCalls++;
}

// Grows plants
void Realtime::addLSystemTrees(const std::vector<TreePlacement> &scenePlants) {
    if (scenePlants.empty()) return;
    // List of parts for plant
    std::vector<PlantPart> parts = Trees::generateGrove(scenePlants, kTreeIterations);
    int branches = 0;
    int leaves = 0;
    // For each part
    for (const PlantPart &part : parts) {
        SceneMaterial material{};
        // Color
        material.cAmbient = glm::vec4(0.3f * part.color, 1.f);
        material.cDiffuse = glm::vec4(part.color, 1.f);
        material.cSpecular = glm::vec4(0.1f, 0.1f, 0.1f, 1.f);
        material.shininess = 10.f;
        int shape;
        if (part.kind == PlantPart::Branch) {
            // Branch - cylinder
            shape = kPlantCylinderIndex;
            branches++;
        } else {
            // Leaves - sphere
            shape = kPlantSphereIndex;
            leaves++;
        }
        // Normal matrix for leaves
        glm::mat3 normalMatrix = glm::inverse(glm::transpose(glm::mat3(part.model)));
        // Center, bounding radius
        glm::vec3 center = glm::vec3(part.model[3]);
        float maxScale = std::max({glm::length(glm::vec3(part.model[0])),
                                   glm::length(glm::vec3(part.model[1])),
                                   glm::length(glm::vec3(part.model[2]))});
        m_objects.push_back({shape, part.model, normalMatrix, material, center, 0.866f * maxScale});
    }
    // How many objects made
    std::cout << "L-system trees: " << scenePlants.size() << " plants, "
              << branches << " branches, " << leaves << " leaves" << std::endl;
}
// RenderPass: Color Grading
GLuint Realtime::renderColorGradingPass(GLuint inputTexture){
    SceneFBO &target = getNextPostProcessFBO(inputTexture);
    beginPostProcessPass(m_colorGradingShader, inputTexture, 0, target.fbo, target.width, target.height);

    // Bind LUT
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D, m_colorGrading.getLUT(ColorGrading::Preset::Day));
    glUniform1i(glGetUniformLocation(m_colorGradingShader, "dayLUT"), 2);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_3D, m_colorGrading.getLUT(ColorGrading::Preset::Sunset));
    glUniform1i(glGetUniformLocation(m_colorGradingShader, "sunsetLUT"), 3);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_3D, m_colorGrading.getLUT(ColorGrading::Preset::Night));
    glUniform1i(glGetUniformLocation(m_colorGradingShader, "nightLUT"), 4);
    glUniform1f(glGetUniformLocation(m_colorGradingShader, "lutSize"), float(ColorGrading::LUT_SIZE));
    glUniform1f(glGetUniformLocation(m_colorGradingShader, "gradingTime"), settings.gradingTime);

    endPostProcessPass();
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D, 0);
    glActiveTexture(GL_TEXTURE0);
    return target.colorTex;
}
// RenderPass: Fog
GLuint Realtime::renderFogPass(GLuint inputTexture) {
    SceneFBO &target = getNextPostProcessFBO(inputTexture);

    beginPostProcessPass(
        m_postShader,
        inputTexture,
        m_sceneFBO.depthTex,
        target.fbo,
        target.width,
        target.height
        );

    // Disable debug views
    glUniform1i(glGetUniformLocation(m_postShader, "showDepth"), false);
    glUniform1i(glGetUniformLocation(m_postShader, "showShadowMap"), false);

    // Depth linearization
    glUniform1f(glGetUniformLocation(m_postShader, "nearPlane"), settings.nearPlane);
    glUniform1f(glGetUniformLocation(m_postShader, "farPlane"), settings.farPlane);

    // Fog
    setFogUniforms(settings.fogEnabled);

    endPostProcessPass();

    return target.colorTex;
}
// RenderPass: Tone Mapping
GLuint Realtime::renderDynamicRangePass(GLuint inputTexture, bool enableHDR){
    SceneFBO &target = getNextPostProcessFBO(inputTexture);
    beginPostProcessPass(m_toneMappingShader, inputTexture, 0, target.fbo, target.width, target.height);
    glUniform1i(glGetUniformLocation(m_toneMappingShader, "enableHDR"), enableHDR);
    glUniform1f(glGetUniformLocation(m_toneMappingShader, "exposure"), settings.exposure);
    endPostProcessPass();
    return target.colorTex;
}

// RenderPass: Bloom Extract Brightness
GLuint Realtime::renderBloomExtractPass(GLuint inputTexture){
    SceneFBO &target = m_bloomExtractFBO;
    beginPostProcessPass(m_bloomExtractShader, inputTexture, 0, target.fbo, target.width, target.height);
    float threshold = settings.bloomThreshold;
    glUniform1f(glGetUniformLocation(m_bloomExtractShader, "threshold"), threshold);
    glUniform1f(glGetUniformLocation(m_bloomExtractShader, "softKnee"), 0.2f);
    endPostProcessPass();
    return target.colorTex;
}

// RenderPass: Bloom Blur
void Realtime::renderBloomBlurPass(GLuint inputTexture, SceneFBO &target, bool horizontal){
    beginPostProcessPass(m_bloomBlurShader, inputTexture, 0, target.fbo, target.width, target.height);
    glUniform1i(glGetUniformLocation(m_bloomBlurShader, "horizontal"), horizontal);
    endPostProcessPass();
}

// RenderPass: Bloom DownSample
void Realtime::renderBloomDownsamplePass(GLuint inputTexture, SceneFBO &target)
{
    // input texture has its own resolution, passed in as target instead
    beginPostProcessPass(m_bloomDownsampleShader, inputTexture, 0, target.fbo, target.width, target.height);
    endPostProcessPass();
}

void Realtime::generateBloomTextures(GLuint inputTexture){
    GLuint sourceTexture = renderBloomExtractPass(inputTexture);
    for (int i = 0; i < BLOOM_LEVELS; ++i) { // store different bloom resolution to fbos
        BloomLevel &level = m_bloomLevels[i];
        renderBloomDownsamplePass(sourceTexture, level.buffer);
        sourceTexture = level.buffer.colorTex;
    }
    for (int i = 0; i < BLOOM_LEVELS; ++i) { // blur different resolution
        BloomLevel &level = m_bloomLevels[i];
        // Horizontal blur: buffer -> temp
        renderBloomBlurPass(level.buffer.colorTex, level.temp, true);
        // Vertical blur: temp -> buffer
        renderBloomBlurPass(level.temp.colorTex, level.buffer, false);
    }
}

// RenderPass: Bloom Combine
GLuint Realtime::renderBloomCombinePass(GLuint inputTexture){
    SceneFBO &target = getNextPostProcessFBO(inputTexture);
    beginPostProcessPass(m_bloomCombineShader, inputTexture, 0, target.fbo, target.width, target.height);
    // bind multi-scale bloom textures
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        glActiveTexture(GL_TEXTURE2 + i);
        glBindTexture(GL_TEXTURE_2D, m_bloomLevels[i].buffer.colorTex);
        std::string uniformName = "bloomLevel" + std::to_string(i);

        glUniform1i(glGetUniformLocation(m_bloomCombineShader, uniformName.c_str()), 2 + i);
    }
    glUniform1f(glGetUniformLocation(m_bloomCombineShader, "bloomIntensity"), settings.bloomIntensity);
    endPostProcessPass();
    // unbind
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        glActiveTexture(GL_TEXTURE2 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glActiveTexture(GL_TEXTURE0);
    return target.colorTex;
}
// RenderPass: Sky
void Realtime::renderSkyPass(const glm::mat4 &view, const glm::mat4 &proj, const glm::vec3 &cameraPos, int width, int height) {
    glm::mat4 inverseViewProj = glm::inverse(proj * view);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    glUseProgram(m_skyShader);

    glUniformMatrix4fv(glGetUniformLocation(m_skyShader, "inverseViewProj"), 1, GL_FALSE, &inverseViewProj[0][0]);
    glUniform3fv(glGetUniformLocation(m_skyShader, "cameraPosition"), 1, &cameraPos[0]);
    glUniform2f(glGetUniformLocation(m_skyShader, "resolution"),float(width), float(height));
    glUniform1f(glGetUniformLocation(m_skyShader, "gradingTime"), settings.gradingTime);

    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glUseProgram(0);

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);

    // Restore culling according to current pass
    if (!m_renderingReflection)
        glEnable(GL_CULL_FACE);
}
// RenderPass: Final Color + Depth Composition
void Realtime::renderCompositePass(GLuint colorTex, GLuint outputFBO, int width, int height, int x, int y) {
    // color texture by each effects
    beginPostProcessPass(m_postShader, colorTex, m_sceneFBO.depthTex, outputFBO, width, height, x, y);

    // Shadow map for the debug view (Khadija)
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_shadowFBO.depthTex);
    glUniform1i(glGetUniformLocation(m_postShader, "shadowTex"), 2);

    glUniform1i(glGetUniformLocation(m_postShader, "showDepth"), settings.showDepth);
    glUniform1i(glGetUniformLocation(m_postShader, "showShadowMap"),
                settings.showShadowMap && m_hasShadowLight);

    glUniform1f(glGetUniformLocation(m_postShader, "nearPlane"), settings.nearPlane);
    glUniform1f(glGetUniformLocation(m_postShader, "farPlane"),  settings.farPlane);
    setFogUniforms(false);   // FOGGY BRYCE

    endPostProcessPass();   // draws the fullscreen quad, unbinds units 0-2, re-enables depth test

    // Bryce Particles: drawn after the composite (and after fog) so sparks against the sky
    // stay visible; the scene's depth texture hides them behind objects
    // bool debugView = settings.showDepth || (settings.showShadowMap && m_hasShadowLight);
    // if (settings.particlesEnabled && !debugView) {
    //     glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
    //     glViewport(x, y, width, height);
    //     glDisable(GL_DEPTH_TEST);
    //     ParticleSystem::ParticleFog fog;
    //     fog.enabled = settings.fogEnabled;
    //     fog.mode = settings.fogMode;
    //     fog.start = settings.fogStart;
    //     fog.end = settings.fogEnd;
    //     fog.density = settings.fogDensity;
    //     // m_particles.draw(m_camera, m_sceneFBO.depthTex, fog);
    //     glActiveTexture(GL_TEXTURE0);
    //     glUseProgram(0);
    //     glEnable(GL_DEPTH_TEST);
    // }
}

GLuint Realtime::createColorTexture(int width, int height) {
    GLuint texture;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

void Realtime::createFBO(SceneFBO &target, int width, int height, bool hasDepth) {
    destroyFBO(target);

    target.width = width;
    target.height = height;
    target.colorTex = createColorTexture(width, height);
    if (hasDepth) {
        glGenTextures(1, &target.depthTex);
        glBindTexture(GL_TEXTURE_2D, target.depthTex);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glGenFramebuffers(1, &target.fbo); // create FBO
    glBindFramebuffer(GL_FRAMEBUFFER, target.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.colorTex, 0); // attach color texture
    if (hasDepth) { // attach depth
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, target.depthTex, 0);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "FBO is incomplete!" << std::endl;
    }
}

void Realtime::destroyFBO(SceneFBO &target) {
    if (target.fbo) glDeleteFramebuffers(1, &target.fbo);
    if (target.colorTex) glDeleteTextures(1, &target.colorTex);
    if (target.depthTex) glDeleteTextures(1, &target.depthTex);

    target = SceneFBO{};
}

void Realtime::createBloomFBOs(int width, int height)
{
    destroyBloomFBOs();
    createFBO(m_bloomExtractFBO, width, height, false);
    // bloom textures for different scale
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        width = std::max(1, width / 2);
        height = std::max(1, height / 2);
        createFBO(m_bloomLevels[i].buffer, width, height, false);
        createFBO(m_bloomLevels[i].temp, width, height, false);
    }
}

void Realtime::destroyBloomFBOs()
{
    destroyFBO(m_bloomExtractFBO);
    for (int i = 0; i < BLOOM_LEVELS; ++i) {
        destroyFBO(m_bloomLevels[i].buffer);
        destroyFBO(m_bloomLevels[i].temp);
    }
}

Realtime::SceneFBO &Realtime::getNextPostProcessFBO(GLuint inputTexture) {
    if (inputTexture == m_postProcessFBOs[0].colorTex) {
        return m_postProcessFBOs[1];
    }
    return m_postProcessFBOs[0];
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
    GLint useInstLoc = glGetUniformLocation(m_shadowShader, "useInstancing");

    // Reuse the instance buffers when they're current (built by the previous frame's
    // scene pass); otherwise draw one by one so shadows are never stale.
    bool instancedReady = settings.instancing && !m_instancesDirty && !settings.extraCredit1;
    if (instancedReady) {
        glUniform1i(useInstLoc, 1);
        for (int i = 0; i < kNumShapeTypes; i++) {
            for (int lod = 0; lod < kNumLodLevels; lod++) {
                const std::vector<float> &data = m_instanceData[i][lod];
                if (data.empty()) continue;
                m_shapeBuffers[i][lod].drawInstanced(GLsizei(data.size() / ShapeBuffer::kFloatsPerInstance));
            }
        }
        // textured objects aren't in the instance groups; draw them individually
        glUniform1i(useInstLoc, 0);
        GLint modelLoc = glGetUniformLocation(m_shadowShader, "modelMatrix");
        for (const DrawObject &obj : m_objects) {
            if (!obj.material.textureMap.isUsed) continue;
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &obj.modelMatrix[0][0]);
            m_shapeBuffers[obj.shapeIndex][0].draw();
        }
    } else {
        glUniform1i(useInstLoc, 0);
        GLint modelLoc = glGetUniformLocation(m_shadowShader, "modelMatrix");
        for (const DrawObject &obj : m_objects) {
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &obj.modelMatrix[0][0]);
            int lod = settings.extraCredit1 ? lodLevel(obj) : 0;   // match the scene pass
            m_shapeBuffers[obj.shapeIndex][lod].draw();
        }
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
        m_instancesDirty = true;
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
    case PrimitiveType::PRIMITIVE_GEODESIC: return kGeodesicIndex;
    case PrimitiveType::PRIMITIVE_LAGOON:   return kLagoonIndex;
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
    std::cout << "Scene lights: "
              << m_renderData.lights.size()
              << " Firework lights: "
              << m_particles.getLights().size()
              << std::endl;

    m_objects.clear();
    m_objects.reserve(m_renderData.shapes.size());
    // L-System Plants
    std::vector<TreePlacement> scenePlants;
    // For each shape
    for (const RenderShapeData &shape : m_renderData.shapes) {
        // If plant
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_PLANT) {
            // Copy settings
            TreePlacement plant;
            plant.transform = shape.ctm;
            // same seed - same plant
            plant.seed = unsigned(shape.primitive.seed);
            plant.fruit = shape.primitive.fruit;
            plant.species = Trees::speciesFromName(shape.primitive.species);
            plant.shape = shape.primitive.shape;
            plant.iterations = shape.primitive.iterations;
            scenePlants.push_back(plant);
            continue;
        }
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

    m_camera.setFromScene(m_renderData.cameraData);
    setupCameraPath();
    // Grow plants
    if (settings.lsystemTrees) addLSystemTrees(scenePlants);

    // Shadow Mapping: scene bounds (to fit the light frustum) + which light casts shadows


    // Fit the shadow map to the shadow CASTERS. Huge flat receivers (the 2400-unit
    // ground plane, the lagoon) are skipped: including them spreads the map's texels
    // over kilometres of empty ground and the shadows turn into giant blocks.
    // Receivers outside the map read the border depth (1.0), so they're simply lit.
    m_sceneCenter = glm::vec3(0.f);
    m_sceneRadius = 1.f;
    glm::vec3 lo(std::numeric_limits<float>::max()), hi(-std::numeric_limits<float>::max());
    int casters = 0;
    for (const DrawObject &o : m_objects) {
        glm::vec3 s(glm::length(glm::vec3(o.modelMatrix[0])),
                    glm::length(glm::vec3(o.modelMatrix[1])),
                    glm::length(glm::vec3(o.modelMatrix[2])));
        float smallest = std::min({s.x, s.y, s.z}), largest = std::max({s.x, s.y, s.z});
        if (smallest < 0.01f * largest) continue;   // flat plane: receives shadows, casts none
        lo = glm::min(lo, o.center - glm::vec3(o.radius));
        hi = glm::max(hi, o.center + glm::vec3(o.radius));
        casters++;
    }
    if (casters > 0) {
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

    // Bryce particles: firework launchers from the scene file
    m_particles.clear();
    for (const RenderFireworkData &fw : m_renderData.fireworks) {
        m_particles.addLauncher(fw.position, fw.data);
    }

    uploadSceneUniforms();
    updateTessellation(); // object count may have changed (count-based LOD)
    m_instancesDirty = true;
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
                int s1 = base1, s2 = base2;
                // Lower detail for plant parts
                if (i == kPlantSphereIndex || i == kPlantCylinderIndex) {
                    s1 = std::max(1, int(std::lround(base1 * kPlantDetail)));
                    s2 = std::max(1, int(std::lround(base2 * kPlantDetail)));
                }
                int p1 = std::max (1, s1 >> lod);
                int p2 = std::max (1, s2 >> lod);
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

// Build camera loop using keyframes from path file or default path
void Realtime::setupCameraPath() {
    // Center of path
    m_pathCenter = glm::vec3(0.f);
    m_pathRadius = 1.f;
    for (const DrawObject &obj : m_objects) {
        if (obj.shapeIndex == kGeodesicIndex) {
            m_pathCenter = obj.center;
            m_pathRadius = obj.radius / 0.866f * 0.5f; // bounding radius
            break;
        }
    }
    // Default keyframes
    std::vector<glm::vec3> offsets = {
        glm::vec3(0.00f, 1.40f, 5.00f), glm::vec3(1.91f, 1.74f, 4.62f),
        glm::vec3(3.54f, 2.04f, 3.54f), glm::vec3(4.62f, 2.23f, 1.91f),
        glm::vec3(5.00f, 2.30f, 0.00f), glm::vec3(4.62f, 2.23f, -1.91f),
        glm::vec3(3.54f, 2.04f, -3.54f), glm::vec3(1.91f, 1.74f, -4.62f),
        glm::vec3(0.00f, 1.40f, -5.00f), glm::vec3(-1.91f, 1.06f, -4.62f),
        glm::vec3(-3.54f, 0.76f, -3.54f), glm::vec3(-4.62f, 0.57f, -1.91f),
        glm::vec3(-5.00f, 0.50f, 0.00f), glm::vec3(-4.62f, 0.57f, 1.91f),
        glm::vec3(-3.54f, 0.76f, 3.54f), glm::vec3(-1.91f, 1.06f, 4.62f)
    };
    std::vector<float> seconds(offsets.size(), -1.f);
    // Speed
    float speed = kCameraPathSpeed;
    CameraPath::Mode mode = CameraPath::Mode::Quintic;
    // Path file
    std::string pathFile = settings.sceneFilePath;
    size_t dot = pathFile.find_last_of('.');
    if (dot != std::string::npos) pathFile = pathFile.substr(0, dot);
    pathFile += "_path.txt";
    if (CameraPath:: loadFile(pathFile, offsets, seconds, speed, mode)) {
        std::cout << "Camera path: loaded " << offsets.size() << " keyframes from file" << std::endl;
    } else {
        std::cout << "Camera path: using default" << std::endl;
    }
    // Time for segments
    // seconds or distance/speed
    const size_t n = offsets.size();
    std::vector<float> durations(n);
    for (size_t i = 0; i < n; i++) {
        const glm::vec3 &next = offsets[(i + 1) % n];
        durations[i] = seconds[i] > 0.f ? seconds[i] : glm::length(next - offsets[i]) / speed;
    }
    // Keyframes and orientations
    std::vector<glm::vec3> keyframes;
    std::vector<glm::quat> orientations;
    // Offsets
    for (const glm::vec3 &offset : offsets) {
        glm::vec3 key = m_pathCenter + m_pathRadius * offset;
        // Avoid going below ground
        key.y = std::max(key.y, kMinCameraHeight);
        keyframes.push_back(key);
        orientations.push_back(CameraPath::lookRotation(m_pathCenter - key));
    }
    // Make Bézier segments
    m_cameraPath.stop();
    m_cameraPath.setKeyframes(keyframes, orientations, durations, mode);
    std::cout << "Camera path: " << (mode == CameraPath::Mode::Quintic ? "quintic (C2)" : "cubic (C1)")
              << ", loop takes " << m_cameraPath.loopDuration() << " s" << std::endl;
}

void Realtime:: setCameraPathPlaying(bool play) {
    if (!m_sceneLoaded) return;
    if (play) m_cameraPath.start();
    else m_cameraPath.stop();
}

void Realtime:: restartCameraPath() {
    if (!m_sceneLoaded) return;
    setupCameraPath();
    m_cameraPath.start();
}
void Realtime:: setInstancing(bool on) {
    settings.instancing = on;
    m_instancesDirty = true;
}
void Realtime:: setLSystemTrees (bool on) {
    settings.lsystemTrees = on;
    sceneChanged ();
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
    if (event->isAutoRepeat()) return;

    // ---------- Particle Systems (Bryce) ----------
    // F: firework, B: big firework with trails (McCormick uses P R K I N G)
    glm::vec3 launchPos = m_pathCenter + glm::vec3(0.f, 10.f, 0.f);

    switch (event->key()) {
        case Qt::Key_P: setCameraPathPlaying(!isCameraPathPlaying()); break;
        case Qt::Key_R: restartCameraPath(); break;
        case Qt::Key_I: setInstancing(!settings.instancing); break;
        case Qt::Key_N: settings.normalMapping = !settings.normalMapping; break;
        case Qt::Key_G: setLSystemTrees(!settings.lsystemTrees); break;
        case Qt::Key_K:
            if (m_sceneLoaded) {
                glm::vec3 offset = (m_camera.getPosition() - m_pathCenter) / m_pathRadius;
                std::cout << offset.x << " " << offset.y << " " << offset.z << std::endl;
            }
            return;
        case Qt::Key_F: m_particles.launchFirework(launchPos); return;
        case Qt::Key_B: m_particles.launchBigFirework(launchPos); return;
        default: return;
    }
    if (onTogglesChanged) onTogglesChanged();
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
    // Disable mouse movement while camera path is playing
    if (m_mouseDown && !m_cameraPath.isPlaying()) {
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
    if (m_manualTime) return;   // record mode drives time itself
    m_seconds += deltaTime;
    // Bryce: fireworks keep animating even while the camera path plays
    if (settings.particlesEnabled) m_particles.update(deltaTime);
    // Camera path (McCormick)
    if (m_cameraPath.isPlaying()) {
        // Update time
        m_cameraPath.update(deltaTime);
        // Position, orientation
        glm::vec3 pos = m_cameraPath.position();
        glm::vec3 look = m_cameraPath.orientation() * glm::vec3(0.f, 0.f, -1.f);
        m_camera.setPose(pos, look);
        update();
        return;
    }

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

void Realtime::setFogUniforms(bool enabled) {
    glUniform1i(glGetUniformLocation(m_postShader, "fogEnabled"), enabled);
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
    // Debug
    auto fireworkLights = m_particles.getLights();

    if (!fireworkLights.empty()) {
        std::cout << "Scene lights: " << count
                  << " Firework lights: " << fireworkLights.size()
                  << std::endl;
    }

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

// ================== Record mode (main.cpp --record)
void Realtime::advance(float dt) {
    m_seconds += dt;
    if (settings.particlesEnabled) m_particles.update(dt);
    if (m_cameraPath.isPlaying()) {
        m_cameraPath.update(dt);
        glm::vec3 look = m_cameraPath.orientation() * glm::vec3(0.f, 0.f, -1.f);
        m_camera.setPose(m_cameraPath.position(), look);
    }
}

void Realtime::startCameraPath() {
    if (m_sceneLoaded) m_cameraPath.start();
}

void Realtime::setCameraPose(const glm::vec3 &pos, const glm::vec3 &look) {
    m_cameraPath.stop();
    m_camera.setPose(pos, look);
}

void Realtime::launchFireworkAt(const glm::vec3 &pos, bool big) {
    if (big) m_particles.launchBigFirework(pos);
    else m_particles.launchFirework(pos);
}
