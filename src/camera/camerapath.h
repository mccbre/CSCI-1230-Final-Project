#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <array>
#include <vector>
#include <string>

class CameraPath {
public:
    enum class Mode { Cubic, Quintic };
    void setKeyframes(const std:: vector<glm::vec3> &positions,
                      const std:: vector<glm::quat> &orientations,
                      const std:: vector<float> &durations, Mode mode);
    static glm::quat lookRotation(const glm::vec3 &look);
    static bool loadFile(const std::string &pathFile, std::vector<glm::vec3> &offsets,
                         std::vector<float> &seconds, float &speed, Mode &mode);
    void start();
    void stop() { m_playing = false; }
    bool isPlaying() const { return m_playing; }
    void update(float deltaTime);
    glm::vec3 position() const;
    glm::quat orientation() const;
    float loopDuration() const { return m_totalTime; }
private:
    using Controls = std::array<glm::vec3, 6>;
    using RotationControls = std::array<glm::quat, 6>;
    void buildOrientations(const std::vector<glm::quat> &Q, const std::vector<float> &D, Mode mode);
    void segmentAt(int &i, float &u) const;
    std::vector<Controls> m_segments;
    std::vector<RotationControls> m_rotationSegments;
    std::vector<float> m_keyTimes;
    int m_degree = 5;
    float m_totalTime = 0.f;
    float m_time = 0.f;
    bool m_playing = false;
};
