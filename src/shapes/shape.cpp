#include "shape.h"

#include <algorithm>
#include <cmath>

const std::vector<float> &Shape::generate(int param1, int param2) {
    m_vertexData.clear();
    build(std::max(param1, minParam1()), std::max(param2, minParam2()));
    return m_vertexData;
}

void Shape::insertVertex(const glm::vec3 &pos, const glm::vec3 &normal) {
    // m_vertexData.insert(m_vertexData.end(), {pos.x, pos.y, pos.z, normal.x, normal.y, normal.z});
    insertVertex(Vertex{pos, normal, glm::vec2(0.f), glm::vec4(0.f)});
}

void Shape::insertVertex(const Vertex &v) {
    m_vertexData.insert(m_vertexData.end(), {
        v.pos.x, v.pos.y, v.pos.z,
        v.normal.x, v.normal.y, v.normal.z,
        v.uv.x, v.uv.y,
        v.tangent.x, v.tangent.y, v.tangent.z, v.tangent.w
                                            });
}

void Shape::insertTriangle(const Vertex &a, const Vertex &b, const Vertex &c) {
    insertVertex(a);
    insertVertex(b);
    insertVertex(c);
}
void Shape::insertTriangle(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2,
                           const glm::vec3 &n0, const glm::vec3 &n1, const glm::vec3 &n2) {
    insertVertex(p0, n0);
    insertVertex(p1, n1);
    insertVertex(p2, n2);
}

// ------------------------------------------------------------------ RevolvedShape

void RevolvedShape::build(int param1, int param2) {
    for (const ProfileSegment &segment : profile(param1)) {
        revolveSegment(segment, param2);
    }
}

void RevolvedShape::revolveSegment(const ProfileSegment &segment, int slices) {
    const float twoPi = 2.f * float(M_PI);

    auto position = [](const ProfilePoint &p, float theta) {
        return glm::vec3(p.r * std::cos(theta), p.y, p.r * std::sin(theta));
    };
    auto normal = [](const ProfilePoint &p, float theta) {
        return glm::normalize(glm::vec3(p.nr * std::cos(theta), p.ny, p.nr * std::sin(theta)));
    };

    for (int s = 0; s < slices; s++) {
        float theta0 = twoPi * s / slices;
        float theta1 = twoPi * (s + 1) / slices;
        float thetaMid = 0.5f * (theta0 + theta1);

        for (size_t i = 0; i + 1 < segment.size(); i++) {
            const ProfilePoint &a = segment[i];     // upper edge of the tile
            const ProfilePoint &b = segment[i + 1]; // lower edge of the tile

            // Seen from outside, increasing theta runs right-to-left
            glm::vec3 tl = position(a, theta1), tr = position(a, theta0);
            glm::vec3 bl = position(b, theta1), br = position(b, theta0);

            // A point on the axis (cone tip, cap centre, sphere pole) gets the
            // normal of the wedge's middle angle, so cone tips shade smoothly.
            glm::vec3 ntl = normal(a, a.r == 0.f ? thetaMid : theta1);
            glm::vec3 ntr = normal(a, a.r == 0.f ? thetaMid : theta0);
            glm::vec3 nbl = normal(b, b.r == 0.f ? thetaMid : theta1);
            glm::vec3 nbr = normal(b, b.r == 0.f ? thetaMid : theta0);

            // Skip the zero-area triangle when an edge collapses onto the axis
            if (b.r != 0.f) insertTriangle(tl, bl, br, ntl, nbl, nbr);
            if (a.r != 0.f) insertTriangle(tl, br, tr, ntl, nbr, ntr);
        }
    }
}
