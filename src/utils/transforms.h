#pragma once

#include <glm/glm.hpp>
#include <cmath>

// Hand-written replacements for glm::translate / glm::scale / glm::rotate,
// which the Realtime handout does not allow in new code.
// Note: glm::mat4 is column-major, so mat[col][row].
namespace transforms {

inline glm::mat4 translate(const glm::vec3 &t) {
    glm::mat4 m(1.f);
    m[3] = glm::vec4(t, 1.f);
    return m;
}

inline glm::mat4 scale(const glm::vec3 &s) {
    glm::mat4 m(1.f);
    m[0][0] = s.x;
    m[1][1] = s.y;
    m[2][2] = s.z;
    return m;
}

// Rodrigues' rotation formula: rotate by `angle` radians about `axis`
// (right-hand rule). The axis does not need to be normalized.
inline glm::mat3 rotate3(const glm::vec3 &axis, float angle) {
    glm::vec3 a = glm::normalize(axis);
    float c = std::cos(angle), s = std::sin(angle), t = 1.f - c;
    // Written as columns
    return glm::mat3(
        glm::vec3(t*a.x*a.x + c,     t*a.x*a.y + s*a.z, t*a.x*a.z - s*a.y),
        glm::vec3(t*a.x*a.y - s*a.z, t*a.y*a.y + c,     t*a.y*a.z + s*a.x),
        glm::vec3(t*a.x*a.z + s*a.y, t*a.y*a.z - s*a.x, t*a.z*a.z + c));
}

inline glm::mat4 rotate(const glm::vec3 &axis, float angle) {
    return glm::mat4(rotate3(axis, angle));
}

} // namespace transforms
