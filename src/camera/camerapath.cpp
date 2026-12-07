#include "camerapath.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <fstream>

// Helpers
namespace {
// Linear interpolation
// u = 0 -> x
// u = 1 -> y
// in between -> blend
glm::vec3 interpolate(const glm::vec3 &x, const glm::vec3 &y, float u) {
    return x + u * (y - x);
}

// De Casteljau evaluation of Bézier curve at u
// Takes linear interpolations between neighboring points until left with
// single point
glm::vec3 deCasteljau(std::array<glm::vec3, 6> points, int count, float u) {
    // For each level
    // Replace with interpolations between neighbors
    // List shrinks one point per level
    for (int level = count - 1; level > 0; level--) {
        for (int i = 0; i < level; i++) {
            points[i] = interpolate(points[i], points[i + 1], u);
        }
    }
    // One point left at u
    return points[0];
}

// Calculates difference between rotations
glm::quat rotationDiff(const glm::quat &a, const glm::quat &b) {
    glm::quat d = a * glm::inverse(b);
    // Make sure w is positive for shortest path
    if (d.w < 0.f) d = -d;
    return d;
}

// Add rotation difference d to base rotation a
glm::quat rotationSum(const glm::quat &a, const glm::quat &d) {
    return glm::normalize(d * a);
}

// Scales rotation angle d by m
glm::quat rotationTimes (const glm::quat &d, float m) {
    glm::vec3 v(d.x, d.y, d.z);
    float s = glm::length(v);
    // Small angle
    if (s < 1e-7f) return glm::quat(1.f, 0.f, 0.f, 0.f);
    // Half angle
    // Scale rotation
    float t = std::atan2(s, d.w);
    glm::vec3 xyz = (v / s) * std::sin(m * t);
    return glm::quat(std::cos(m * t), xyz.x, xyz.y, xyz.z);
}

// Spherical linear interpolation between rotations x and y at u
glm::quat rotationInterpolate(const glm::quat &x, const glm::quat &y, float u) {
    return rotationSum(x, rotationTimes(rotationDiff(y, x), u));
}

// de Casteljau for interpolating rotations
// works on quaternions
glm::quat rotationDeCasteljau(std::array<glm::quat, 6> points, int count, float u) {
    for (int level = count - 1; level > 0; level--) {
        for (int i = 0; i < level; i++) {
            points[i] = rotationInterpolate(points[i], points[i + 1], u);
        }
    }
    return points[0];
}
}

// Makes rotation quaternion in look direction
glm::quat CameraPath::lookRotation(const glm::vec3 &look) {
    // Camera face -Z
    // Back is +Z
    glm::vec3 back = -glm::normalize(look);
    glm::vec3 up(0.f, 1.f, 0.f);
    // Avoid collinear up vector when straight up/down
    if (std::abs(back.y) > 0.995f) up = glm::vec3(0.f, 0.f, -1.f);
    // Camera axes
    glm::vec3 right = glm::normalize(glm::cross(up, back));
    glm::vec3 trueUp = glm::cross(back, right);
    // x, y, z in world space
    return glm::normalize(glm::quat_cast(glm::mat3(right, trueUp, back)));
}

// Loads data from pathfile
bool CameraPath::loadFile(const std::string &pathFile, std::vector<glm::vec3> &offsets,
                          std::vector<float> &seconds, float &speed, Mode &mode) {
    std::ifstream file(pathFile);
    if (!file.is_open()) {
        std::cout << "Camera path: looked for " << pathFile << " (not found)" << std::endl;
        return false;
    }
    // Read file
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string contents = buffer.str();
    // remove '\r'
    contents.erase(std::remove(contents.begin(), contents.end(), '\r'), contents.end());
    std::istringstream lines(contents);
    std::vector<glm::vec3> loadedOffsets;
    std::vector<float> loadedSeconds;
    float loadedSpeed = speed;
    CameraPath::Mode loadedMode = mode;
    std::string line;
    int lineNumber = 0;
    // Read each line
    while (std::getline(lines, line)) {
        lineNumber++;
        std::istringstream in(line);
        std::string first;
        // Skip empty lines and comments
        if(!(in >> first) || first[0] == '#') continue;
        // Speed
        if (first == "speed") {
            if (!(in >> loadedSpeed) || loadedSpeed <= 0.f) {
                std::cerr << "Camera path: " << pathFile << " line " << lineNumber
                          << ": speed needs a positive number" << std::endl;
                return false;
            }
            continue;
        }
        // Spline (cubic or quintic)
        if (first == "spline") {
            std::string type;
            in >> type;
            if (type == "quintic") loadedMode = CameraPath::Mode::Quintic;
            else if (type == "cubic") loadedMode = CameraPath::Mode::Cubic;
            else {
                std::cerr << "Camera path: " << pathFile << " line " << lineNumber
                          << ": spline must be cubic or quintic" << std::endl;
                return false;
            }
            continue;
        }
        // Keyframe offset (x y z)
        // (optional - duration)
        std::istringstream point(line);
        float x = 0.f;
        float y = 0.f;
        float z = 0.f;
        if (point >> x >> y >> z) {
            float t = -1.f;
            if (!(point >> t)) t = -1.f;
            loadedOffsets.push_back(glm::vec3(x, y, z));
            loadedSeconds.push_back(t);
        } else {
            std::cerr << "Camera path: " << pathFile << " line " << lineNumber
                      << ": expected x y z [seconds], got \"" << line << "\"" << std::endl;
            return false;
        }
    }
    // At least 3 keyframes required for closed loop
    if (loadedOffsets.size() < 3) {
        std::cerr << "Camera path: " << pathFile << " needs at least 3 keyframes" << std::endl;
        return false;
    }
    // Save loaded values
    offsets = loadedOffsets;
    seconds = loadedSeconds;
    speed = loadedSpeed;
    mode = loadedMode;
    return true;
}

