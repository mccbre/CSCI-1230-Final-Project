#include "mainwindow.h"
#include "realtime.h"
#include "settings.h"

#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QScreen>
#include <QSettings>
#include <QThread>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

// ============================================================================
// Batch mode: renders every output image listed in submission-realtime.md
// without using the GUI.
//
//   projects_realtime --batch [path/to/repo]
//
// The repo path defaults to the current working directory. Images are written
// to student_outputs/realtime/required/ (and .../extra_credit/ for the extra
// credit test cases, if extra_credit_scenes/ exists). Launching the program
// without --batch behaves exactly as before.
// ============================================================================

namespace {

struct BatchJob {
    std::string scene;      // path relative to the repo root
    std::string output;     // path relative to the repo root
    int p1, p2;
    float nearPlane, farPlane;
    bool ec1 = false, ec2 = false, ec3 = false;
};

std::vector<BatchJob> batchJobs() {
    const std::string in  = "scenefiles/realtime/required/";
    const std::string out = "student_outputs/realtime/required/";
    const std::string ecIn  = "extra_credit_scenes/";
    const std::string ecOut = "student_outputs/realtime/extra_credit/";

    return {
             // ---- Required outputs (parameters: p1, p2, near, far) ----
             {in + "unit_cone.json",           out + "unit_cone.png",                   5,  5, 0.1f, 100.f},
             {in + "unit_cone_cap.json",       out + "unit_cone_cap.png",               5,  5, 0.1f, 100.f},
             {in + "unit_cube.json",           out + "unit_cube.png",                   5,  5, 0.1f, 100.f},
             {in + "unit_cylinder.json",       out + "unit_cylinder.png",               5,  5, 0.1f, 100.f},
             {in + "unit_sphere.json",         out + "unit_sphere.png",                 5,  5, 0.1f, 100.f},
             {in + "unit_cone.json",           out + "unit_cone_min.png",               1,  3, 0.1f, 100.f},
             {in + "unit_cone_cap.json",       out + "unit_cone_cap_min.png",           1,  3, 0.1f, 100.f},
             {in + "unit_cube.json",           out + "unit_cube_min.png",               1,  1, 0.1f, 100.f},
             {in + "unit_cylinder.json",       out + "unit_cylinder_min.png",           1,  3, 0.1f, 100.f},
             {in + "unit_sphere.json",         out + "unit_sphere_min.png",             2,  3, 0.1f, 100.f},
             {in + "parse_matrix.json",        out + "parse_matrix.png",                3,  5, 0.1f, 100.f},
             {in + "ambient_total.json",       out + "ambient_total.png",               5,  5, 0.1f, 100.f},
             {in + "diffuse_total.json",       out + "diffuse_total.png",               5,  5, 0.1f, 100.f},
             {in + "specular_total.json",      out + "specular_total.png",              5,  5, 0.1f, 100.f},
             {in + "phong_total.json",         out + "phong_total.png",                 5,  5, 0.1f, 100.f},
             {in + "directional_light_1.json", out + "directional_light_1.png",         5,  5, 0.1f, 100.f},
             {in + "directional_light_2.json", out + "directional_light_2.png",        10, 10, 0.1f, 100.f},
             {in + "phong_total.json",         out + "phong_total_near_far.png",        5,  5, 9.5f, 12.f},
             {in + "directional_light_1.json", out + "directional_light_1_near_far.png", 25, 25, 8.f, 10.f},
             {in + "point_light_1.json",       out + "point_light_1.png",               5,  5, 0.1f, 100.f},
             {in + "point_light_2.json",       out + "point_light_2.png",               5,  5, 0.1f, 100.f},
             {in + "spot_light_1.json",        out + "spot_light_1.png",                5,  5, 0.1f, 100.f},
             {in + "spot_light_2.json",        out + "spot_light_2.png",                5,  5, 0.1f, 100.f},

             // ---- Extra credit test cases (ec1 = distance LOD, ec2 = count LOD, ec3 = wireframe) ----
             {ecIn + "spaceship_earth_night.json", ecOut + "custom_scene.png",                25, 25, 0.1f, 100.f},
             {ecIn + "spaceship_earth_night.json", ecOut + "custom_scene_wire.png",           25, 25, 0.1f, 100.f, false, false, true},
             {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_off_wire.png",       20, 20, 0.1f, 100.f, false, false, true},
             {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_on_wire.png",        20, 20, 0.1f, 100.f, true,  false, true},
             {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_on.png",             20, 20, 0.1f, 100.f, true,  false, false},
             {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_on_wire_p5.png",      5,  5, 0.1f, 100.f, true,  false, true},
             {ecIn + "lod_count_256.json",         ecOut + "count_lod_off_wire.png",          20, 20, 0.1f, 100.f, false, false, true},
             {ecIn + "lod_count_256.json",         ecOut + "count_lod_on_wire.png",           20, 20, 0.1f, 100.f, false, true,  true},
             {ecIn + "lod_count_16.json",          ecOut + "count_lod_16_unchanged_wire.png", 20, 20, 0.1f, 100.f, false, true,  true},
             {ecIn + "lod_count_256.json",         ecOut + "both_lods_wire.png",              20, 20, 0.1f, 100.f, true,  true,  true},
             };
}

// Scene files are not always directly in scenefiles/realtime/required/ (some
// live in subfolders). If the expected path is missing, search for the file by
// name under scenefiles/realtime/, preferring matches inside a "required" folder.
QString findScene(const QDir &root, const QString &fileName) {
    QString fallback;
    QDirIterator it(root.absoluteFilePath("scenefiles/realtime"), {fileName},
                    QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString path = it.next();
        if (path.contains("/required/")) return path;
        if (fallback.isEmpty()) fallback = path;
    }
    return fallback;
}

void processEventsFor(int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
}

int runBatch(const QString &repoRoot) {
    QDir root(repoRoot);
    if (!root.exists("scenefiles/realtime/required")) {
        std::cerr << "Batch: " << root.absolutePath().toStdString()
        << "/scenefiles/realtime/required not found.\n"
        << "Run from your repo root (or pass its path), and run\n"
        << "  git submodule update --init --recursive\n"
        << "if scenefiles/ is empty." << std::endl;
        return 1;
    }

    // Same widget the GUI uses. Sized so the saved images are exactly
    // kOutputWidth x kOutputHeight pixels (the size of the course's reference
    // images and of "Save Image" in the GUI), whatever the screen's
    // device pixel ratio (e.g. 2 on Retina displays).
    constexpr int kOutputWidth = 1092, kOutputHeight = 818;
    Realtime realtime;
    qreal dpr = QGuiApplication::primaryScreen()->devicePixelRatio();
    realtime.resize(qRound(kOutputWidth / dpr), qRound(kOutputHeight / dpr));
    realtime.show();

    // Wait for initializeGL() to run
    QElapsedTimer timeout;
    timeout.start();
    while (!realtime.isValid() && timeout.elapsed() < 10000) processEventsFor(20);
    if (!realtime.isValid()) {
        std::cerr << "Batch: OpenGL failed to initialize." << std::endl;
        return 1;
    }
    processEventsFor(200);
    std::cout << "Batch: rendering at "
              << qRound(realtime.width() * realtime.devicePixelRatioF()) << " x "
              << qRound(realtime.height() * realtime.devicePixelRatioF()) << " pixels" << std::endl;

    int saved = 0, skipped = 0;
    for (const BatchJob &job : batchJobs()) {
        QString scenePath  = root.absoluteFilePath(QString::fromStdString(job.scene));
        QString outputPath = root.absoluteFilePath(QString::fromStdString(job.output));
        if (!QFileInfo::exists(scenePath)) {
            scenePath = findScene(root, QFileInfo(scenePath).fileName());
        }
        if (scenePath.isEmpty()) {
            std::cout << "  skip  " << job.output << "  (missing " << job.scene << ")" << std::endl;
            skipped++;
            continue;
        }
        QDir().mkpath(QFileInfo(outputPath).absolutePath());

        settings.shapeParameter1 = job.p1;
        settings.shapeParameter2 = job.p2;
        settings.nearPlane = job.nearPlane;
        settings.farPlane = job.farPlane;
        settings.extraCredit1 = job.ec1;
        settings.extraCredit2 = job.ec2;
        settings.extraCredit3 = job.ec3;
        settings.extraCredit4 = false;
        settings.sceneFilePath = scenePath.toStdString();

        realtime.sceneChanged();     // loads the scene and resets the camera
        realtime.settingsChanged();  // applies tessellation + near/far
        processEventsFor(50);

        realtime.saveViewportImage(outputPath.toStdString());
        std::cout << "  saved " << job.output << "  (from "
                  << root.relativeFilePath(scenePath).toStdString() << ")" << std::endl;
        saved++;
    }

    realtime.finish();
    std::cout << "Batch done: " << saved << " saved, " << skipped << " skipped." << std::endl;
    return 0;
}

// ============================================================================
// Final project batch mode: renders every Project 6 test image, measures
// frame times for the soft-shadow modes, and writes a Markdown section you
// can paste into submission.md.
//
//   projects_realtime --batch-final [path/to/repo]
//
// Outputs (relative to the repo root):
//   student_outputs/final/*.png
//   student_outputs/final/README_section.md
// ============================================================================

struct FinalJob {
    std::string section;                       // Markdown heading it goes under
    std::string scene;                         // relative to repo root
    std::string output;                        // file name inside student_outputs/final/
    std::string caption;                       // shown under the image
    std::function<void(Settings &)> configure; // changes from the baseline
};

// Baseline for every job, so each image differs only in what its job sets
void resetFinalSettings(const std::string &scenePath) {
    settings = Settings{};
    settings.sceneFilePath = scenePath;
    settings.shapeParameter1 = 20;
    settings.shapeParameter2 = 20;
    settings.nearPlane = 0.1f;
    settings.farPlane = 50.f;
    settings.shadowMapResolution = 2048;
    settings.shadowBias = 0.005f;
    settings.softShadowMode = 0;
    settings.pcfRadius = 1;
    settings.lightSize = 0.02f;
}

std::vector<FinalJob> finalJobs() {
    const std::string S = "scenes/";
    const std::string depth = "Depth Buffers", shadow = "Shadow Mapping", soft = "Realtime Soft Shadows";
    auto shadowsOn = [](Settings &s) { s.shadowsEnabled = true; };

    return {
             // ---------------- Depth Buffers ----------------
             {depth, S + "depth_distances.json", "depth_color.png",
              "Color render of the depth test scene (reference)", [](Settings &s) { s.farPlane = 30.f; }},
             {depth, S + "depth_distances.json", "depth_far10.png",
              "Depth view, near 0.1 / far 10: everything past 10 units is white",
              [](Settings &s) { s.showDepth = true; s.farPlane = 10.f; }},
             {depth, S + "depth_distances.json", "depth_far30.png",
              "Depth view, near 0.1 / far 30: all four objects in distinct grays",
              [](Settings &s) { s.showDepth = true; s.farPlane = 30.f; }},
             {depth, S + "depth_distances.json", "depth_far100.png",
              "Depth view, near 0.1 / far 100: same scene compressed into the dark end",
              [](Settings &s) { s.showDepth = true; s.farPlane = 100.f; }},
             {depth, S + "depth_distances.json", "depth_near3.png",
              "Depth view, near 3 / far 30: the near red sphere is clipped",
              [](Settings &s) { s.showDepth = true; s.nearPlane = 3.f; s.farPlane = 30.f; }},
             {depth, S + "depth_empty.json", "depth_empty.png",
              "Edge case: empty scene, every pixel at the far plane (white)",
              [](Settings &s) { s.showDepth = true; }},
             {depth, S + "spaceship_earth_night.json", "depth_spaceship.png",
              "Depth view of our final scene", [](Settings &s) { s.showDepth = true; s.farPlane = 100.f; }},

             // ---------------- Shadow Mapping ----------------
             {shadow, S + "shadow_basic.json", "shadow_off.png", "Shadow mapping off (reference)", [](Settings &) {}},
             {shadow, S + "shadow_basic.json", "shadow_on.png", "Shadow mapping on, directional light", shadowsOn},
             {shadow, S + "shadow_overhead.json", "shadow_dir_overhead.png",
              "Light direction: nearly overhead, short shadows", shadowsOn},
             {shadow, S + "shadow_grazing.json", "shadow_dir_grazing.png",
              "Light direction: low grazing angle, long shadows", shadowsOn},
             {shadow, S + "shadow_grazing.json", "shadow_bias_0.png",
              "Bias 0: shadow acne (self-shadowing stripes)",
              [](Settings &s) { s.shadowsEnabled = true; s.shadowBias = 0.f; }},
             {shadow, S + "shadow_grazing.json", "shadow_bias_0005.png",
              "Bias 0.005: clean shadows", [](Settings &s) { s.shadowsEnabled = true; s.shadowBias = 0.005f; }},
             {shadow, S + "shadow_grazing.json", "shadow_bias_005.png",
              "Bias 0.05: peter-panning (shadows detach from objects)",
              [](Settings &s) { s.shadowsEnabled = true; s.shadowBias = 0.05f; }},
             {shadow, S + "shadow_basic.json", "shadow_res_256.png",
              "Shadow map 256x256: blocky edges",
              [](Settings &s) { s.shadowsEnabled = true; s.shadowMapResolution = 256; }},
             {shadow, S + "shadow_basic.json", "shadow_res_1024.png", "Shadow map 1024x1024",
              [](Settings &s) { s.shadowsEnabled = true; s.shadowMapResolution = 1024; }},
             {shadow, S + "shadow_basic.json", "shadow_res_4096.png", "Shadow map 4096x4096: crisp edges",
              [](Settings &s) { s.shadowsEnabled = true; s.shadowMapResolution = 4096; }},
             {shadow, S + "shadow_spot.json", "shadow_spot.png", "Spot light (perspective shadow map)", shadowsOn},
             {shadow, S + "shadow_basic.json", "shadowmap_view_directional.png",
              "Debug: directional light's depth map (orthographic)",
              [](Settings &s) { s.shadowsEnabled = true; s.showShadowMap = true; }},
             {shadow, S + "shadow_spot.json", "shadowmap_view_spot.png",
              "Debug: spot light's depth map (perspective)",
              [](Settings &s) { s.shadowsEnabled = true; s.showShadowMap = true; }},
             {shadow, S + "spaceship_earth_night.json", "shadow_spaceship.png",
              "Shadows in our final scene (4096 map)",
              [](Settings &s) { s.shadowsEnabled = true; s.shadowMapResolution = 4096; s.farPlane = 100.f; }},

             // ---------------- Realtime Soft Shadows ----------------
             {soft, S + "shadow_basic.json", "soft_hard.png", "Hard shadows (reference)", shadowsOn},
             {soft, S + "shadow_basic.json", "soft_pcf1.png", "PCF radius 1 (3x3 kernel)",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 1; }},
             {soft, S + "shadow_basic.json", "soft_pcf2.png", "PCF radius 2 (5x5 kernel)",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 2; }},
             {soft, S + "shadow_basic.json", "soft_pcf3.png", "PCF radius 3 (7x7 kernel)",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 3; }},
             {soft, S + "shadow_pcss.json", "soft_pcss_vs_pcf.png",
              "PCF radius 2 on the PCSS scene: same blur everywhere",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 2; }},
             {soft, S + "shadow_pcss.json", "soft_pcss_0005.png", "PCSS, light size 0.005: nearly hard",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 2; s.lightSize = 0.005f; }},
             {soft, S + "shadow_pcss.json", "soft_pcss_002.png",
              "PCSS, light size 0.02: sharp at the pole's base, softer for higher spheres",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 2; s.lightSize = 0.02f; }},
             {soft, S + "shadow_pcss.json", "soft_pcss_005.png", "PCSS, light size 0.05: very soft penumbrae",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 2; s.lightSize = 0.05f; }},
             {soft, S + "shadow_spot.json", "soft_pcss_spot.png", "PCSS with the spot light",
              [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 2; }},
             };
}

