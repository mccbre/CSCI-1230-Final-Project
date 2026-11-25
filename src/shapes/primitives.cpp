#include "primitives.h"

#include <cmath>

namespace {

// `steps` equal segments of the straight line from `from` to `to`, all
// sharing one normal (steps + 1 points).
std::vector<RevolvedShape::ProfilePoint> line(float r0, float y0, float r1, float y1,
                                              float nr, float ny, int steps);

} // namespace

// ------------------------------------------------------------------ Cube

void Cube::build(int param1, int /*param2*/) {
    const glm::vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
    makeFace( X, Y, param1);
    makeFace(-X, Y, param1);
    makeFace( Y, -Z, param1);
    makeFace(-Y, Z, param1);
    makeFace( Z, Y, param1);
    makeFace(-Z, Y, param1);
}

// Builds one face as a grid of tiles. `up` is the face's up direction as seen
// from outside; `right` follows from it, so every face winds CCW.
void Cube::makeFace(const glm::vec3 &normal, const glm::vec3 &up, int divisions) {
    glm::vec3 right = glm::cross(up, normal);
    glm::vec3 center = 0.5f * normal;
    auto point = [&](int col, int row) {
        float u = float(col) / divisions - 0.5f;
        float v = 0.5f - float(row) / divisions;
        return center + u * right + v * up;
    };

    for (int row = 0; row < divisions; row++) {
        for (int col = 0; col < divisions; col++) {
            glm::vec3 tl = point(col, row),     tr = point(col + 1, row);
            glm::vec3 bl = point(col, row + 1), br = point(col + 1, row + 1);
            insertTriangle(tl, bl, br, normal, normal, normal);
            insertTriangle(tl, br, tr, normal, normal, normal);
        }
    }
}

// ------------------------------------------------------------------ Sphere

std::vector<RevolvedShape::ProfileSegment> Sphere::profile(int param1) const {
    // Semicircle from the north pole (phi = 0) to the south pole (phi = pi)
    ProfileSegment arc;
    for (int i = 0; i <= param1; i++) {
        float phi = float(M_PI) * i / param1;
        float r = (i == 0 || i == param1) ? 0.f : std::sin(phi); // exact zero at poles
        float y = std::cos(phi);
        arc.push_back({0.5f * r, 0.5f * y, r, y});
    }
    return {arc};
}

// ------------------------------------------------------------------ Cylinder

std::vector<RevolvedShape::ProfileSegment> Cylinder::profile(int param1) const {
    return {
        line(0.f,  0.5f, 0.5f,  0.5f, 0.f,  1.f, param1),  // top cap, centre -> rim
        line(0.5f, 0.5f, 0.5f, -0.5f, 1.f,  0.f, param1),  // side, top -> bottom
        line(0.5f,-0.5f, 0.f,  -0.5f, 0.f, -1.f, param1),  // bottom cap, rim -> centre
    };
}

// ------------------------------------------------------------------ Cone

std::vector<RevolvedShape::ProfileSegment> Cone::profile(int param1) const {
    // The side satisfies r = 0.25 - 0.5y, so its outward normal is (2, 1)/sqrt(5)
    // (normalized later, per vertex).
    return {
        line(0.f,  0.5f, 0.5f, -0.5f, 2.f,  1.f, param1),  // side, tip -> base rim
        line(0.5f,-0.5f, 0.f,  -0.5f, 0.f, -1.f, param1),  // bottom cap, rim -> centre
    };
}

// ------------------------------------------------------------------ helpers

namespace {

std::vector<RevolvedShape::ProfilePoint> line(float r0, float y0, float r1, float y1,
                                              float nr, float ny, int steps) {
    std::vector<RevolvedShape::ProfilePoint> points;
    for (int i = 0; i <= steps; i++) {
        float t = float(i) / steps;
        points.push_back({r0 + t * (r1 - r0), y0 + t * (y1 - y0), nr, ny});
    }
    return points;
}

} // namespace
