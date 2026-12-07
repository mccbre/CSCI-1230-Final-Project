#pragma once

#include <glm/glm.hpp>
#include "../utils/scenedata.h"

// Perspective camera that owns its view and projection matrices.
// The matrices are rebuilt only when something they depend on changes.
class Camera {
public:
    void setFromScene(const SceneCameraData &data);
    void setAspectRatio(float aspect);
    void setClipPlanes(float nearPlane, float farPlane);

    // Movement
    void translate(const glm::vec3 &delta);               // world-space offset
    void rotate(const glm::vec3 &axis, float angle);      // rotates the look direction
    void setPose(const glm::vec3 &pos, const glm::vec3 &look);

    const glm::mat4 &getViewMatrix() const       { return m_view; }
    const glm::mat4 &getProjectionMatrix() const { return m_proj; }
    glm::vec3 getPosition() const { return m_pos; }
    glm::vec3 getLook() const     { return m_look; }
    glm::vec3 getRight() const;   // unit vector perpendicular to look and up

private:
    void updateView();
    void updateProjection();

    glm::vec3 m_pos  = glm::vec3(0.f, 0.f, 5.f);
    glm::vec3 m_look = glm::vec3(0.f, 0.f, -1.f);
    glm::vec3 m_up   = glm::vec3(0.f, 1.f, 0.f);

    float m_heightAngle = glm::radians(45.f);
    float m_aspect = 4.f / 3.f;
    float m_near = 0.1f;
    float m_far  = 100.f;

    glm::mat4 m_view = glm::mat4(1.f);
    glm::mat4 m_proj = glm::mat4(1.f);
};