struct TimingJob { std::string label; std::function<void(Settings &)> configure; };

int runFinalBatch(const QString &repoRoot) {
    QDir root(repoRoot);
    if (!root.exists("scenes")) {
        std::cerr << "Batch-final: " << root.absolutePath().toStdString()
        << "/scenes not found. Run from your repo root (or pass its path)." << std::endl;
        return 1;
    }
    const QString outDir = root.absoluteFilePath("student_outputs/final");
    QDir().mkpath(outDir);

    // Same widget setup as --batch (images come out 1092 x 818)
    constexpr int kOutputWidth = 1092, kOutputHeight = 818;
    Realtime realtime;
    qreal dpr = QGuiApplication::primaryScreen()->devicePixelRatio();
    realtime.resize(qRound(kOutputWidth / dpr), qRound(kOutputHeight / dpr));
    realtime.show();
    QElapsedTimer timeout;
    timeout.start();
    while (!realtime.isValid() && timeout.elapsed() < 10000) processEventsFor(20);
    if (!realtime.isValid()) {
        std::cerr << "Batch-final: OpenGL failed to initialize." << std::endl;
        return 1;
    }
    processEventsFor(200);

    auto load = [&](const std::string &scene, const std::function<void(Settings &)> &configure) {
        resetFinalSettings(root.absoluteFilePath(QString::fromStdString(scene)).toStdString());
        configure(settings);
        realtime.sceneChanged();
        realtime.settingsChanged();
        processEventsFor(50);
    };

    // ---- 1. Images
    std::ofstream md((outDir + "/README_section.md").toStdString());
    std::string currentSection;
    int saved = 0, skipped = 0;
    for (const FinalJob &job : finalJobs()) {
        if (!root.exists(QString::fromStdString(job.scene))) {
            std::cout << "  skip  " << job.output << "  (missing " << job.scene << ")" << std::endl;
            skipped++;
            continue;
        }
        load(job.scene, job.configure);
        std::string outputPath = (outDir + "/").toStdString() + job.output;
        realtime.saveViewportImage(outputPath);
        std::cout << "  saved " << job.output << std::endl;
        saved++;

        if (job.section != currentSection) {
            currentSection = job.section;
            md << "\n## " << currentSection << "\n\n";
        }
        md << "**" << job.caption << "** (`" << job.scene << "`)\n\n"
           << "![" << job.caption << "](student_outputs/final/" << job.output << ")\n\n";
    }

    // ---- 2. Soft shadow timings (same scene/view, only the filter changes)
    const std::string timingScene = "scenes/shadow_basic.json";
    const std::vector<TimingJob> timingJobs = {
                                                {"Shadows off",       [](Settings &) {}},
                                                {"Hard",              [](Settings &s) { s.shadowsEnabled = true; }},
                                                {"PCF r=1 (3x3)",     [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 1; }},
                                                {"PCF r=3 (7x7)",     [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 3; }},
                                                {"PCF r=5 (11x11)",   [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 1; s.pcfRadius = 5; }},
                                                {"PCSS (size 0.02)",  [](Settings &s) { s.shadowsEnabled = true; s.softShadowMode = 2; }},
                                                };
    if (root.exists(QString::fromStdString(timingScene))) {
        constexpr int kWarmup = 5, kFrames = 60;
        md << "\n## Soft shadow performance\n\n"
           << "`" << timingScene << "`, " << kOutputWidth << "x" << kOutputHeight
           << ", 2048 shadow map, average of " << kFrames << " frames "
           << "(includes frame readback, so compare rows rather than absolute values).\n\n"
           << "| Mode | Avg frame time (ms) |\n|---|---|\n";
        std::cout << "\nTimings:" << std::endl;
        for (const TimingJob &t : timingJobs) {
            load(timingScene, t.configure);
            for (int i = 0; i < kWarmup; i++) realtime.grabFramebuffer();
            QElapsedTimer timer;
            timer.start();
            for (int i = 0; i < kFrames; i++) realtime.grabFramebuffer();   // renders + waits for GPU
            double ms = timer.nsecsElapsed() / 1e6 / kFrames;
            std::cout << "  " << t.label << ": " << ms << " ms" << std::endl;
            md << "| " << t.label << " | " << QString::number(ms, 'f', 2).toStdString() << " |\n";
        }
    }

    realtime.finish();
    std::cout << "\nBatch-final done: " << saved << " images, " << skipped << " skipped.\n"
              << "Markdown: student_outputs/final/README_section.md" << std::endl;
    return 0;
}

} // namespace

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    QCoreApplication::setApplicationName("Project 5: Realtime");
    QCoreApplication::setOrganizationName("CS 1230");
    QCoreApplication::setApplicationVersion(QT_VERSION_STR);

    QSurfaceFormat fmt;
    fmt.setVersion(4, 1);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(fmt);

    QStringList args = QCoreApplication::arguments();
    int batchIndex = int(args.indexOf("--batch"));
    if (batchIndex >= 0) {
        QString repoRoot = (batchIndex + 1 < args.size()) ? args[batchIndex + 1] : QDir::currentPath();
        return runBatch(repoRoot);
    }
    int finalIndex = int(args.indexOf("--batch-final"));
    if (finalIndex >= 0) {
        QString repoRoot = (finalIndex + 1 < args.size()) ? args[finalIndex + 1] : QDir::currentPath();
        return runFinalBatch(repoRoot);
    }

    MainWindow w;
    w.initialize();
    w.resize(800, 600);
    w.show();

    int return_val = a.exec();
    w.finish();
    return return_val;
}