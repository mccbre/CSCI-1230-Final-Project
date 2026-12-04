#include "normalmap.h"

#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
// Equilateral triangle in uv
const glm::vec2 kCorner[3] = {
    glm::vec2(0.f, 0.f), glm::vec2(1.f, 0.f), glm::vec2(0.5f, std::sqrt(3.f) / 2.f)
};
// Center of triangle
const glm::vec2 kCentroid = (kCorner[0] + kCorner[1] + kCorner[2]) / 3.f;

// Barycentric coordinates of given p in triangle
glm::vec3 barycentric(const glm::vec2 &p) {
    glm::vec2 e1 = kCorner[1] - kCorner[0];
    glm::vec2 e2 = kCorner[2] - kCorner[0];
    glm::vec2 d = p - kCorner[0];
    // 2D cross products
    float det = e1.x * e2.y - e1.y * e2.x;
    float l1 = (d.x * e2.y - d.y * e2.x) / det;
    float l2 = (e1.x * d.y - e1.y * d.x) / det;
    return glm::vec3(1.f - l1 - l2, l1, l2);
}

// Find closes edge
// Smallest barycentric weight
int closestEdge(const glm::vec3 &bary) {
    int k = 0;
    if (bary[1] < bary[k]) k = 1;
    if (bary[2] < bary[k]) k = 2;
    return k;
}

// Direction from corner k to opposite edge
glm::vec2 towardEdge(int k) {
    return glm::normalize(kCentroid - kCorner[k]);
}

// Tilt normal up by angle to dir
glm::vec3 tilted(const glm::vec2 &dir, float angle) {
    return glm::vec3(dir * std::sin(angle), std::cos(angle));
}

// Used for storing texture
unsigned char encode(float x) {
    return (unsigned char)(std::clamp(x * 0.5f + 0.5f, 0.f, 1.f) * 255.f + .5f);
}

// Write normal mapping for one pixel
void writePixel(std::vector<unsigned char> &pixels, int size, int x, int y, const glm::vec3 &n, float alpha) {
    unsigned char *px = &pixels[(y * size + x) * 4];
    px[0] = encode(n.x);
    px[1] = encode(n.y);
    px[2] = encode(n.z);
    px[3] = (unsigned char)(std::clamp(alpha, 0.f, 1.f) * 255.f + 0.5f);
}

// Uploads pixels as mipmapped texture
GLuint upload(const std::vector<unsigned char> &pixels, int size, GLint wrap = GL_CLAMP_TO_EDGE) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

// Height of slab at (u, v)
// Helper for concrete detail
// Slopes down at edges
float tileHeight(float u, float v, float bevelWidth, float bevelHeight) {
    u -= std::floor(u);
    v -= std::floor(v);
    float edge = std::min(std::min(u, 1.f - u), std::min(v, 1.f - v));
    // Rise to top height
    return glm:: smoothstep(0.f, bevelWidth, edge) * bevelHeight;
}
}