// Makes cubic/quintic Bézier segments for closed keyframe loop
void CameraPath::setKeyframes(const std::vector<glm::vec3> &K,
                              const std::vector<glm::quat> &orientations,
                              const std::vector<float> &durations, Mode mode) {
    // Clear old path data
    m_segments.clear();
    m_rotationSegments.clear();
    m_keyTimes.clear();
    m_totalTime = 0.f;
    m_time = 0.f;
    const int n = int(K.size());
    if (n < 3 || int(durations.size()) != n || int(orientations.size()) != n) return;
    m_degree = (mode == Mode::Quintic) ? 5 : 3;
    // Clamp durations
    // Sum keyframe timestamps
    std::vector<float> D(n);
    for (int i = 0; i < n; i++) D[i] = std::max(durations[i], 1e-3f);
    m_keyTimes.resize(n + 1);
    m_keyTimes [0] = 0.f;
    for (int i = 0; i < n; i++) m_keyTimes[i + 1] = m_keyTimes[i] + D[i];
    m_totalTime = m_keyTimes[n];
    buildOrientations(orientations, D, mode);
    // Estimate velocity for each keyframe
    // Average of next and prev velocity
    std::vector<glm::vec3> V(n);
    for (int i = 0; i < n; i++) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        V[i] = 0.5f * ((K[i] - K[prev]) / D[prev] + (K[next] - K[i]) / D[i]);
    }
    // Build Bézier control points
    std::vector<Controls> cubic(n);
    for (int i = 0; i < n; i++) {
        int next = (i + 1) % n;
        cubic[i][0] = K[i];
        cubic[i][1] = K[i] + V[i] * (D[i] / 3.f);
        cubic[i][2] = K[next] - V[next] * (D[i] / 3.f);
        cubic[i][3] = K[next];
    }
    if (mode == Mode::Cubic) {
        m_segments = cubic;
        return;
    }
    // Estimate acceleration for each keyframe using cubic second derivative
    // Average of end of prev and starting segment
    std::vector<glm::vec3> A(n);
    for (int i = 0; i < n; i++) {
        int prev = (i - 1 + n) % n;
        glm::vec3 incoming = 6.f * (cubic[prev][3] - 2.f * cubic[prev][2] + cubic[prev][1]) / (D[prev] * D[prev]);
        glm::vec3 outgoing = 6.f * (cubic[i][2] - 2.f * cubic[i][1] + cubic[i][0]) / (D[i] * D[i]) ;
        A[i] = 0.5f * (incoming + outgoing);
    }
    // Build quintic Bézier control points
    m_segments.resize(n);
    for (int i = 0; i < n; i++) {
        int next = (i + 1) % n;
        glm::vec3 v0 = V[i] * D[i];
        glm::vec3 v1 = V[next] * D[i];
        glm::vec3 a0 = A[i] * D[i] * D[i];
        glm::vec3 a1 = A[next] * D[i] * D[i];
        Controls &c = m_segments[i];
        c[0] = K[i];
        c[5] = K[next];
        c[1] = c[0] + v0 / 5.f;
        c[4] = c[5] - v1 / 5.f;
        c[2] = 2.f * c[1] - c[0] + a0 / 20.f;
        c[3] = 2.f * c[4] - c[5] + a1 / 20.f;
    }
}

