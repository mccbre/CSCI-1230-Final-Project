#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <vector>

// Owns one VAO + VBO holding interleaved [position, normal] vertex data.
// Exactly one of these exists per primitive type; every object of that type
// in the scene is drawn from the same buffer with its own model matrix.
class ShapeBuffer {
public:
    static constexpr int kFloatsPerInstance = 38;
    void create();                                // needs a current GL context
    void upload(const std::vector<float> &data);  // replaces the vertex data
    void uploadInstances(const std::vector<float> &data);
    void draw() const;
    void drawInstanced(GLsizei instanceCount) const;
    void destroy();

private:
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_instanceVbo = 0;
    GLsizei m_vertexCount = 0;
};
