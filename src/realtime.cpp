#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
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
    for (ShapeBuffer &buffer : m_shapeBuffers) {
        buffer.destroy();
    }
    glDeleteProgram(m_shader);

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

    std::cout << "uniform locs: model=" << m_uniforms.model << " view=" << m_uniforms.view
              << " proj=" << m_uniforms.proj << " diffuse=" << m_uniforms.cDiffuse << std::endl;

    for (ShapeBuffer &buffer : m_shapeBuffers) {
        buffer.create();
    }

    m_camera.setAspectRatio(float(size().width()) / float(size().height()));
    m_camera.setClipPlanes(settings.nearPlane, settings.farPlane);

    m_glInitialized = true;
    updateTessellation();
}

void Realtime::paintGL() {
    // Students: anything requiring OpenGL calls every frame should be done here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!m_sceneLoaded) return;

    glUseProgram(m_shader);

    glUniformMatrix4fv(m_uniforms.view, 1, GL_FALSE, &m_camera.getViewMatrix()[0][0]);
    glUniformMatrix4fv(m_uniforms.proj, 1, GL_FALSE, &m_camera.getProjectionMatrix()[0][0]);
    glm::vec3 camPos = m_camera.getPosition();
    glUniform3fv(m_uniforms.cameraPos, 1, &camPos[0]);

    for (const DrawObject &obj : m_objects) {
        glUniformMatrix4fv(m_uniforms.model, 1, GL_FALSE, &obj.modelMatrix[0][0]);
        glUniformMatrix3fv(m_uniforms.normal, 1, GL_FALSE, &obj.normalMatrix[0][0]);
        glUniform3fv(m_uniforms.cAmbient,  1, &obj.material.cAmbient[0]);
        glUniform3fv(m_uniforms.cDiffuse,  1, &obj.material.cDiffuse[0]);
        glUniform3fv(m_uniforms.cSpecular, 1, &obj.material.cSpecular[0]);
        glUniform1f(m_uniforms.shininess, obj.material.shininess);

        m_shapeBuffers[obj.shapeIndex].draw();
    }

    GLenum e = glGetError();
    if (e != GL_NO_ERROR) std::cout << "GL error: " << e << std::endl;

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
        m_objects.push_back({index, shape.ctm, normalMatrix, shape.primitive.material});
    }

    m_camera.setFromScene(m_renderData.cameraData);
    uploadSceneUniforms();

    glm::vec3 p = m_camera.getPosition();
    std::cout << "objects=" << m_objects.size() << " lights=" << m_renderData.lights.size()
              << " camera=(" << p.x << "," << p.y << "," << p.z << ")"
              << " near=" << settings.nearPlane << " far=" << settings.farPlane << std::endl;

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
    if (settings.shapeParameter1 == m_param1 && settings.shapeParameter2 == m_param2) return;
    m_param1 = settings.shapeParameter1;
    m_param2 = settings.shapeParameter2;

    for (int i = 0; i < kNumShapeTypes; i++) {
        m_shapeBuffers[i].upload(m_shapes[i]->generate(m_param1, m_param2));
    }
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
