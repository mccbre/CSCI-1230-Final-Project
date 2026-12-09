#include "mainwindow.h"
#include "realtime.h"
#include "settings.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QScreen>
#include <QThread>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace {

void processEventsFor(int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
}

// ============================================================================
// Record mode: renders the final demo frame by frame at a fixed time step, so
// the video is perfectly smooth however long each frame takes to render.
//
//   projects_realtime --record [path/to/repo] [scene relative to repo] [--preview]
//
// Scene default: proj6-spaceshipEarth/spaceship_earth_showcase.json
// Output:  student_outputs/video/frames/frame_00000.png ...
//          student_outputs/video/shots.txt   (timecode of every shot, for editing)
// Full: 1280x720 @ 30 fps.  --preview: 960x540 @ 30 fps (faster, for checking shots).
// Then:   ffmpeg -framerate 30 -i student_outputs/video/frames/frame_%05d.png \
//                -c:v libx264 -pix_fmt yuv420p -crf 18 student_outputs/video/demo.mp4
// ============================================================================

struct FireworkEvent { float at; glm::vec3 pos; bool big; };   // seconds into the shot

struct Shot {
    std::string label;
    float seconds;
    bool path = false;                // follow McCormick's camera path
    glm::vec3 pos{0.f}, target{0.f};  // fixed camera (when path == false)
    float orbitDeg = 0.f;             // slow orbit around target across the shot
    std::function<void(Settings &, float)> configure = [](Settings &, float) {};   // t in [0,1]
    std::vector<FireworkEvent> fireworks = {};
};

// Everything on: the look of the opening and closing shots. Every shot starts from this.
void showcaseSettings(Settings &s, const std::string &scene) {
    s = Settings{};
    s.sceneFilePath = scene;
    s.shapeParameter1 = 12;  s.shapeParameter2 = 12;
    s.nearPlane = 0.5f;      s.farPlane = 400.f;
    // Khadija
    s.shadowsEnabled = true; s.shadowMapResolution = 4096;
    s.softShadowMode = 2;    s.pcfRadius = 2;  s.lightSize = 0.02f;
    // Ya-Chi
    s.enablePostProcess = true;
    s.enableBloom = true;    s.bloomThreshold = 0.5f;  s.bloomIntensity = 0.9f;
    s.enableHDR = true;      s.exposure = 1.f;
    s.enableColorGrading = true;  s.gradingTime = 1.f;   // night
    // Bryce
    s.fogEnabled = true;     s.fogMode = 1;  s.fogDensity = 0.006f;  s.fogStart = 40.f;  s.fogEnd = 300.f;
    s.particlesEnabled = true;
    // McCormick
    s.normalMapping = true;  s.instancing = true;  s.lsystemTrees = true;
}

