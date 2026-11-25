// // #include "mainwindow.h"

// // #include <QApplication>
// // #include <QScreen>
// // #include <iostream>
// // #include <QSettings>

// // int main(int argc, char *argv[]) {
// //     QApplication a(argc, argv);

// //     QCoreApplication::setApplicationName("Project 5: Realtime");
// //     QCoreApplication::setOrganizationName("CS 1230");
// //     QCoreApplication::setApplicationVersion(QT_VERSION_STR);

// //     QSurfaceFormat fmt;
// //     fmt.setVersion(4, 1);
// //     fmt.setProfile(QSurfaceFormat::CoreProfile);
// //     QSurfaceFormat::setDefaultFormat(fmt);

// //     MainWindow w;
// //     w.initialize();
// //     w.resize(800, 600);
// //     w.show();

// //     int return_val = a.exec();
// //     w.finish();
// //     return return_val;
// // }

// #include "mainwindow.h"
// #include "realtime.h"
// #include "settings.h"

// #include <QApplication>
// #include <QDir>
// #include <QDirIterator>
// #include <QElapsedTimer>
// #include <QFileInfo>
// #include <QScreen>
// #include <QSettings>
// #include <QThread>
// #include <iostream>
// #include <string>
// #include <vector>

// // ============================================================================
// // Batch mode: renders every output image listed in submission-realtime.md
// // without using the GUI.
// //
// //   projects_realtime --batch [path/to/repo]
// //
// // The repo path defaults to the current working directory. Images are written
// // to student_outputs/realtime/required/ (and .../extra_credit/ for the extra
// // credit test cases, if extra_credit_scenes/ exists). Launching the program
// // without --batch behaves exactly as before.
// // ============================================================================

// namespace {

// struct BatchJob {
//     std::string scene;      // path relative to the repo root
//     std::string output;     // path relative to the repo root
//     int p1, p2;
//     float nearPlane, farPlane;
//     bool ec1 = false, ec2 = false, ec3 = false;
// };

// std::vector<BatchJob> batchJobs() {
//     const std::string in  = "scenefiles/realtime/required/";
//     const std::string out = "student_outputs/realtime/required/";
//     const std::string ecIn  = "extra_credit_scenes/";
//     const std::string ecOut = "student_outputs/realtime/extra_credit/";

//     return {
//              // ---- Required outputs (parameters: p1, p2, near, far) ----
//              {in + "unit_cone.json",           out + "unit_cone.png",                   5,  5, 0.1f, 100.f},
//              {in + "unit_cone_cap.json",       out + "unit_cone_cap.png",               5,  5, 0.1f, 100.f},
//              {in + "unit_cube.json",           out + "unit_cube.png",                   5,  5, 0.1f, 100.f},
//              {in + "unit_cylinder.json",       out + "unit_cylinder.png",               5,  5, 0.1f, 100.f},
//              {in + "unit_sphere.json",         out + "unit_sphere.png",                 5,  5, 0.1f, 100.f},
//              {in + "unit_cone.json",           out + "unit_cone_min.png",               1,  3, 0.1f, 100.f},
//              {in + "unit_cone_cap.json",       out + "unit_cone_cap_min.png",           1,  3, 0.1f, 100.f},
//              {in + "unit_cube.json",           out + "unit_cube_min.png",               1,  1, 0.1f, 100.f},
//              {in + "unit_cylinder.json",       out + "unit_cylinder_min.png",           1,  3, 0.1f, 100.f},
//              {in + "unit_sphere.json",         out + "unit_sphere_min.png",             2,  3, 0.1f, 100.f},
//              {in + "parse_matrix.json",        out + "parse_matrix.png",                3,  5, 0.1f, 100.f},
//              {in + "ambient_total.json",       out + "ambient_total.png",               5,  5, 0.1f, 100.f},
//              {in + "diffuse_total.json",       out + "diffuse_total.png",               5,  5, 0.1f, 100.f},
//              {in + "specular_total.json",      out + "specular_total.png",              5,  5, 0.1f, 100.f},
//              {in + "phong_total.json",         out + "phong_total.png",                 5,  5, 0.1f, 100.f},
//              {in + "directional_light_1.json", out + "directional_light_1.png",         5,  5, 0.1f, 100.f},
//              {in + "directional_light_2.json", out + "directional_light_2.png",        10, 10, 0.1f, 100.f},
//              {in + "phong_total.json",         out + "phong_total_near_far.png",        5,  5, 9.5f, 12.f},
//              {in + "directional_light_1.json", out + "directional_light_1_near_far.png", 25, 25, 8.f, 10.f},
//              {in + "point_light_1.json",       out + "point_light_1.png",               5,  5, 0.1f, 100.f},
//              {in + "point_light_2.json",       out + "point_light_2.png",               5,  5, 0.1f, 100.f},
//              {in + "spot_light_1.json",        out + "spot_light_1.png",                5,  5, 0.1f, 100.f},
//              {in + "spot_light_2.json",        out + "spot_light_2.png",                5,  5, 0.1f, 100.f},