// Build cubic/quintic quaternion Bézier control points for orientations
void CameraPath::buildOrientations(const std::vector<glm::quat> &Q, const std::vector<float> &D, Mode mode) {
    const int n = int(Q.size());
    m_rotationSegments.assign(n, RotationControls{});
    // Ratio current segment duration to previous duration
    std::vector<float> PR(n) ;
    for (int i = 0; i < n; i++) PR[i] = D[i] / D[(i - 1 + n) % n];
    // Inner control rotations
    std::vector<glm::quat> T(n), x(n), y(n);
    for (int i = 0; i < n; i++) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        // Turn incoming rate for D[i]s
        glm::quat R = rotationInterpolate(Q[prev], Q[i], 1.f + PR[i]);
        // Halfway between incoming and next -> average turn rate (tangent)
        T[i] = rotationInterpolate(R, Q[next], 0.5f);
        // Outgoing 1/3 along tangent
        x[i] = rotationInterpolate(Q[i], T[i], 1.f / 3.f);
    }
    for (int i = 0; i < n; i++) {
        int next = (i + 1) % n;
        // Incoming control Q[next]
        y[i] = rotationInterpolate(Q[next], x[next], -1.f / PR[next]);
    }
    // cubic control points
    if (mode == Mode::Cubic) {
        for (int i = 0; i < n; i++) {
            RotationControls &c = m_rotationSegments[i];
            c[0] = Q[i]; c[1] = x[i]; c[2] = y[i]; c[3] = Q[(i + 1) % n];
        }
        return;
    }
    // 2nd rotation differences for each cubic segment
    std::vector<glm::quat> A0(n), A1(n);
    for (int i = 0; i < n; i++) {
        int next = (i + 1) % n;
        A0[i] = rotationDiff(rotationDiff(y[i], x[i]), rotationDiff(x[i], Q[i]));
        A1[i] = rotationDiff(rotationDiff(x[i], y[i]), rotationDiff(y[i], Q[next]));
    }
    for (int i = 0; i < n; i++) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        // Average acceleration on sides of keyframe
        glm::quat a0 = rotationInterpolate(rotationTimes(A1[prev], PR[i] * PR[i]), A0[i], 0.5f);
        glm::quat a1 = rotationInterpolate(A1[i], rotationTimes(A0[next], 1.f / (PR[next] * PR[next])), 0.5f);
        // Convert to quintic control offset
        a0 = rotationTimes(a0, 6.f / 20.f);
        a1 = rotationTimes (a1, 6.f / 20.f);
        RotationControls &c = m_rotationSegments[i];
        // Endpoints
        c[0] = Q[i];
        c[5] = Q[next];
        // Turning rate and acceleration
        c[1] = rotationInterpolate(Q[i], T[i], 1.f / 5.f);
        c[4] = rotationInterpolate(Q[next], rotationInterpolate(Q[next], T[next], 1.f / 5.f), -1.f / PR[next]);
        c[2] = rotationSum(c[1], rotationSum(rotationDiff(c[1], c[0]), a0));
        c[3] = rotationSum(c[4], rotationSum(rotationDiff(c[4], c[5]), a1));
    }
}

// Find segment for current time and current point in segment
void CameraPath::segmentAt(int &i, float &u) const {
    const int n = int(m_segments.size());
    i = 0;
    while (i + 1 < n && m_time >= m_keyTimes[i + 1]) i++;
    u = std::clamp((m_time - m_keyTimes[i]) / (m_keyTimes[i + 1] - m_keyTimes[i]), 0.f, 1.f);
}

// If path exists, allows it to play/loop
void CameraPath::start() {
    if (m_totalTime > 0.f) m_playing = true;
}

// Advances time and loops
void CameraPath::update(float deltaTime) {
    if (!m_playing || m_totalTime <= 0.f) return;
    m_time = std::fmod(m_time + deltaTime, m_totalTime);
}

// Current camera position
glm::vec3 CameraPath::position() const {
    if (m_segments.empty()) return glm::vec3(0.f);
    int i = 0;
    float u = 0.f;
    segmentAt(i, u);
    return deCasteljau(m_segments[i], m_degree + 1, u);
}

// Current camera rotation
glm::quat CameraPath::orientation() const {
    if (m_rotationSegments.empty()) return glm::quat(1.f, 0.f, 0.f, 0.f);
    int i = 0;
    float u = 0.f;
    segmentAt(i, u);
    return rotationDeCasteljau(m_rotationSegments[i], m_degree + 1, u);
}