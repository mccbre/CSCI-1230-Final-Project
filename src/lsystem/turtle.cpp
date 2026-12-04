#include "turtle.h"

#include <cmath>

// Helpers
namespace {
// Turtle pose
struct TurtleState {
    glm::vec3 position = glm::vec3(0.f);
    // Heading
    glm::vec3 H = glm::vec3(0.f, 1.f, 0.f);
    // Left
    glm::vec3 L = glm::vec3(-1.f, 0.f, 0.f);
    // Up
    glm::vec3 U = glm::vec3(0.f, 0.f, 1.f);
    float radius = 0.f;
    int colorIndex = 0;
};

// Yaw about U
// + and -
void rotateU(TurtleState &s, float a) {
    glm::vec3 H = s.H * std::cos(a) - s.L * std::sin(a);
    glm::vec3 L = s.H * std::sin(a) + s.L * std::cos(a);
    s.H = H;
    s.L = L;
}

// Pitch about L
// & and ^
void rotateL(TurtleState &s, float a) {
    glm::vec3 H = s.H * std::cos(a) + s.U * std::sin(a);
    glm::vec3 U = -s.H * std::sin(a) + s.U * std::cos(a);
    s.H = H;
    s.U = U;
}

// Roll about H
// \ and /
void rotateH(TurtleState &s, float a) {
    glm::vec3 L = s.L * std::cos(a) + s.U * std::sin(a);
    glm::vec3 U = -s.L * std::sin(a) + s.U * std::cos(a);
    s.L = L;
    s.U = U;
}

// Used to save branch as finished cylinder
void finishBranch(TurtleResult &result, bool &drawing, const glm::vec3 &start,
                  const glm::vec3 &end, float radius, int colorIndex) {
    if (drawing) result.branches.push_back({start, end, radius, colorIndex});
    drawing = false;
}

// Ends current straight branch if symbol moves, turns, thins, push, pop
bool endsBranch(char c) {
    return std::string("f+-&^\\/|[]!_~#").find(c) != std::string::npos;
}
}

// Interprets string of symbols
// Returns branch segments, leaves, apex
TurtleResult interpretTurtle(const std::string &symbols, const TurtleSettings &settings) {
    TurtleResult result;
    TurtleState s;
    s.radius = settings.radius;
    // Saves copies of turtle pose
    std::vector<TurtleState> stack;
    // Convert to radians
    const float angle = settings.angleDegrees * float(M_PI) / 180.f;
    const float bend = settings.bendDegrees * float(M_PI) / 180.f;
    const float droop = settings.droopDegrees * float(M_PI) / 180.f;
    // Consecutive Fs (same cylinder)
    bool drawing = false;
    glm::vec3 branchStart(0.f);
    float branchRadius = 0.f;
    int branchColor = 0;
    // Iterate through symbols
    for (char c : symbols) {
        // Finish branch of consecutive Fs before no longer straight, uniform
        if (endsBranch(c)) {
            finishBranch(result, drawing, branchStart, s.position, branchRadius, branchColor);
        }
        switch (c) {
        // Move forward drawing
        case 'F':
            if (!drawing) {
                drawing = true;
                branchStart = s.position;
                branchRadius = s.radius;
                branchColor = s.colorIndex;
            }
            s.position += s.H * settings.step;
            break;
        // Move forward no drawing
        case 'f':
            s.position += s.H * settings.step;
            break;
        // Yaw left/right
        case '+':
            rotateU(s, angle);
            break;
        case '-':
            rotateU(s, -angle);
            break;
        // Pitch up/down
        case '&':
            rotateL(s, angle);
            break;
        case '^':
            rotateL(s, -angle);
            break;
        // Roll
        case '\\':
            rotateH(s, angle);
            break;
        case '/':
            rotateH(s, -angle);
            break;
        // Turn around
        case '|':
            rotateU(s, float(M_PI));
            break;
        // Start side branch
        case '[':
            stack.push_back(s);
            break;
        // Back to parent branch
        case ']':
            if (!stack.empty()) {
                s = stack.back();
                stack.pop_back();
            }
            break;
        // Thin branch
        case '!':
            s.radius *= settings.radiusScale;
            break;
        // New color
        case '\'':
            s.colorIndex++;
            break;
        // Leaf
        case 'L':
            result.leaves.push_back({s.position, s.H, s.L, s.U, s.colorIndex});
            break;
        // Growing tip (flower, fruit)
        case 'A':
            result.apices.push_back({s.position});
            break;
        // Small pitch
        case '_':
            rotateL(s, bend);
            break;
        // Droop pitch
        case '~':
            rotateL(s, droop);
            break;
        // More thin branch (palm frond stem)
        case '#':
            s.radius *= settings.twigScale;
            break;
        default:
            break;
        }
    }
    // Finish branch
    finishBranch(result, drawing, branchStart, s.position, branchRadius, branchColor);
    return result;
}