//              // ---- Extra credit test cases (ec1 = distance LOD, ec2 = count LOD, ec3 = wireframe) ----
//              {ecIn + "spaceship_earth_night.json", ecOut + "custom_scene.png",                25, 25, 0.1f, 100.f},
//              {ecIn + "spaceship_earth_night.json", ecOut + "custom_scene_wire.png",           25, 25, 0.1f, 100.f, false, false, true},
//              {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_off_wire.png",       20, 20, 0.1f, 100.f, false, false, true},
//              {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_on_wire.png",        20, 20, 0.1f, 100.f, true,  false, true},
//              {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_on.png",             20, 20, 0.1f, 100.f, true,  false, false},
//              {ecIn + "lod_distance_row.json",      ecOut + "distance_lod_on_wire_p5.png",      5,  5, 0.1f, 100.f, true,  false, true},
//              {ecIn + "lod_count_256.json",         ecOut + "count_lod_off_wire.png",          20, 20, 0.1f, 100.f, false, false, true},
//              {ecIn + "lod_count_256.json",         ecOut + "count_lod_on_wire.png",           20, 20, 0.1f, 100.f, false, true,  true},
//              {ecIn + "lod_count_16.json",          ecOut + "count_lod_16_unchanged_wire.png", 20, 20, 0.1f, 100.f, false, true,  true},
//              {ecIn + "lod_count_256.json",         ecOut + "both_lods_wire.png",              20, 20, 0.1f, 100.f, true,  true,  true},
//              };
// }

// // Scene files are not always directly in scenefiles/realtime/required/ (some
// // live in subfolders). If the expected path is missing, search for the file by
// // name under scenefiles/realtime/, preferring matches inside a "required" folder.
// QString findScene(const QDir &root, const QString &fileName) {
//     QString fallback;
//     QDirIterator it(root.absoluteFilePath("scenefiles/realtime"), {fileName},
//                     QDir::Files, QDirIterator::Subdirectories);
//     while (it.hasNext()) {
//         QString path = it.next();
//         if (path.contains("/required/")) return path;
//         if (fallback.isEmpty()) fallback = path;
//     }
//     return fallback;
// }

// void processEventsFor(int ms) {
//     QElapsedTimer t;
//     t.start();
//     while (t.elapsed() < ms) {
//         QCoreApplication::processEvents();
//         QThread::msleep(5);
//     }
// }

// int runBatch(const QString &repoRoot) {
//     QDir root(repoRoot);
//     if (!root.exists("scenefiles/realtime/required")) {
//         std::cerr << "Batch: " << root.absolutePath().toStdString()
//         << "/scenefiles/realtime/required not found.\n"
//         << "Run from your repo root (or pass its path), and run\n"
//         << "  git submodule update --init --recursive\n"
//         << "if scenefiles/ is empty." << std::endl;
//         return 1;
//     }

//     // Same widget the GUI uses. Sized so the saved images are exactly
//     // kOutputWidth x kOutputHeight pixels (the size of the course's reference
//     // images and of "Save Image" in the GUI), whatever the screen's
//     // device pixel ratio (e.g. 2 on Retina displays).
//     constexpr int kOutputWidth = 1092, kOutputHeight = 818;
//     Realtime realtime;
//     qreal dpr = QGuiApplication::primaryScreen()->devicePixelRatio();
//     realtime.resize(qRound(kOutputWidth / dpr), qRound(kOutputHeight / dpr));
//     realtime.show();

//     // Wait for initializeGL() to run
//     QElapsedTimer timeout;
//     timeout.start();
//     while (!realtime.isValid() && timeout.elapsed() < 10000) processEventsFor(20);
//     if (!realtime.isValid()) {
//         std::cerr << "Batch: OpenGL failed to initialize." << std::endl;
//         return 1;
//     }
//     processEventsFor(200);
//     std::cout << "Batch: rendering at "
//               << qRound(realtime.width() * realtime.devicePixelRatioF()) << " x "
//               << qRound(realtime.height() * realtime.devicePixelRatioF()) << " pixels" << std::endl;

//     int saved = 0, skipped = 0;
//     for (const BatchJob &job : batchJobs()) {
//         QString scenePath  = root.absoluteFilePath(QString::fromStdString(job.scene));
//         QString outputPath = root.absoluteFilePath(QString::fromStdString(job.output));
//         if (!QFileInfo::exists(scenePath)) {
//             scenePath = findScene(root, QFileInfo(scenePath).fileName());
//         }
//         if (scenePath.isEmpty()) {
//             std::cout << "  skip  " << job.output << "  (missing " << job.scene << ")" << std::endl;
//             skipped++;
//             continue;
//         }
//         QDir().mkpath(QFileInfo(outputPath).absolutePath());

