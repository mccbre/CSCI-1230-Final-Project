#include "particlesystem.h"
#include "../utils/shaderloader.h"
#include <cmath>
constexpr float FIREWORK_SCALE = 5.f;
constexpr float PARTICLE_SIZE_SCALE = 3.f;
constexpr float EXPLOSION_SCALE = 2.f;

void ParticleSystem::initialize(int maxParticles) {
    m_maxParticles = maxParticles;
    m_particles.assign(maxParticles, Particle());

    m_shader = ShaderLoader::createShaderProgram(":/resources/shaders/particle.vert", ":/resources/shaders/particle.frag");

    //each particle's shape
    //allways facing the camera
    std::vector<GLfloat> part_shape = {
        -0.5f, -0.5f,
        0.5f, -0.5f,
        0.5f, 0.5f,
        -0.5f, -0.5f,
        0.5f, 0.5f,
        -0.5f, 0.5f
    };

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    // location 0: particle corner, same for every particle
    glGenBuffers(1, &m_particleVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_particleVBO);
    glBufferData(GL_ARRAY_BUFFER, part_shape.size() * sizeof(GLfloat), part_shape.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), reinterpret_cast<void*>(0));

    // locations 1 and 2 = postion and color
    glGenBuffers(1, &m_instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVBO);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), reinterpret_cast<void*>(4 * sizeof(GLfloat)));

    // move to the next particle once per part_shape
    glVertexAttribDivisor(1, 1);
    glVertexAttribDivisor(2, 1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void ParticleSystem::update(float deltaTime) {
    // slows velocity a little each frame
    float dragFactor = std::exp(-m_drag * deltaTime);

    m_instanceData.clear();
    m_liveCount = 0; //counting particles up to limit

    for (Particle &p : m_particles) {
        if (p.life <= 0.f) continue;

        p.life -= deltaTime;
        if (p.life <= 0.f) continue; // just died

        p.velocity += m_gravity * FIREWORK_SCALE * deltaTime;
        p.velocity *= dragFactor;
        p.position += p.velocity * deltaTime;

        // fades to 0 as life runs out
        float fade = p.life / p.maxLife;

        // pieces with a trail drop sparks behind them (rate is per second)
        if (p.trailRate > 0.f) {
            float n = p.trailRate * deltaTime;
            int spawnCount = (int)n;
            if (randomFloat(0.f, 1.f) < n - spawnCount) spawnCount++;
            for (int k = 0; k < spawnCount; k++) {
                m_trailSpawns.push_back({p.position, p.velocity * 0.1f, p.color * fade});
            }
        }

        // per-particle data for the GPU: position, size, color
        m_instanceData.push_back(p.position.x);
        m_instanceData.push_back(p.position.y);
        m_instanceData.push_back(p.position.z);
        m_instanceData.push_back(p.size * FIREWORK_SCALE * PARTICLE_SIZE_SCALE);
        m_instanceData.push_back(p.color.r * fade);
        m_instanceData.push_back(p.color.g * fade);
        m_instanceData.push_back(p.color.b * fade);
        m_instanceData.push_back(p.color.a * fade);

        m_liveCount++;
    }

    for (const TrailSpawn &t : m_trailSpawns) {
        Particle &s = spawnParticle();
        s.position = t.position;
        s.velocity = t.velocity + randomDirection() * 0.2f * FIREWORK_SCALE;
        s.color = t.color;
        s.size = 0.04f;
        s.maxLife = randomFloat(0.3f, 0.6f);
        s.life = s.maxLife;
    }
    m_trailSpawns.clear();

    updateLaunchers(deltaTime);
    updateBurstLights(deltaTime);
    updateRockets(deltaTime);
}


//spawning particles
ParticleSystem::Particle &ParticleSystem::spawnParticle() {
    // look for a dead particle, starting where we left off
    for (int i = 0; i < m_maxParticles; i++) {
        int idx = (m_nextSlot + i) % m_maxParticles; //once we reach the end loop back around and look for an available particle
        //search algorithm is really poor but can't be bothered to optimize it
        if (m_particles[idx].life <= 0.f) {
            m_nextSlot = (idx + 1) % m_maxParticles;
            m_particles[idx] = Particle();
            return m_particles[idx];
        }
    }
    // all alive, so reuse the next one
    Particle &p = m_particles[m_nextSlot];
    m_nextSlot = (m_nextSlot + 1) % m_maxParticles;
    p = Particle();
    return p;
}

void ParticleSystem::spewForth(const glm::vec3 &center, int count, const glm::vec4 &color, float speed, float life) {
    for (int i = 0; i < count; i++) {
        Particle &p = spawnParticle();
        p.position = center;
        // p.velocity = randomDirection() * speed * randomFloat(0.6f, 1.f);
        glm::vec3 dir = randomDirection();
        dir.z *= 0.2f;
        p.velocity = dir * speed * randomFloat(0.6f, 1.f);
        p.color = color;
        p.size = 0.08f;
        p.maxLife = life * randomFloat(0.7f, 1.f);
        p.life = p.maxLife;
    }
}

float ParticleSystem::randomFloat(float min, float max) {
    std::uniform_real_distribution<float> dist(min, max);
    return dist(m_rng);
}

glm::vec3 ParticleSystem::randomDirection() {
    // random point on a unit sphere
    float z = randomFloat(-1.f, 1.f);
    float theta = randomFloat(0.f, 2.f * 3.14159265f);
    float r = std::sqrt(1.f - z * z);
    return glm::vec3(r * std::cos(theta), r * std::sin(theta), z);
}
void ParticleSystem::draw(const Camera &camera, GLuint sceneDepth, const ParticleFog &fog ) {
    draw(camera.getViewMatrix(), camera.getProjectionMatrix(), sceneDepth, fog);
}

void ParticleSystem::draw(const glm::mat4 &view, const glm::mat4 &proj,GLuint sceneDepth, const ParticleFog &fog) {
    if (m_liveCount == 0) return;

    (void)sceneDepth;

    glUseProgram(m_shader);
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "view"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(m_shader, "proj"), 1, GL_FALSE, &proj[0][0]);

    // epcot: this runs in the composite pass, which has no depth buffer of its own,
    // so the shader compares against the scene's depth texture by hand
    // GLint viewport[4];
    // glGetIntegerv(GL_VIEWPORT, viewport);
    // glUniform4f(glGetUniformLocation(m_shader, "viewportRect"), viewport[0], viewport[1], viewport[2], viewport[3]);
    // glActiveTexture(GL_TEXTURE1);
    // glBindTexture(GL_TEXTURE_2D, sceneDepth);
    // glUniform1i(glGetUniformLocation(m_shader, "sceneDepth"), 1);
    // glActiveTexture(GL_TEXTURE0);

    glUniform1i(glGetUniformLocation(m_shader, "fogEnabled"), fog.enabled);
    glUniform1i(glGetUniformLocation(m_shader, "fogMode"), fog.mode);
    glUniform1f(glGetUniformLocation(m_shader, "fogStart"), fog.start);
    glUniform1f(glGetUniformLocation(m_shader, "fogEnd"), fog.end);
    glUniform1f(glGetUniformLocation(m_shader, "fogDensity"), fog.density);

    // send this frame's particle data to the GPU
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, m_instanceData.size() * sizeof(GLfloat), m_instanceData.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Depth testing
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_FALSE);
    // glDisable(GL_BLEND);
    // add colors on top of the scene;
    //causes particles to brighten the screen making them glowy
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(
        GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
        GL_ZERO, GL_ONE
        );


    glDisable(GL_CULL_FACE);

    glBindVertexArray(m_vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, m_liveCount);
    glBindVertexArray(0);

    // put state back for the rest of the scene
    // Restore OpenGL state
    glDisable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE, GL_ZERO);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    glEnable(GL_CULL_FACE);

    glUseProgram(0);
}

