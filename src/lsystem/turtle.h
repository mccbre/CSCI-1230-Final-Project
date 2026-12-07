#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

struct TurtleSettings {
    float step = 1.f;
    float angleDegrees = 22.5f;
    float radius = .12f;
    float radiusScale = 0.7f;
    float leafSize = 0.45f;
    float leafPitchDegrees = 45.f;
    float twigScale = 0.3f;
    float bendDegrees = 2.f;
    float droopDegrees = 10.f;
};

struct TurtleBranch {
    glm::vec3 start;
    glm::vec3 end;
    float radius;
    int colorIndex;
};

struct TurtleLeaf {
    glm::vec3 position;
    glm::vec3 heading, left, up;
    int colorIndex;
};

struct TurtleResult {
    std::vector<TurtleBranch> branches;
    std::vector<TurtleLeaf> leaves;
    std::vector<glm::vec3> apices;
};

TurtleResult interpretTurtle(const std::string &symbols, const TurtleSettings &settings);