std::vector<Shot> demoShots() {
    // Scene facts: sphere radius 19 centred at (0,23,0); trees ring the plaza;
    // lagoon centred at z = 60. Moonlight travels along (-1,-1.2,-0.6).
    const glm::vec3 wide(0.f, 15.f, 82.f),    wideT(0.f, 17.f, 0.f);
    const glm::vec3 lamp(44.f, 16.f, 58.f),   lampT(18.f, 0.5f, 18.f);    // tree shadows on the plaza (+x,+z side)
    const glm::vec3 panel(9.f, 30.f, 42.f),   panelT(0.f, 25.f, 16.f);
    const glm::vec3 lake(0.f, 9.f, 104.f),    lakeT(0.f, 4.f, 55.f);
    const glm::vec3 low(0.f, 10.f, 72.f),     lowT(0.f, 34.f, -10.f);
    const glm::vec3 top(0.f, 44.f, -30.f), left(-28.f, 36.f, -18.f), right(28.f, 36.f, -18.f);

    return {
             {.label = "01 opening: camera path, everything on", .seconds = 12.f, .path = true},

             // ---- Khadija
             {.label = "02 depth buffer view, far plane 120 -> 400", .seconds = 6.f,
              .pos = wide, .target = wideT, .orbitDeg = 10.f,
              .configure = [](Settings &s, float t) { s.showDepth = true; s.farPlane = 120.f + 280.f * t; }},
             {.label = "03 shadows OFF -> ON (hard), tree shadows", .seconds = 6.f,
              .pos = lamp, .target = lampT, .orbitDeg = 8.f,
              .configure = [](Settings &s, float t) { s.shadowsEnabled = t >= 0.5f; s.softShadowMode = 0; }},
             {.label = "04 soft shadows: HARD -> PCF r2 -> PCSS", .seconds = 9.f,
              .pos = lamp, .target = lampT, .orbitDeg = 6.f,
              .configure = [](Settings &s, float t) { s.softShadowMode = t < 1.f / 3.f ? 0 : (t < 2.f / 3.f ? 1 : 2); }},
             {.label = "05 shadow map debug view", .seconds = 3.f,
              .pos = wide, .target = wideT,
              .configure = [](Settings &s, float) { s.showShadowMap = true; }},

             // ---- Ya-Chi
             {.label = "06 bloom OFF -> ON", .seconds = 7.f,
              .pos = low, .target = lowT, .orbitDeg = 6.f,
              .configure = [](Settings &s, float t) { s.enableBloom = t >= 0.5f; },
              .fireworks = {{0.3f, top, false}, {2.0f, left, false}, {3.6f, top, false}, {5.0f, right, false}}},
             {.label = "07 HDR exposure sweep", .seconds = 4.f,
              .pos = wide, .target = wideT, .orbitDeg = 6.f,
              .configure = [](Settings &s, float t) { s.exposure = 0.4f + 1.6f * std::sin(3.14159f * t); }},
             {.label = "08 color grading sweep (grading time 0 -> 1)", .seconds = 7.f,
              .pos = wide, .target = wideT, .orbitDeg = 12.f,
              .configure = [](Settings &s, float t) { s.gradingTime = t; }},

             // ---- Bryce
             {.label = "09 fireworks / particle systems", .seconds = 7.f,
              .pos = low, .target = lowT, .orbitDeg = 8.f,
              .fireworks = {{0.2f, top, true}, {1.5f, left, false}, {2.0f, right, false},
                            {3.5f, top, true}, {4.8f, left, true}, {5.2f, right, true}}},
             {.label = "10 fog: OFF -> linear -> exponential -> exp squared", .seconds = 8.f,
              .pos = wide, .target = wideT, .orbitDeg = 10.f,
              .configure = [](Settings &s, float t) {
                  s.fogEnabled = t >= 0.25f;
                  s.fogMode = t < 0.5f ? 0 : (t < 0.75f ? 1 : 2);
                  if (s.fogMode == 2) s.fogDensity = 0.009f;
              }},
             {.label = "11 lake: scrolling water texture + water normals", .seconds = 5.f,
              .pos = lake, .target = lakeT, .orbitDeg = 12.f},

             // ---- McCormick
             {.label = "12 normal mapping OFF -> ON", .seconds = 6.f,
              .pos = panel, .target = panelT, .orbitDeg = 10.f,
              .configure = [](Settings &s, float t) { s.normalMapping = t >= 0.5f; }},
             {.label = "13 L-system trees OFF -> ON", .seconds = 6.f,
              .pos = wide, .target = wideT, .orbitDeg = 8.f,
              .configure = [](Settings &s, float t) { s.lsystemTrees = t >= 0.5f; }},

             {.label = "14 closing: camera path, everything on", .seconds = 12.f, .path = true,
              .fireworks = {{1.f, top, true}, {5.f, left, true}, {5.5f, right, true}, {8.5f, top, true}}},
             };
}