// Details on Geodesic Sphere on one triangular panel
// Grooves along lines, bolts
GLuint NormalMap::createDetailTexture(int size, float grooveWidth, float grooveDegrees, float boltRadius, float ridgeWidth) {
    const float grooveAngle = glm::radians(grooveDegrees);
    std::vector<unsigned char> pixels(size * size * 4);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            glm::vec2 uv((x + 0.5f) / size, (y + 0.5f) / size);
            glm::vec3 bary = barycentric(uv);
            int k = closestEdge(bary);
            glm::vec3 n(0.f, 0.f, 1.f);
            float alpha = 1.f;
            // Groove at edge
            float t = 1.f - glm::smoothstep(0.f, grooveWidth, bary[k]);
            if (t > 0.f) {
                n = glm::normalize(glm::mix(n, tilted(towardEdge(k), grooveAngle), t));
                alpha = 1.f - 0.4f * t;
            }
            // Fold lines
            float ridgeDist = 1e9f;
            glm::vec2 towardRidge(0.f);
            for (int c = 0; c < 3; c++) {
                glm::vec2 dir = glm::normalize(kCorner[c] - kCentroid);
                glm::vec2 d = uv - kCentroid;
                float along = glm::dot(d, dir);
                if (along <= 0.f) continue;
                glm::vec2 perp = d - dir * along;
                float dist = glm::length(perp);
                if (dist < ridgeDist) {
                    ridgeDist = dist;
                    towardRidge = dist > 0.f ? -perp / dist : glm::vec2(0.f);
                }
            }
            float rt = 1.f - glm::smoothstep(0.f, ridgeWidth, ridgeDist);
            if (rt > 0.f) {
                n = glm::normalize(glm::mix(n, tilted(towardRidge, glm::radians(12.f)), rt));
                alpha = std::min(alpha, 1.f - 0.6f * rt);
            }
            // Bolts
            for (int c = 0; c < 3; c++) {
                glm::vec2 offset = (uv - kCorner[c]) / boltRadius;
                float r2 = glm::dot(offset, offset);
                if (r2 < 1.f) {
                    // Dome shape
                    n = glm::normalize(glm::vec3(offset * 0.7f, std::sqrt(1.f - r2)));
                    alpha = 0.85f;
                }
            }
            writePixel(pixels, size, x, y, n, alpha);
        }
    }
    return upload(pixels, size);
}

// Ripple normal mapping on lagoon
GLuint NormalMap::createRippleTexture(int size, float strength) {
    // 8 waves
    const glm::vec4 waves[8] = {
        glm::vec4( 3.f, 1.f, 1.00f, 0.0f),
        glm::vec4(-2.f, 3.f, 0.80f, 1.3f),
        glm::vec4( 1.f, -4.f, 0.60f, 2.1f),
        glm::vec4( 5.f, 2.f, 0.45f, 4.0f),
        glm::vec4(-4.f, -5.f, 0.35f, 0.9f),
        glm::vec4( 6.f, -3.f, 0.25f, 3.3f),
        glm::vec4(-7.f, 2.f, 0.20f, 5.2f),
        glm::vec4( 2.f, 8.f, 0.15f, 2.7f),

    };
    std:: vector<unsigned char> pixels(size * size * 4);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            glm::vec2 uv ( (x + 0.5f) / size, (y + 0.5f) / size);
            // Slope of sum of waves
            glm:: vec2 slope (0.f);
            for (const glm::vec4 &w : waves) {
                glm::vec2 k(w.x, w.y) ;
                float phase = 2.f * float(M_PI) * glm::dot(k, uv) + w.w;
                slope += w.z * std::cos(phase) * 2.f * float (M_PI) * k;
            }
            // Normal from slope
            glm::vec3 n = glm::normalize(glm::vec3(-slope * strength, 1.f));
            writePixel(pixels, size, x, y, n, 1.f);
        }
    }
    // Repeat to tile across pond
    return upload(pixels, size, GL_REPEAT);
}

// Concrete seam effect on ground
GLuint NormalMap::createTileTexture(int size, float bevelWidth, float bevelHeight) {
    std::vector<unsigned char> pixels(size * size * 4);
    const float e = 1.f / float(size);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float u = (x + 0.5f) / size;
            float v = (y + 0.5f) / size;
            // Slope from neighboring heights
            float dx = (tileHeight(u + e, v, bevelWidth, bevelHeight) - tileHeight(u - e, v, bevelWidth, bevelHeight)) / (2.f * e);
            float dy = (tileHeight(u, v + e, bevelWidth, bevelHeight) - tileHeight(u, v - e, bevelWidth, bevelHeight)) / (2.f * e);
            // Normal from slope
            glm::vec3 n = glm::normalize(glm::vec3(-dx, -dy, 1.f));
            writePixel(pixels, size, x, y, n, 1.f);
        }
    }
    // Repeat so it tiles go across the ground
    return upload(pixels, size, GL_REPEAT);
}