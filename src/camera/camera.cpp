#include "camera.h"
#include "../utils/transforms.h"

#include <cmath>

void Camera::setFromScene(const SceneCameraData &data) {
    m_pos  = glm::vec3(data.pos);
    m_look = glm::normalize(glm::vec3(data.look));
    m_up   = glm::normalize(glm::vec3(data.up));
    m_heightAngle = data.heightAngle;
    updateView();
    updateProjection();
}

void Camera::setAspectRatio(float aspect) {
    if (aspect <= 0.f) return;
    m_aspect = aspect;
    updateProjection();
}

void Camera::setClipPlanes(float nearPlane, float farPlane) {
    m_near = nearPlane;
    m_far  = farPlane;
    updateProjection();
}

void Camera::translate(const glm::vec3 &delta) {
    m_pos += delta;
    updateView();
}

void Camera::rotate(const glm::vec3 &axis, float angle) {
    glm::vec3 newLook = glm::normalize(transforms::rotate3(axis, angle) * m_look);
    // Refuse rotations that would make look (anti)parallel to up: the camera
    // basis would collapse and the view would flip.
    if (std::abs(glm::dot(newLook, m_up)) > 0.995f) return;
    m_look = newLook;
    updateView();
}

void Camera::setPose(const glm::vec3 &pos, const glm::vec3 &look) {
    glm::vec3 dir = glm::normalize(look);
    m_pos = pos;
    m_look = look;
    m_up = std::abs(dir.y) > 0.995f ? glm::vec3(0.f, 0.f, -1.f) : glm::vec3(0.f, 1.f, 0.f);
    updateView();
}

glm::vec3 Camera::getRight() const {
    return glm::normalize(glm::cross(m_look, m_up));
}

void Camera::updateView() {
    // Orthonormal camera basis
    glm::vec3 w = -glm::normalize(m_look);
    glm::vec3 v = glm::normalize(m_up - glm::dot(m_up, w) * w);
    glm::vec3 u = glm::cross(v, w);

    // Rotation whose rows are u, v, w (glm constructor takes columns)
    glm::mat4 rotation(
        u.x, v.x, w.x, 0.f,
        u.y, v.y, w.y, 0.f,
        u.z, v.z, w.z, 0.f,
        0.f, 0.f, 0.f, 1.f);

    m_view = rotation * transforms::translate(-m_pos);
}

void Camera::updateProjection() {
    float tanH = std::tan(m_heightAngle / 2.f);
    float tanW = m_aspect * tanH;

    // 1. Scale the view volume to the canonical frustum (far plane at z = -1)
    glm::mat4 scale(1.f);
    scale[0][0] = 1.f / (m_far * tanW);
    scale[1][1] = 1.f / (m_far * tanH);
    scale[2][2] = 1.f / m_far;

    // 2. Unhinge: perspective frustum -> parallel view volume, c = -near/far
    float c = -m_near / m_far;
    glm::mat4 unhinge(1.f);
    unhinge[2][2] = 1.f / (1.f + c);
    unhinge[3][2] = -c / (1.f + c);
    unhinge[2][3] = -1.f;
    unhinge[3][3] = 0.f;

    // 3. Remap z from [-1, 0] to OpenGL's [-1, 1] clip range
    glm::mat4 remap(1.f);
    remap[2][2] = -2.f;
    remap[3][2] = -1.f;

    m_proj = remap * unhinge * scale;
}