int runRecord(const QString &repoRoot, const QString &sceneArg, bool preview) {
    const int width = preview ? 960 : 1280, height = preview ? 540 : 720, fps = 30;
    QDir root(repoRoot);
    const QString scenePath = root.absoluteFilePath(sceneArg);
    if (!QFileInfo::exists(scenePath)) {
        std::cerr << "Record: scene not found: " << scenePath.toStdString() << std::endl;
        return 1;
    }
    const QString videoDir = root.absoluteFilePath("student_outputs/video");
    const QString frameDir = videoDir + "/frames";
    QDir(frameDir).removeRecursively();   // no stale frames from an earlier run
    QDir().mkpath(frameDir);

    Realtime realtime;
    qreal dpr = QGuiApplication::primaryScreen()->devicePixelRatio();
    realtime.resize(qRound(width / dpr), qRound(height / dpr));
    realtime.show();
    QElapsedTimer timeout;
    timeout.start();
    while (!realtime.isValid() && timeout.elapsed() < 10000) processEventsFor(20);
    if (!realtime.isValid()) {
        std::cerr << "Record: OpenGL failed to initialize." << std::endl;
        return 1;
    }
    processEventsFor(200);
    realtime.setManualTime(true);   // time only moves when we call advance()

    const std::string scene = scenePath.toStdString();
    showcaseSettings(settings, scene);
    realtime.sceneChanged();
    realtime.settingsChanged();
    bool trees = settings.lsystemTrees;

    const std::vector<Shot> shots = demoShots();
    float total = 0.f;
    for (const Shot &s : shots) total += s.seconds;
    std::cout << "Record: " << shots.size() << " shots, " << total << " s, " << width << "x" << height
              << " @ " << fps << " fps -> " << int(total * fps) << " frames" << std::endl;

    std::ofstream log((videoDir + "/shots.txt").toStdString());
    const float dt = 1.f / fps;
    int frame = 0;
    QElapsedTimer wall;
    wall.start();

    for (const Shot &shot : shots) {
        const int frames = std::max(1, int(std::lround(shot.seconds * fps)));
        char tc[16];
        std::snprintf(tc, sizeof tc, "%02d:%05.2f", frame / fps / 60, std::fmod(float(frame) / fps, 60.f));
        log << tc << "  " << shot.label << "\n";
        std::cout << "  [" << tc << "] " << shot.label << std::endl;

        if (shot.path) realtime.startCameraPath();
        size_t nextEvent = 0;
        float prevNear = -1.f, prevFar = -1.f;

        for (int i = 0; i < frames; i++) {
            const float t = frames > 1 ? float(i) / float(frames - 1) : 0.f;
            showcaseSettings(settings, scene);
            shot.configure(settings, t);

            // Trees on/off needs a scene reload (it changes the object list)
            if (settings.lsystemTrees != trees) {
                trees = settings.lsystemTrees;
                realtime.sceneChanged();
                if (shot.path) realtime.startCameraPath();
            }
            // Near/far go to the camera through settingsChanged(); other settings are read every frame
            if (i == 0 || settings.nearPlane != prevNear || settings.farPlane != prevFar) {
                realtime.settingsChanged();
                prevNear = settings.nearPlane;
                prevFar = settings.farPlane;
            }
            while (nextEvent < shot.fireworks.size() && shot.fireworks[nextEvent].at <= i * dt) {
                realtime.launchFireworkAt(shot.fireworks[nextEvent].pos, shot.fireworks[nextEvent].big);
                nextEvent++;
            }
            if (!shot.path) {
                // Slow orbit about the y-axis through the target, centred on the given pose
                const float a = glm::radians(shot.orbitDeg * (t - 0.5f));
                const glm::vec3 off = shot.pos - shot.target;
                const glm::vec3 rotated(off.x * std::cos(a) + off.z * std::sin(a), off.y,
                                        -off.x * std::sin(a) + off.z * std::cos(a));
                const glm::vec3 pos = shot.target + rotated;
                realtime.setCameraPose(pos, shot.target - pos);
            }

            realtime.advance(dt);   // animation: time, particles, camera path

            char name[32];
            std::snprintf(name, sizeof name, "/frame_%05d.png", frame);
            realtime.saveViewportImage(frameDir.toStdString() + name);
            frame++;

            if (frame % fps == 0) {
                QCoreApplication::processEvents();
                double elapsed = wall.elapsed() / 1000.0;
                double eta = elapsed / frame * (int(total * fps) - frame);
                std::cout << "    frame " << frame << "  (" << int(elapsed) << " s elapsed, ~"
                          << int(eta / 60) << " min left)" << std::endl;
            }
        }
    }

    realtime.finish();
    std::cout << "\nRecord done: " << frame << " frames in " << frameDir.toStdString() << "\n"
              << "Shot timecodes: " << (videoDir + "/shots.txt").toStdString() << "\n\n"
              << "Make the video:\n  ffmpeg -framerate " << fps << " -i " << frameDir.toStdString()
              << "/frame_%05d.png -c:v libx264 -pix_fmt yuv420p -crf 18 "
              << (videoDir + "/demo.mp4").toStdString() << std::endl;
    return 0;
}

} // namespace

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    QCoreApplication::setApplicationName("Spaceship Earth at Night");
    QCoreApplication::setOrganizationName("CS 1230");
    QCoreApplication::setApplicationVersion(QT_VERSION_STR);

    QSurfaceFormat fmt;
    fmt.setVersion(4, 1);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(fmt);

    QStringList args = QCoreApplication::arguments();
    int recordIndex = int(args.indexOf("--record"));
    if (recordIndex >= 0) {
        // --record [repo] [scene] [--preview]   (positional args are optional)
        QStringList rest = args.mid(recordIndex + 1);
        bool preview = rest.removeAll("--preview") > 0;
        QString repoRoot = rest.size() > 0 ? rest[0] : QDir::currentPath();
        QString scene = rest.size() > 1 ? rest[1] : "proj6-spaceshipEarth/spaceship_earth_showcase.json";
        return runRecord(repoRoot, scene, preview);
    }

    MainWindow w;
    w.initialize();
    w.resize(800, 600);
    w.show();

    int return_val = a.exec();
    w.finish();
    return return_val;
}