void ParticleSystem::cleanup() {
    glDeleteBuffers(1, &m_particleVBO);
    glDeleteBuffers(1, &m_instanceVBO);
    glDeleteVertexArrays(1, &m_vao);
    glDeleteProgram(m_shader);
}

void ParticleSystem::launchFirework(const glm::vec3 &base) {
    launchFirework(base, randomColor(), 300, 4.f, 1.6f, 5.f);
}

void ParticleSystem::launchFirework(const glm::vec3 &base, const glm::vec4 &color, int count, float speed, float life, float spread, bool trails) {
    Rocket r;
    r.position = base;
    if (spread > 0.f) r.position += glm::vec3(randomFloat(-spread, spread), 0.f, randomFloat(-spread, spread)) * FIREWORK_SCALE;
    r.velocity = glm::vec3(randomFloat(-0.5f, 0.5f), randomFloat(7.f, 9.f), randomFloat(-0.5f, 0.5f)) * FIREWORK_SCALE;
    r.color = color;
    r.fuse = randomFloat(0.8f, 1.1f);
    r.count = count;
    r.speed = r.speed = speed * FIREWORK_SCALE * EXPLOSION_SCALE;
    r.life = life;
    r.trails = trails;
    m_rockets.push_back(r);
}

void ParticleSystem::updateRockets(float deltaTime) {
    for (int i = (int)m_rockets.size() - 1; i >= 0; i--) {
        Rocket &r = m_rockets[i];
        r.fuse -= deltaTime;

        if (r.fuse <= 0.f) {
            if (r.trails) spewTrails(r.position, r.count, r.color, r.speed, r.life);
            else spewForth(r.position, r.count, r.color, r.speed, r.life);

            // hand off from the rocket's light to a burst light
            BurstLight light;
            light.position = r.position;
            light.velocity = glm::vec3(0.f);
            light.color = glm::vec3(r.color);
            m_burstLights.push_back(light);
            m_rockets.erase(m_rockets.begin() + i);
            continue;
        }

        // rockets get gravity but no drag
        r.velocity += m_gravity * FIREWORK_SCALE * deltaTime;
        r.position += r.velocity * deltaTime;

        // short-lived sparks behind the rocket
        for (int j = 0; j < 2; j++) {
            Particle &p = spawnParticle();
            p.position = r.position;
            p.velocity = randomDirection() * 0.3f * FIREWORK_SCALE;
            p.color = glm::vec4(1.f, 0.7f, 0.4f, 1.f);
            p.size = 0.05f;
            p.maxLife = randomFloat(0.2f, 0.4f);
            p.life = p.maxLife;
        }

        // draw the rocket head as one bright particle
        m_instanceData.push_back(r.position.x);
        m_instanceData.push_back(r.position.y);
        m_instanceData.push_back(r.position.z);
        m_instanceData.push_back(0.12f * FIREWORK_SCALE);
        m_instanceData.push_back(1.f);
        m_instanceData.push_back(0.9f);
        m_instanceData.push_back(0.7f);
        m_instanceData.push_back(1.f);
        m_liveCount++;
    }
}

