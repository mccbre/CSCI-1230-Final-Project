#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>

#include <vector>
#include <glm/glm.hpp>
#include "../camera/camera.h"
#include "../utils/scenedata.h"
#include <random>

// ParticleSystem: simulates particles on the CPU and draws them all with one
// instanced draw call as camera-facing glowing quads.
class ParticleSystem
{
public:
    void initialize(int maxParticles);

    void update(float deltaTime);

    // fog settings so far-away sparks fade like the rest of the scene (epcot)
    struct ParticleFog {
        bool enabled = false;
        int mode = 0; // 0 linear, 1 exponential, 2 exponential squared
        float start = 2.f;
        float end = 10.f;
        float density = 0.25f;
    };

    // epcot: drawn after the fog pass; sceneDepth (the scene FBO's depth texture) hides sparks behind objects
    void draw(const Camera &camera, GLuint sceneDepth, const ParticleFog &fog);
    // Planar reflection
    void draw(const glm::mat4 &view, const glm::mat4 &proj, GLuint sceneDepth, const ParticleFog &fog);
    void cleanup();

    //from creation life is borne anew!!!!
    void spewForth(const glm::vec3 &center, int count, const glm::vec4 &color, float speed, float life);

    // shoot a rocket up from near base; it bursts when its fuse runs out
    void launchFirework(const glm::vec3 &base);

    // same, with burst settings; spread = random offset around base
    void launchFirework(const glm::vec3 &base, const glm::vec4 &color, int count, float speed, float life, float spread, bool trails = false);

    // big firework: bursts into fewer, larger pieces that leave trails
    void launchBigFirework(const glm::vec3 &base);

    // launcher from the scene file, fires on its own timer
    void addLauncher(const glm::vec3 &position, const SceneFireworkData &data);

    // remove every particle, rocket, light and launcher
    void clear();

    // point lights that follow the rockets
    std::vector<SceneLightData> getLights() const;
private:
    struct Particle {
        glm::vec3 position = glm::vec3(0.f);
        glm::vec3 velocity = glm::vec3(0.f);
        glm::vec4 color = glm::vec4(1.f);
        float size = 0.1f;
        float life = 0.f;   // seconds left; <= 0 means dead :(
        float maxLife = 1.f;   // starting life, used for fading
        float trailRate = 0.f; // sparks per second left behind (0 = no trail)
    };

    // burst of pieces that each leave a trail
    void spewTrails(const glm::vec3 &center, int count, const glm::vec4 &color, float speed, float life);

    // trail sparks to spawn after the update loop
    struct TrailSpawn {
        glm::vec3 position;
        glm::vec3 velocity;
        glm::vec4 color;
    };
    std::vector<TrailSpawn> m_trailSpawns;

    glm::vec3 m_gravity = glm::vec3(0.f, -9.8f, 0.f);   // units per second squared
    float m_drag = 1.0f; // wind resistance

    // Pool management
    int m_nextSlot = 0;          // next free particles
    Particle &spawnParticle();   // returns particles

    //random
    std::mt19937 m_rng{12345};   // seeded runs for testing
    float randomFloat(float min, float max);
    glm::vec3 randomDirection(); // random unit vector, evenly spread over a sphere
    std::vector<Particle> m_particles;   // the pool
    int m_maxParticles = 0;

    // the classics can't live with them, can't live without em
    GLuint m_shader = 0;
    GLuint m_vao = 0;
    GLuint m_particleVBO = 0;   // one quad's corners, shared by every particle
    GLuint m_instanceVBO = 0;   // per-particle data, re-uploaded every frame
    std::vector<float> m_instanceData;   // CPU staging copy of the instance data
    int m_liveCount = 0;

    // fireworks
    struct Rocket {
        glm::vec3 position;
        glm::vec3 velocity;
        glm::vec4 color;
        float fuse; // seconds until it bursts
        int count = 300;
        float speed = 4.f;
        float life = 1.6f;
        bool trails = false;
    };
    std::vector<Rocket> m_rockets;
    void updateRockets(float deltaTime);
    glm::vec4 randomColor();

    // firework lights
    struct BurstLight {
        glm::vec3 position;
        glm::vec3 velocity; // starts at 0, then gets gravity + drag like a spark
        glm::vec3 color;
        float age = 0.f;
        float duration = 1.f;
    };
    std::vector<BurstLight> m_burstLights;
    void updateBurstLights(float deltaTime);
    // scene-file launchers
    struct Launcher {
        glm::vec3 position;
        SceneFireworkData data;
        float timer = 0.f;
    };
    std::vector<Launcher> m_launchers;
    void updateLaunchers(float deltaTime);

    int m_maxLights = 8;
};