#include "lagoon.h"

#include <cmath>

// Calculates wavy radius multiplier for given angle about center
// of lagoon
float Lagoon:: outline(float angle) {
    return 0.92f
           + 0.05f * std::sin(2.f * angle + 0.7f)
           + 0.02f * std::sin(3.f * angle + 2.1f)
           + 0.01f * std::sin(5.f * angle + 4.0f);
}

// Build 3D triangle mesh for lagoon
void Lagoon::build(int param1, int param2) {
    const float twoPi = 2.f * float(M_PI);
    // normal
    const glm:: vec3 up(0.f, 1.f, 0.f);
    // center point
    const glm:: vec3 top(0.f, 0.5f, 0.f);
    // Loop around 360 degrees in kSlices
    for (int s = 0; s < kSlices; s++) {
        // Initial and final angle for slice
        float a0 = twoPi * float(s) / float(kSlices);
        float a1 = twoPi * float(s + 1) / float(kSlices);
        // Unit vectors for angles
        glm::vec3 r0(std::cos(a0), 0.f, std::sin(a0));
        glm::vec3 r1(std::cos(a1), 0.f, std::sin(a1));
        // Vertices
        // Top perimeter
        glm::vec3 p0 = top + 0.5f * outline(a0) * r0;
        glm::vec3 p1 = top + 0.5f * outline(a1) * r1;
        // Top cap
        insertTriangle(top, p1, p0, up, up, up);
    }
}