glm::vec4 ParticleSystem::randomColor() {
    std::vector<glm::vec4> colors = {
        glm::vec4(1.f, 0.25f, 0.2f, 1.f), // red
        glm::vec4(0.3f, 1.f, 0.3f, 1.f), // green
        glm::vec4(0.3f, 0.5f, 1.f, 1.f), // blue
        glm::vec4(1.f, 0.8f, 0.2f, 1.f), // gold
        glm::vec4(0.8f, 0.3f, 1.f, 1.f), // purple
        glm::vec4(1.f, 1.f, 1.f, 1.f) // white
    };
    int i = (int)randomFloat(0.f, (float)colors.size() - 0.001f);
    return colors[i];
}

void ParticleSystem::updateBurstLights(float deltaTime) {
    float dragFactor = std::exp(-m_drag * deltaTime);

    for (int i = (int)m_burstLights.size() - 1; i >= 0; i--) {
        BurstLight &light = m_burstLights[i];
        light.age += deltaTime;

        if (light.age >= light.duration) {
            m_burstLights.erase(m_burstLights.begin() + i);
            continue;
        }

        // moves like a spark that started at rest = the middle of the burst
        light.velocity += m_gravity * FIREWORK_SCALE * deltaTime;
        light.velocity *= dragFactor;
        light.position += light.velocity * deltaTime;
    }
}

std::vector<SceneLightData> ParticleSystem::getLights() const {
    std::vector<SceneLightData> lights;

    // short range so only nearby surfaces light up
    glm::vec3 falloff = glm::vec3(1.f, 0.02f, 0.002f);

    // newest bursts first
    for (int i = (int)m_burstLights.size() - 1; i >= 0; i--) {
        if ((int)lights.size() >= m_maxLights) return lights;
        const BurstLight &b = m_burstLights[i];

        // bright flash, then fades out fast
        float t = 1.f - b.age / b.duration;
        float brightness = 3.f * t * t;

        SceneLightData light{};
        light.type = LightType::LIGHT_POINT;
        light.color = glm::vec4(b.color * brightness, 1.f);
        light.function = falloff;
        light.pos = glm::vec4(b.position, 1.f);
        lights.push_back(light);
    }

    // dim orange light riding on each rocket
    for (const Rocket &r : m_rockets) {
        if ((int)lights.size() >= m_maxLights) return lights;

        SceneLightData light{};
        light.type = LightType::LIGHT_POINT;
        light.color = glm::vec4(1.f, 0.6f, 0.3f, 1.f);
        light.function = falloff;
        light.pos = glm::vec4(r.position, 1.f);
        lights.push_back(light);
    }

    return lights;
}

void ParticleSystem::addLauncher(const glm::vec3 &position, const SceneFireworkData &data) {
    Launcher l;
    l.position = position;
    l.data = data;
    l.timer = data.interval; // first launch happens right away
    m_launchers.push_back(l);
}

void ParticleSystem::updateLaunchers(float deltaTime) {
    for (Launcher &l : m_launchers) {
        l.timer += deltaTime;
        if (l.timer < l.data.interval) continue;
        l.timer -= l.data.interval;

        glm::vec4 color = l.data.randomColor ? randomColor() : l.data.color;
        launchFirework(l.position, color, l.data.count, l.data.speed, l.data.life, 0.f, l.data.trails);
    }
}

void ParticleSystem::clear() {
    for (Particle &p : m_particles) p.life = 0.f;
    m_rockets.clear();
    m_burstLights.clear();
    m_launchers.clear();
    m_instanceData.clear();
    m_liveCount = 0;
}

void ParticleSystem::launchBigFirework(const glm::vec3 &base) {
    launchFirework(base, randomColor(), 50, 7.f, 2.2f, 5.f, true);
}

void ParticleSystem::spewTrails(const glm::vec3 &center, int count, const glm::vec4 &color, float speed, float life) {
    for (int i = 0; i < count; i++) {
        Particle &p = spawnParticle();
        p.position = center;
        glm::vec3 dir = randomDirection();
        dir.z *= 0.2f;

        p.velocity = dir * speed * randomFloat(0.8f, 1.f);
        // p.velocity = randomDirection() * speed * randomFloat(0.8f, 1.f);
        p.color = color;
        p.size = 0.12f;
        p.maxLife = life * randomFloat(0.8f, 1.f);
        p.life = p.maxLife;
        p.trailRate = 120.f;
    }
}
