#include "geodesicsphere.h"

#include <cmath>
#include <utility>
#include <numbers>

// Helpers and constants
namespace{
// Height of equilateral triangle
constexpr float kPanelV = std::numbers::sqrt3_v<float> / 2.0f;
// Pitch angle of sloped facets of geodesic sphere
constexpr float kPanelSlopeDegrees = 22.f;

// Calculates vertex for faces of subdivided polyhedron
// Triangle points A, B, C
// At barycentric coordinates (i, j) out of n divisions
// Projected onto sphere
glm::vec3 facePoint(const glm::vec3 &A, const glm::vec3 &B, const glm::vec3 &C, int i, int j, int n) {
    glm::vec3 p = A + (B - A) * (float(i) / n) + (C - A) * (float(j) / n);
    return 0.5f * glm::normalize(p);
}
}

// Adds flat triagular panel
// Equilateral UV coordinates
void GeodesicSphere::insertFlatPanel(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
    insertUVTriangle(a, b, c, glm::vec2(0.f, 0.f), glm::vec2(1.f, 0.f), glm::vec2(0.5f, kPanelV));
}

// Build geodesic sphere
// Starts with icosahedron and divides trianglular faces into
// param1^2 smaller trianglular faces
// Vertices projected onto sphere.
void GeodesicSphere::build(int param1, int param2) {
    // Golden ratio - 12 vertices of regular icosahedron
    const float t = (1.f + std::sqrt(5.f)) / 2.f;
    const glm::vec3 v[12] = {
        {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
        {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
        {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1},
    };
    // Vertices of 20 equilateral triangles of icosahedron
    const int faces[20][3] = {
        {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
        {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
        {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
        {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1},
    };
    // Subdivision frequency per icosahedron edge
    const int n = param1;
    // For each triangle in icosahedron (20)
    for (int f = 0; f < 20; f++) {
        glm::vec3 A = v[faces[f][0]];
        glm::vec3 B = v[faces[f][1]];
        glm::vec3 C = v[faces[f][2]];
        // If face normal points inward, swap B and C
        if (glm::dot(glm::cross(B - A, C - A), A + B + C) < 0.f) std::swap(B, C);
        // Loop through barycentric grid
        for (int i = 0; i < n; i++) {
            for (int j = 0; i + j < n; j++) {
                // Upward pointing sub traingle
                addPanel(facePoint(A, B, C, i, j, n),
                            facePoint(A, B, C, i + 1, j, n),
                            facePoint(A, B, C, i, j + 1, n));
                // Downward pointing sub triangle
                if (i + j + 1 < n) {
                    addPanel(facePoint(A, B, C, i + 1, j, n),
                                facePoint(A, B, C, i + 1, j + 1, n),
                                facePoint(A, B, C, i, j + 1, n));
                }
            }
        }
    }
}

// Adds panel for subdivided triangle
// Either flat tile or 3D pyramid tile
void GeodesicSphere::addPanel(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
    if (m_raisedPanels) insertRaisedPanel(a, b, c);
    else insertFlatPanel(a, b, c);
}

// Makes 3D raised pyramid panel by raising center point outward
void GeodesicSphere::insertRaisedPanel(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
    glm::vec3 faceNormal = glm::normalize(glm::cross(b - a, c - a));
    glm::vec3 centroid = (a + b + c) / 3.f;
    // Distance from center to midpoint on edge of triangle
    float inradius = glm::length(b - a) / (2.f * std::sqrt(3.f));
    // Outward apex
    glm::vec3 apex = centroid + faceNormal * (inradius * std::tan(glm::radians(kPanelSlopeDegrees)));
    // Map corners to equilateral UV triangle
    const glm::vec2 uvA(0.f, 0.f);
    const glm::vec2 uvB(1.f, 0.f);
    const glm::vec2 uvC(0.5f, kPanelV);
    // Map apex to center
    const glm::vec2 uvApex(0.5f, kPanelV / 3.f);
    // 3 sloped faces of pyramid
    insertUVTriangle(a, b, apex, uvA, uvB, uvApex);
    insertUVTriangle(b, c, apex, uvB, uvC, uvApex);
    insertUVTriangle(c, a, apex, uvC, uvA, uvApex);
}

// Uses vertices and uv coordinates to calculate surface orientation for normal mapping
// Appends vertices
void GeodesicSphere::insertUVTriangle(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2,
                                      const glm::vec2 &t0, const glm::vec2 &t1, const glm::vec2 &t2) {
    // Compute flat face normal
    glm::vec3 normal = glm::normalize(glm::cross(p1 - p0, p2 - p0));
    // Calculate position and change in UV across edges
    glm::vec3 e1 = p1 - p0;
    glm::vec3 e2 = p2 - p0;
    glm::vec2 d1 = t1 - t0;
    glm::vec2 d2 = t2 - t0;
    // Find tangent and bitangent vectors
    float det = d1.x * d2.y - d2.x * d1.y;
    glm::vec3 tangent = (e1 * d2.y - e2 * d1.y) / det;
    glm::vec3 bitangent = (e2 * d1.x - e1 * d2.x) / det;
    // Gram-Schmidt - orthogonal tangent to face normal
    tangent = glm::normalize(tangent - normal * glm::dot(normal, tangent));
    // Store handedness
    float w = glm::dot(glm::cross(normal, tangent), bitangent) < 0.f ? -1.f : 1.f;
    glm::vec4 t(tangent, w);
    // Append new vertices
    insertTriangle(Vertex{p0, normal, t0, t},
                   Vertex{p1, normal, t1, t},
                   Vertex{p2, normal, t2, t});
}
