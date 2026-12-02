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
    m_colorGrading.destroy();

    glDeleteProgram(m_shader);

    destroyFBO(m_sceneFBO);
    for (auto &fbo : m_postProcessFBOs) {
        destroyFBO(fbo);
    }
    destroyBloomFBOs();
    glDeleteBuffers(1, &m_quadVBO);
    glDeleteVertexArrays(1, &m_quadVAO);
    glDeleteProgram(m_postShader);

    glDeleteProgram(m_colorGradingShader);
    glDeleteProgram(m_toneMappingShader);
    glDeleteProgram(m_bloomExtractShader);
    glDeleteProgram(m_bloomBlurShader);
    glDeleteProgram(m_bloomDownsampleShader);
    glDeleteProgram(m_bloomCombineShader);
    m_colorGradingShader = 0;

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

    // Shader: Bloom
    m_bloomExtractShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                             ":/resources/shaders/bloomextract.frag");
    m_bloomBlurShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                          ":/resources/shaders/bloomblur.frag");
    m_bloomDownsampleShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                                ":/resources/shaders/bloomdownsample.frag");
    m_bloomCombineShader = ShaderLoader::createShaderProgram(":/resources/shaders/postprocess.vert",
                                                             ":/resources/shaders/bloomcombine.frag");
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

    // Pass 1: scene -> offscreen FBO (color + depth texture)
    glBindFramebuffer(GL_FRAMEBUFFER, m_sceneFBO.fbo);
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_sceneLoaded) renderScenePass();
    // Pass 2: Post-processing
    GLuint currentColorTexture = m_sceneFBO.colorTex;
    // TODO: Bloom
    // TODO: Color Grading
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
}
// PostProcess: Unified
void Realtime::beginPostProcessPass(GLuint shader, GLuint colorTexture, GLuint depthTexture,
                                    GLuint outputFBO, int width, int height, int x, int y) {
    // output target
    glBindFramebuffer(GL_FRAMEBUFFER, outputFBO);
    glViewport(x, y, width, height);

    // rendering
    glDisable(GL_DEPTH_TEST);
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

    // Cleanup
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
}
// RenderPass: Phong
void Realtime::renderScenePass() {
    glUseProgram(m_shader);

    glUniformMatrix4fv(m_uniforms.view, 1, GL_FALSE, &m_camera.getViewMatrix()[0][0]);
    glUniformMatrix4fv(m_uniforms.proj, 1, GL_FALSE, &m_camera.getProjectionMatrix()[0][0]);
    glm::vec3 camPos = m_camera.getPosition();
    glUniform3fv(m_uniforms.cameraPos, 1, &camPos[0]);

    // Extra credit 3: wireframe view, to make tessellation/LOD changes visible
    glPolygonMode(GL_FRONT_AND_BACK, settings.extraCredit3 ? GL_LINE : GL_FILL);

    for (const DrawObject &obj : m_objects) {
        glUniformMatrix4fv(m_uniforms.model, 1, GL_FALSE, &obj.modelMatrix[0][0]);
        glUniformMatrix3fv(m_uniforms.normal, 1, GL_FALSE, &obj.normalMatrix[0][0]);
        glUniform3fv(m_uniforms.cAmbient,  1, &obj.material.cAmbient[0]);
        glUniform3fv(m_uniforms.cDiffuse,  1, &obj.material.cDiffuse[0]);
        glUniform3fv(m_uniforms.cSpecular, 1, &obj.material.cSpecular[0]);
        glUniform1f(m_uniforms.shininess, obj.material.shininess);

        int lod = settings.extraCredit1 ? lodLevel(obj) : 0;
        m_shapeBuffers[obj.shapeIndex][lod].draw();
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glUseProgram(0);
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
    beginPostProcessPass(m_bloomBlurShader, inputTexture, 0, target.fbo, target.width, target.height);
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
// RenderPass: Final Color + Depth Composition
void Realtime::renderCompositePass(GLuint colorTex, GLuint outputFBO, int width, int height, int x, int y) {
    // color texture by each effects
    beginPostProcessPass(m_postShader, colorTex, m_sceneFBO.depthTex, outputFBO, width, height, x, y);

    glUniform1i(glGetUniformLocation(m_postShader, "showDepth"), settings.showDepth);
    glUniform1f(glGetUniformLocation(m_postShader, "nearPlane"), settings.nearPlane);
    glUniform1f(glGetUniformLocation(m_postShader, "farPlane"),  settings.farPlane);

    endPostProcessPass();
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

    m_camera.setFromScene(m_renderData.cameraData);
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