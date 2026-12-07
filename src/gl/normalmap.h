#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>

namespace NormalMap {
GLuint createDetailTexture(int size = 512, float grooveWidth = 0.015f, float grooveDegrees = 40.f, float boltRadius = 0.04f, float ridgeWidth = 0.016f);
GLuint createRippleTexture(int size = 256, float strength = 0.01f);
GLuint createTileTexture(int size = 1024, float bevelWidth = 0.08f / 12.f, float bevelHeight = 0.015f / 12.f);
}