//         settings.shapeParameter1 = job.p1;
//         settings.shapeParameter2 = job.p2;
//         settings.nearPlane = job.nearPlane;
//         settings.farPlane = job.farPlane;
//         settings.extraCredit1 = job.ec1;
//         settings.extraCredit2 = job.ec2;
//         settings.extraCredit3 = job.ec3;
//         settings.extraCredit4 = false;
//         settings.sceneFilePath = scenePath.toStdString();

//         realtime.sceneChanged();     // loads the scene and resets the camera
//         realtime.settingsChanged();  // applies tessellation + near/far
//         processEventsFor(50);

//         realtime.saveViewportImage(outputPath.toStdString());
//         std::cout << "  saved " << job.output << "  (from "
//                   << root.relativeFilePath(scenePath).toStdString() << ")" << std::endl;
//         saved++;
//     }

//     realtime.finish();
//     std::cout << "Batch done: " << saved << " saved, " << skipped << " skipped." << std::endl;
//     return 0;
// }

// } // namespace

// int main(int argc, char *argv[]) {
//     QApplication a(argc, argv);

//     QCoreApplication::setApplicationName("Project 5: Realtime");
//     QCoreApplication::setOrganizationName("CS 1230");
//     QCoreApplication::setApplicationVersion(QT_VERSION_STR);

//     QSurfaceFormat fmt;
//     fmt.setVersion(4, 1);
//     fmt.setProfile(QSurfaceFormat::CoreProfile);
//     QSurfaceFormat::setDefaultFormat(fmt);

//     QStringList args = QCoreApplication::arguments();
//     int batchIndex = int(args.indexOf("--batch"));
//     if (batchIndex >= 0) {
//         QString repoRoot = (batchIndex + 1 < args.size()) ? args[batchIndex + 1] : QDir::currentPath();
//         return runBatch(repoRoot);
//     }

//     MainWindow w;
//     w.initialize();
//     w.resize(800, 600);
//     w.show();

//     int return_val = a.exec();
//     w.finish();
//     return return_val;
// }


#include "mainwindow.h"
#include "realtime.h"
#include "settings.h"

#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTextStream>
#include <QScreen>
#include <QSettings>
#include <QThread>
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
// TEMPORARY: video recording mode for the submission videos.
//
//   projects_realtime --record translation|rotation|lod [path/to/repo]
//
// Loads the scene, sends real key / mouse events to the Realtime widget (so
// they go through keyPressEvent, mouseMoveEvent and timerEvent exactly like
// a person's input), and saves timestamped frames to videos/<mode>/.
// Then run tools/make_video.py to encode videos/<mode>.mp4.
// ============================================================================

struct RecordStep {
    std::vector<Qt::Key> keys; // keys held during this step
    int ms;                    // duration
    int dragX = 0, dragY = 0;  // mouse drag speed in pixels/second (left button held)
};

void sendKey(Realtime &w, Qt::Key key, bool press) {
    QKeyEvent e(press ? QEvent::KeyPress : QEvent::KeyRelease, key, Qt::NoModifier);
    QCoreApplication::sendEvent(&w, &e);
}

