#include "shapebuffer.h"
#include "../shapes/shape.h"

namespace {
constexpr GLsizei kFloatsPerVertex = Shape::kFloatsPerVertex;
}

// Creates GPU buffer for one shape
void ShapeBuffer::create() {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    // 2nd buffer
    // 1 per instance of shape
    glGenBuffers(1, &m_instanceVbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    const GLsizei stride = kFloatsPerVertex * sizeof(GLfloat);
    glEnableVertexAttribArray(0); // position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(0));
    glEnableVertexAttribArray(1); // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(6 * sizeof(GLfloat)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(8 * sizeof(GLfloat)));

    // Instance buffer
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    std::vector<float> empty(kFloatsPerInstance, 0.f);
    glBufferData(GL_ARRAY_BUFFER, empty.size() * sizeof(GLfloat), empty.data(), GL_STREAM_DRAW);
    // Floats per instance
    const GLsizei instanceStride = kFloatsPerInstance * sizeof(GLfloat);
    const int layout[12][3] = {
        // Model matrix
        {4, 4, 0}, {5, 4, 4}, {6, 4, 8}, {7, 4, 12},
        // Normal matrix
        {8, 3, 16}, {9, 3, 19}, {10, 3, 22},
        // Ambient
        {11, 3, 25},
        // Diffuse
        {12, 3, 28},
        // Specular
        {13, 3, 31},
        // Shininess
        {14, 1, 34},
        // Emissive
        {15, 3, 35}
    };
    for (int k = 0; k < 12; k++) {
        GLuint location = GLuint(layout[k][0]);
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location,  layout[k][1], GL_FLOAT, GL_FALSE, instanceStride,
                              reinterpret_cast<void *>(layout[k][2] * sizeof(GLfloat)));
        // Advance once for instance
        glVertexAttribDivisor(location, 1);
    }
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void ShapeBuffer::upload(const std::vector<float> &data) {
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(GLfloat), data.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    m_vertexCount = GLsizei(data.size() / kFloatsPerVertex);
}

// Copies instance's matrices and material to GPU
// Called when instances change (dirty)
void ShapeBuffer::uploadInstances(const std::vector<float> &data) {
    // Nothing to draw
    if (data.empty()) return;
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(GLfloat), data.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// Draw instanceCount copies of shape in 1 draw call
void ShapeBuffer::drawInstanced(GLsizei instanceCount) const {
    glBindVertexArray(m_vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, m_vertexCount, instanceCount);
    glBindVertexArray(0);
}

void ShapeBuffer::draw() const {
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    glBindVertexArray(0);
}

void ShapeBuffer::destroy() {
    glDeleteBuffers(1, &m_vbo);
    glDeleteBuffers(1, &m_instanceVbo);
    glDeleteVertexArrays(1, &m_vao);
    m_vbo =0;
    m_vao = 0;
    m_instanceVbo = 0;
    m_vertexCount = 0;
}