void sendMouse(Realtime &w, QEvent::Type type, QPointF pos, Qt::MouseButtons buttons) {
    QPointF global = w.mapToGlobal(pos);
    Qt::MouseButton button = (type == QEvent::MouseMove) ? Qt::NoButton : Qt::LeftButton;
    QMouseEvent e(type, pos, global, button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(&w, &e);
}

int runRecord(const QString &mode, const QString &repoRoot) {
    QDir root(repoRoot);
    QString scene;
    std::vector<RecordStep> steps;
    bool lod = false;
    const int pause = 400;

    if (mode == "translation") {
        scene = findScene(root, "chess.json");
        using K = Qt::Key;
        steps = {{{}, 800},
                 {{K::Key_W}, 1000}, {{}, pause}, {{K::Key_A}, 1000}, {{}, pause},
                 {{K::Key_S}, 1000}, {{}, pause}, {{K::Key_D}, 1000}, {{}, pause},
                 {{K::Key_W, K::Key_A}, 1000}, {{}, pause},
                 {{K::Key_S, K::Key_D}, 1000}, {{}, pause},
                 {{K::Key_Space}, 1000}, {{}, pause},
                 {{K::Key_Control}, 1000}, {{}, 800}};
    } else if (mode == "rotation") {
        scene = findScene(root, "chess.json");
        steps = {{{}, 800},
                 {{}, 1500,  150, 0}, {{}, 3000, -150, 0}, {{}, 1500, 150, 0},
                 {{}, 300},
                 {{}, 1000, 0,  120}, {{}, 2000, 0, -120}, {{}, 1000, 0, 120},
                 {{}, 300},
                 {{}, 2000, 120, 80}, {{}, 2000, -120, -80},
                 {{}, 800}};
    } else if (mode == "lod") {
        scene = root.absoluteFilePath("extra_credit_scenes/lod_distance_row.json");
        lod = true;
        steps = {{{}, 1000}, {{Qt::Key_W}, 9000}, {{}, 1000}};
    } else {
        std::cerr << "Unknown --record mode. Use translation, rotation or lod." << std::endl;
        return 1;
    }
    if (scene.isEmpty() || !QFileInfo::exists(scene)) {
        std::cerr << "Record: scene file not found for mode " << mode.toStdString() << std::endl;
        return 1;
    }

    QString frameDir = root.absoluteFilePath("videos/" + mode);
    QDir(frameDir).removeRecursively();
    QDir().mkpath(frameDir);

    constexpr int kOutputWidth = 1092, kOutputHeight = 818;
    Realtime realtime;
    qreal dpr = QGuiApplication::primaryScreen()->devicePixelRatio();
    realtime.resize(qRound(kOutputWidth / dpr), qRound(kOutputHeight / dpr));
    realtime.show();
    realtime.activateWindow();
    realtime.setFocus();
    QElapsedTimer timeout;
    timeout.start();
    while (!realtime.isValid() && timeout.elapsed() < 10000) processEventsFor(20);
    if (!realtime.isValid()) { std::cerr << "Record: OpenGL failed to initialize." << std::endl; return 1; }
    processEventsFor(200);

    settings.shapeParameter1 = lod ? 20 : 5;
    settings.shapeParameter2 = lod ? 20 : 5;
    settings.nearPlane = 0.1f;
    settings.farPlane = 100.f;
    settings.extraCredit1 = lod;
    settings.extraCredit2 = false;
    settings.extraCredit3 = lod;
    settings.sceneFilePath = scene.toStdString();
    realtime.sceneChanged();
    realtime.settingsChanged();
    processEventsFor(100);

    QFile timesFile(frameDir + "/frames.txt");
    timesFile.open(QIODevice::WriteOnly | QIODevice::Text);
    QTextStream times(&timesFile);

    QPointF mouse(realtime.width() / 2.0, realtime.height() / 2.0);
    bool mouseDown = false;
    QElapsedTimer clock;
    clock.start();
    int frame = 0;

    for (const RecordStep &step : steps) {
        bool dragging = step.dragX != 0 || step.dragY != 0;
        if (dragging && !mouseDown) {
            sendMouse(realtime, QEvent::MouseButtonPress, mouse, Qt::LeftButton);
            mouseDown = true;
        } else if (!dragging && mouseDown) {
            sendMouse(realtime, QEvent::MouseButtonRelease, mouse, Qt::NoButton);
            mouseDown = false;
        }
        for (Qt::Key k : step.keys) sendKey(realtime, k, true);

        QElapsedTimer stepClock;
        stepClock.start();
        qint64 last = 0;
        while (stepClock.elapsed() < step.ms) {
            QCoreApplication::processEvents(); // lets timerEvent move the camera
            if (dragging) {
                qint64 now = stepClock.elapsed();
                double dt = (now - last) / 1000.0;
                last = now;
                mouse += QPointF(step.dragX * dt, step.dragY * dt);
                sendMouse(realtime, QEvent::MouseMove, mouse, Qt::LeftButton);
            }
            QString name = QString("frame_%1.png").arg(frame++, 5, 10, QChar('0'));
            realtime.saveViewportImage((frameDir + "/" + name).toStdString());
            times << name << " " << clock.elapsed() << "\n";
        }
        for (Qt::Key k : step.keys) sendKey(realtime, k, false);
    }
    if (mouseDown) sendMouse(realtime, QEvent::MouseButtonRelease, mouse, Qt::NoButton);

    timesFile.close();
    realtime.finish();
    std::cout << "Recorded " << frame << " frames over " << clock.elapsed() / 1000.0
              << " s into videos/" << mode.toStdString() << "/\n"
              << "Now run: python3 tools/make_video.py videos/" << mode.toStdString() << std::endl;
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
    int recordIndex = int(args.indexOf("--record"));  // TEMPORARY: remove after making videos
    if (recordIndex >= 0 && recordIndex + 1 < args.size()) {
        QString repoRoot = (recordIndex + 2 < args.size()) ? args[recordIndex + 2] : QDir::currentPath();
        return runRecord(args[recordIndex + 1], repoRoot);
    }

    MainWindow w;
    w.initialize();
    w.resize(800, 600);
    w.show();

    int return_val = a.exec();
    w.finish();
    return return_val;
}