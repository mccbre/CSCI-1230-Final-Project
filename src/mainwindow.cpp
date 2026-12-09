#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QGroupBox>
#include <QScrollArea>
#include <iostream>

void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout; // horizontal alignment
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical alignment
    vLayout->setAlignment(Qt::AlignTop);
    // Sidebar scrolls so the window doesn't grow taller than the screen
    QWidget *sidebar = new QWidget();
    sidebar->setLayout(vLayout);
    QScrollArea *sidebarScroll = new QScrollArea();
    sidebarScroll->setWidget(sidebar);
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sidebarScroll->setFixedWidth(320);
    hLayout->addWidget(sidebarScroll);

    hLayout->addWidget(aspectRatioWidget, 1);
    this->setLayout(hLayout);

    // Create labels in sidebox
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    QLabel *tesselation_label = new QLabel(); // Parameters label
    tesselation_label->setText("Tessellation");
    tesselation_label->setFont(font);
    QLabel *camera_label = new QLabel(); // Camera label
    camera_label->setText("Camera");
    camera_label->setFont(font);

    // From old Project 6
    // QLabel *filters_label = new QLabel(); // Filters label
    // filters_label->setText("Filters");
    // filters_label->setFont(font);

    QLabel *ec_label = new QLabel(); // Extra Credit label
    ec_label->setText("Extra Credit");
    ec_label->setFont(font);
    QLabel *param1_label = new QLabel(); // Parameter 1 label
    param1_label->setText("Parameter 1:");
    QLabel *param2_label = new QLabel(); // Parameter 2 label
    param2_label->setText("Parameter 2:");
    QLabel *near_label = new QLabel(); // Near plane label
    near_label->setText("Near Plane:");
    QLabel *far_label = new QLabel(); // Far plane label
    far_label->setText("Far Plane:");


    // From old Project 6
    // // Create checkbox for per-pixel filter
    // filter1 = new QCheckBox();
    // filter1->setText(QStringLiteral("Per-Pixel Filter"));
    // filter1->setChecked(false);
    // // Create checkbox for kernel-based filter
    // filter2 = new QCheckBox();
    // filter2->setText(QStringLiteral("Kernel-Based Filter"));
    // filter2->setChecked(false);

    // Create file uploader for scene file
    uploadFile = new QPushButton();
    uploadFile->setText(QStringLiteral("Upload Scene File"));
    
    saveImage = new QPushButton();
    saveImage->setText(QStringLiteral("Save Image"));

    // Creates the boxes containing the parameter sliders and number boxes
    QGroupBox *p1Layout = new QGroupBox(); // horizonal slider 1 alignment
    QHBoxLayout *l1 = new QHBoxLayout();
    QGroupBox *p2Layout = new QGroupBox(); // horizonal slider 2 alignment
    QHBoxLayout *l2 = new QHBoxLayout();

    // Create slider controls to control parameters
    p1Slider = new QSlider(Qt::Orientation::Horizontal); // Parameter 1 slider
    p1Slider->setTickInterval(1);
    p1Slider->setMinimum(1);
    p1Slider->setMaximum(25);
    p1Slider->setValue(1);

    p1Box = new QSpinBox();
    p1Box->setMinimum(1);
    p1Box->setMaximum(25);
    p1Box->setSingleStep(1);
    p1Box->setValue(1);

    p2Slider = new QSlider(Qt::Orientation::Horizontal); // Parameter 2 slider
    p2Slider->setTickInterval(1);
    p2Slider->setMinimum(1);
    p2Slider->setMaximum(25);
    p2Slider->setValue(1);

    p2Box = new QSpinBox();
    p2Box->setMinimum(1);
    p2Box->setMaximum(25);
    p2Box->setSingleStep(1);
    p2Box->setValue(1);

    // Adds the slider and number box to the parameter layouts
    l1->addWidget(p1Slider);
    l1->addWidget(p1Box);
    p1Layout->setLayout(l1);

    l2->addWidget(p2Slider);
    l2->addWidget(p2Box);
    p2Layout->setLayout(l2);

    // Creates the boxes containing the camera sliders and number boxes
    QGroupBox *nearLayout = new QGroupBox(); // horizonal near slider alignment
    QHBoxLayout *lnear = new QHBoxLayout();
    QGroupBox *farLayout = new QGroupBox(); // horizonal far slider alignment
    QHBoxLayout *lfar = new QHBoxLayout();

    // Create slider controls to control near/far planes
    nearSlider = new QSlider(Qt::Orientation::Horizontal); // Near plane slider
    nearSlider->setTickInterval(1);
    nearSlider->setMinimum(1);
    nearSlider->setMaximum(1000);
    nearSlider->setValue(10);

    nearBox = new QDoubleSpinBox();
    nearBox->setMinimum(0.01f);
    nearBox->setMaximum(10.f);
    nearBox->setSingleStep(0.1f);
    nearBox->setValue(0.1f);

    farSlider = new QSlider(Qt::Orientation::Horizontal); // Far plane slider
    farSlider->setTickInterval(1);
    farSlider->setMinimum(1000);
    farSlider->setMaximum(50000);
    farSlider->setValue(36000);

    farBox = new QDoubleSpinBox();
    farBox->setMinimum(10.f);
    farBox->setMaximum(500.f);
    farBox->setSingleStep(0.1f);
    farBox->setValue(360.f);

    // Adds the slider and number box to the parameter layouts
    lnear->addWidget(nearSlider);
    lnear->addWidget(nearBox);
    nearLayout->setLayout(lnear);

    lfar->addWidget(farSlider);
    lfar->addWidget(farBox);
    farLayout->setLayout(lfar);

    // Extra Credit:
    ec1 = new QCheckBox();
    ec1->setText(QStringLiteral("EC1: Distance LOD"));
    ec2 = new QCheckBox();
    ec2->setText(QStringLiteral("EC2: Object-count LOD"));
    ec3 = new QCheckBox();
    ec3->setText(QStringLiteral("EC3: Wireframe view"));

    ec4 = new QCheckBox();
    ec4->setText(QStringLiteral("Extra Credit 4"));
    ec4->setChecked(false);

    vLayout->addWidget(uploadFile);
    vLayout->addWidget(saveImage);

    QLabel *final_label = new QLabel();
    final_label->setText("Final Project");
    final_label->setFont(font);
    normalMapBox = new QCheckBox("Normal Mapping (N)");
    instancingBox = new QCheckBox("Instanced Rendering (I)");
    treesBox = new QCheckBox("L-System Trees (G)");
    QLabel *path_label = new QLabel("Camera Path");
    path_label->setFont(font);
    pathPlayBox = new QCheckBox ("Play camera path (P)");
    pathRestartButton = new QPushButton("Reload path and restart (R)");
    QLabel *controls_label = new QLabel(
        "W/A/S/D: Move Space/Ctrl: up/down\n"
        "Drag: Look around (when path is paused)\n"
        "K: Print camera position for the path file\n"
        "F / B: Launch firework / big firework");
    controls_label->setWordWrap(true);
    for (QWidget *w : std::initializer_list<QWidget *>{normalMapBox, instancingBox, treesBox, pathPlayBox, pathRestartButton}) {
        w->setFocusPolicy(Qt::NoFocus);
    }
    vLayout->addWidget(final_label);
    vLayout->addWidget (normalMapBox);
    vLayout->addWidget(instancingBox);
    vLayout->addWidget(treesBox);
    vLayout->addWidget(path_label);
    vLayout->addWidget(pathPlayBox);
    vLayout->addWidget(pathRestartButton);
    vLayout->addWidget(controls_label);
    // PARTICLES BS
    particlesBox = new QCheckBox("Particles / fireworks (F, B to launch)");
    particlesBox->setChecked(settings.particlesEnabled);
    vLayout->addWidget(particlesBox);
    // NO MORE BRYCCE
    realtime->onTogglesChanged = [this] { syncToggles(); };
    syncToggles ();

    // vLayout->addWidget(tesselation_label);
    // vLayout->addWidget(param1_label);
    // vLayout->addWidget(p1Layout);
    // vLayout->addWidget(param2_label);
    // vLayout->addWidget(p2Layout);
    // vLayout->addWidget(camera_label);
    // vLayout->addWidget(near_label);
    // vLayout->addWidget(nearLayout);
    // vLayout->addWidget(far_label);
    // vLayout->addWidget(farLayout);

    // From old Project 6
    // vLayout->addWidget(filters_label);
    // vLayout->addWidget(filter1);
    // vLayout->addWidget(filter2);

    // Extra Credit:
    // vLayout->addWidget(ec_label);
    // vLayout->addWidget(ec1);
    // vLayout->addWidget(ec2);
    // vLayout->addWidget(ec3);
    // vLayout->addWidget(ec4);

    depthView = new QCheckBox();
    depthView->setText(QStringLiteral("Depth Buffer View"));
    vLayout->addWidget(depthView);
    postProcessView = new QCheckBox();
    postProcessView->setText(QStringLiteral("Post Processing View"));
    vLayout->addWidget(postProcessView);
    colorGradingView = new QCheckBox();
    colorGradingView->setText(QStringLiteral("Color Grading View"));
    vLayout->addWidget(colorGradingView);
    gradingTimeSlider = new QSlider(Qt::Horizontal);
    gradingTimeSlider->setRange(0, 100);
    gradingTimeSlider->setSingleStep(1);
    gradingTimeSlider->setValue(static_cast<int>(settings.gradingTime * 100));
    vLayout->addWidget(new QLabel("Grading Time"));
    vLayout->addWidget(gradingTimeSlider);
    hdrView = new QCheckBox("Enable HDR");
    hdrView->setChecked(settings.enableHDR);
    vLayout->addWidget(hdrView);
    exposureSlider = new QSlider(Qt::Horizontal);
    exposureSlider->setRange(10, 300);
    exposureSlider->setValue(static_cast<int>(settings.exposure * 100));
    vLayout->addWidget(new QLabel("Exposure"));
    vLayout->addWidget(exposureSlider);
    bloomView = new QCheckBox("Bloom");
    bloomView->setChecked(settings.enableBloom);
    vLayout->addWidget(bloomView);
    QLabel *bloomIntensityLabel = new QLabel("Bloom Intensity");
    bloomIntensitySlider = new QSlider(Qt::Horizontal);
    bloomIntensitySlider->setRange(0, 300);
    bloomIntensitySlider->setValue(static_cast<int>(settings.bloomIntensity * 100));
    QLabel *bloomThresholdLabel = new QLabel("Bloom Threshold");
    bloomThresholdSlider = new QSlider(Qt::Horizontal);
    bloomThresholdSlider->setRange(0, 200);
    bloomThresholdSlider->setValue(static_cast<int>(settings.bloomThreshold * 100));
    vLayout->addWidget(bloomView);
    vLayout->addWidget(bloomIntensityLabel);
    vLayout->addWidget(bloomIntensitySlider);
    vLayout->addWidget(bloomThresholdLabel);
    vLayout->addWidget(bloomThresholdSlider);

    shadowsBox = new QCheckBox("Shadow Mapping");
    shadowResBox = new QComboBox();
    for (int r : {256, 512, 1024, 2048, 4096}) shadowResBox->addItem(QString::number(r), r);
    shadowResBox->setCurrentIndex(3);   // 2048
    shadowBiasBox = new QDoubleSpinBox();
    shadowBiasBox->setDecimals(4);
    shadowBiasBox->setRange(0.0, 0.1);
    shadowBiasBox->setSingleStep(0.0005);
    shadowBiasBox->setValue(settings.shadowBias);
    showShadowMapBox = new QCheckBox("Show Shadow Map");
    softModeBox = new QComboBox();
    softModeBox->addItems({"Hard", "PCF", "PCSS"});
    pcfRadiusBox = new QSpinBox();
    pcfRadiusBox->setRange(0, 5);
    pcfRadiusBox->setValue(settings.pcfRadius);
    lightSizeBox = new QDoubleSpinBox();
    lightSizeBox->setDecimals(3);
    lightSizeBox->setRange(0.001, 0.1);
    lightSizeBox->setSingleStep(0.002);
    lightSizeBox->setValue(settings.lightSize);
    frameTimeBox = new QCheckBox("Print frame time (console)");

    vLayout->addWidget(shadowsBox);
    vLayout->addWidget(new QLabel("Shadow map resolution:"));
    vLayout->addWidget(shadowResBox);
    vLayout->addWidget(new QLabel("Shadow bias:"));
    vLayout->addWidget(shadowBiasBox);
    vLayout->addWidget(showShadowMapBox);
    vLayout->addWidget(new QLabel("Soft shadows:"));
    vLayout->addWidget(softModeBox);
    vLayout->addWidget(new QLabel("PCF radius (kernel = 2r+1):"));
    vLayout->addWidget(pcfRadiusBox);
    vLayout->addWidget(new QLabel("PCSS light size:"));
    vLayout->addWidget(lightSizeBox);
    vLayout->addWidget(frameTimeBox);

    // BRYCE FOG????
    fogBox = new QCheckBox("Fog");
    fogModeBox = new QComboBox();
    fogModeBox->addItems({"Linear", "Exponential", "Exponential squared"});
    fogStartBox = new QDoubleSpinBox();
    fogStartBox->setRange(0.0, 100.0);
    fogStartBox->setSingleStep(0.5);
    fogStartBox->setValue(settings.fogStart);
    fogEndBox = new QDoubleSpinBox();
    fogEndBox->setRange(0.0, 100.0);
    fogEndBox->setSingleStep(0.5);
    fogEndBox->setValue(settings.fogEnd);
    fogDensityBox = new QDoubleSpinBox();
    fogDensityBox->setDecimals(3);
    fogDensityBox->setRange(0.0, 5.0);
    fogDensityBox->setSingleStep(0.05);
    fogDensityBox->setValue(settings.fogDensity);

    vLayout->addWidget(fogBox);
    vLayout->addWidget(new QLabel("Fog type:"));
    vLayout->addWidget(fogModeBox);
    vLayout->addWidget(new QLabel("Fog start / end (linear):"));
    vLayout->addWidget(fogStartBox);
    vLayout->addWidget(fogEndBox);
    vLayout->addWidget(new QLabel("Fog density (exponential):"));
    vLayout->addWidget(fogDensityBox);

    connectUIElements();

    // Set default values of 5 for tesselation parameters
    onValChangeP1(10);
    onValChangeP2(10);

    // Set default values for near and far planes
    onValChangeNearBox(0.5f);
    onValChangeFarBox(300.f);
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    // From old Project 6
    //connectPerPixelFilter();
    //connectKernelBasedFilter();
    connectUploadFile();
    connectSaveImage();
    connectParam1();
    connectParam2();
    connectNear();
    connectFar();
    connectExtraCredit();
    connectFinalProject();
}


// From old Project 6
// void MainWindow::connectPerPixelFilter() {
//     connect(filter1, &QCheckBox::clicked, this, &MainWindow::onPerPixelFilter);
// }
// void MainWindow::connectKernelBasedFilter() {
//     connect(filter2, &QCheckBox::clicked, this, &MainWindow::onKernelBasedFilter);
// }

void MainWindow::connectUploadFile() {
    connect(uploadFile, &QPushButton::clicked, this, &MainWindow::onUploadFile);
}

void MainWindow::connectSaveImage() {
    connect(saveImage, &QPushButton::clicked, this, &MainWindow::onSaveImage);
}

void MainWindow::connectParam1() {
    connect(p1Slider, &QSlider::valueChanged, this, &MainWindow::onValChangeP1);
    connect(p1Box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, &MainWindow::onValChangeP1);
}

void MainWindow::connectParam2() {
    connect(p2Slider, &QSlider::valueChanged, this, &MainWindow::onValChangeP2);
    connect(p2Box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, &MainWindow::onValChangeP2);
}

void MainWindow::connectNear() {
    connect(nearSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeNearSlider);
    connect(nearBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onValChangeNearBox);
}

void MainWindow::connectFar() {
    connect(farSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeFarSlider);
    connect(farBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onValChangeFarBox);
}

void MainWindow::connectExtraCredit() {
    connect(ec1, &QCheckBox::clicked, this, &MainWindow::onExtraCredit1);
    connect(ec2, &QCheckBox::clicked, this, &MainWindow::onExtraCredit2);
    connect(ec3, &QCheckBox::clicked, this, &MainWindow::onExtraCredit3);
    connect(ec4, &QCheckBox::clicked, this, &MainWindow::onExtraCredit4);
}

// From old Project 6
// void MainWindow::onPerPixelFilter() {
//     settings.perPixelFilter = !settings.perPixelFilter;
//     realtime->settingsChanged();
// }
// void MainWindow::onKernelBasedFilter() {
//     settings.kernelBasedFilter = !settings.kernelBasedFilter;
//     realtime->settingsChanged();
// }

void MainWindow::onUploadFile() {
    // Get abs path of scene file
    QString configFilePath = QFileDialog::getOpenFileName(this, tr("Upload File"),
                                                          QDir::currentPath()
                                                              .append(QDir::separator())
                                                              .append("scenefiles")
                                                              .append(QDir::separator())
                                                              .append("realtime")
                                                              .append(QDir::separator())
                                                              .append("required"), tr("Scene Files (*.json)"));
    if (configFilePath.isNull()) {
        std::cout << "Failed to load null scenefile." << std::endl;
        return;
    }

    settings.sceneFilePath = configFilePath.toStdString();

    std::cout << "Loaded scenefile: \"" << configFilePath.toStdString() << "\"." << std::endl;

    realtime->sceneChanged();
    syncToggles();
}

void MainWindow::onSaveImage() {
    if (settings.sceneFilePath.empty()) {
        std::cout << "No scene file loaded." << std::endl;
        return;
    }
    std::string sceneName = settings.sceneFilePath.substr(0, settings.sceneFilePath.find_last_of("."));
    sceneName = sceneName.substr(sceneName.find_last_of("/")+1);
    QString filePath = QFileDialog::getSaveFileName(this, tr("Save Image"),
                                                    QDir::currentPath()
                                                        .append(QDir::separator())
                                                        .append("student_outputs")
                                                        .append(QDir::separator())
                                                        .append("realtime")
                                                        .append(QDir::separator())
                                                        .append("required")
                                                        .append(QDir::separator())
                                                        .append(sceneName), tr("Image Files (*.png)"));
    std::cout << "Saving image to: \"" << filePath.toStdString() << "\"." << std::endl;
    realtime->saveViewportImage(filePath.toStdString());
}

void MainWindow::onValChangeP1(int newValue) {
    p1Slider->setValue(newValue);
    p1Box->setValue(newValue);
    settings.shapeParameter1 = p1Slider->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeP2(int newValue) {
    p2Slider->setValue(newValue);
    p2Box->setValue(newValue);
    settings.shapeParameter2 = p2Slider->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeNearSlider(int newValue) {
    //nearSlider->setValue(newValue);
    nearBox->setValue(newValue/100.f);
    settings.nearPlane = nearBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeFarSlider(int newValue) {
    //farSlider->setValue(newValue);
    farBox->setValue(newValue/100.f);
    settings.farPlane = farBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeNearBox(double newValue) {
    nearSlider->setValue(int(newValue*100.f));
    //nearBox->setValue(newValue);
    settings.nearPlane = nearBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeFarBox(double newValue) {
    farSlider->setValue(int(newValue*100.f));
    //farBox->setValue(newValue);
    settings.farPlane = farBox->value();
    realtime->settingsChanged();
}

// Extra Credit:

void MainWindow::onExtraCredit1() {
    settings.extraCredit1 = !settings.extraCredit1;
    realtime->settingsChanged();
}

void MainWindow::onExtraCredit2() {
    settings.extraCredit2 = !settings.extraCredit2;
    realtime->settingsChanged();
}

void MainWindow::onExtraCredit3() {
    settings.extraCredit3 = !settings.extraCredit3;
    realtime->settingsChanged();
}

void MainWindow::onExtraCredit4() {
    settings.extraCredit4 = !settings.extraCredit4;
    realtime->settingsChanged();
}

void MainWindow::connectFinalProject() {
    connect(depthView, &QCheckBox::clicked, this, &MainWindow::onDepthView);
    connect(postProcessView, &QCheckBox::clicked, this, &MainWindow::onPostProcessView);


    auto changed = [this] { realtime->settingsChanged(); };
    connect(normalMapBox, &QCheckBox::clicked, this, [=] (bool on) {settings.normalMapping = on; changed(); });
    connect(instancingBox, &QCheckBox::clicked, this, [=] (bool on) { realtime->setInstancing(on); changed(); });
    connect(treesBox, &QCheckBox:: clicked, this, [=] (bool on) { realtime->setLSystemTrees (on); });
    connect(pathPlayBox, &QCheckBox:: clicked, this, [=] (bool on) {
        realtime->setCameraPathPlaying(on);
        syncToggles();
    });
    connect(pathRestartButton, &QPushButton::clicked, this, [=] {
        realtime->restartCameraPath();
        syncToggles();
    });
    connect(shadowsBox, &QCheckBox::clicked, this, [=](bool on) { settings.shadowsEnabled = on; changed(); });
    connect(shadowResBox, &QComboBox::currentIndexChanged, this, [=](int) {
        settings.shadowMapResolution = shadowResBox->currentData().toInt(); changed(); });
    connect(shadowBiasBox, &QDoubleSpinBox::valueChanged, this, [=](double v) { settings.shadowBias = float(v); changed(); });
    connect(showShadowMapBox, &QCheckBox::clicked, this, [=](bool on) { settings.showShadowMap = on; changed(); });
    connect(softModeBox, &QComboBox::currentIndexChanged, this, [=](int i) { settings.softShadowMode = i; changed(); });
    connect(pcfRadiusBox, &QSpinBox::valueChanged, this, [=](int r) { settings.pcfRadius = r; changed(); });
    connect(lightSizeBox, &QDoubleSpinBox::valueChanged, this, [=](double v) { settings.lightSize = float(v); changed(); });
    connect(frameTimeBox, &QCheckBox::clicked, this, [=](bool on) { settings.printFrameTime = on; changed(); });
    connect(colorGradingView, &QCheckBox::clicked, this, &MainWindow::onColorGradingView);
    connect(gradingTimeSlider, &QSlider::valueChanged, this, &MainWindow::onGradingTimeChanged);
    connect(hdrView, &QCheckBox::clicked, this, &MainWindow::onHDRView);
    connect(exposureSlider, &QSlider::valueChanged, this, &MainWindow::onExposureChanged);
    connect(bloomView, &QCheckBox::clicked, this, &MainWindow::onBloomView);
    connect(bloomIntensitySlider, &QSlider::valueChanged, this, &MainWindow::onBloomIntensityChanged);
    connect(bloomThresholdSlider, &QSlider::valueChanged, this, &MainWindow::onBloomThresholdChanged);

    //SPOOKY FOG BRYCE
    connect(fogBox, &QCheckBox::clicked, this, [=](bool on) { settings.fogEnabled = on; changed(); });
    connect(fogModeBox, &QComboBox::currentIndexChanged, this, [=](int i) { settings.fogMode = i; changed(); });
    connect(fogStartBox, &QDoubleSpinBox::valueChanged, this, [=](double v) { settings.fogStart = float(v); changed(); });
    connect(fogEndBox, &QDoubleSpinBox::valueChanged, this, [=](double v) { settings.fogEnd = float(v); changed(); });
    connect(fogDensityBox, &QDoubleSpinBox::valueChanged, this, [=](double v) { settings.fogDensity = float(v); changed(); });


    // PARTICLES BRYCE
    connect(particlesBox, &QCheckBox::clicked, this, [=](bool on) { settings.particlesEnabled = on; changed(); });
    //END PARTICLES
}

void MainWindow::onDepthView() {
    settings.showDepth = depthView->isChecked();
    realtime->settingsChanged();
}
void MainWindow::onPostProcessView(){
    settings.enablePostProcess = postProcessView->isChecked();
    realtime->settingsChanged();
}
void MainWindow::onColorGradingView() {
    settings.enableColorGrading = colorGradingView->isChecked();
    realtime->settingsChanged();
}
void MainWindow::onGradingTimeChanged(int value) {
    settings.gradingTime = value / 100.f;
    realtime->settingsChanged();
}
void MainWindow::onHDRView()
{
    settings.enableHDR = hdrView->isChecked();
    realtime->settingsChanged();
}

void MainWindow::onExposureChanged(int value)
{
    settings.exposure = value / 100.0f;
    realtime->settingsChanged();
}
void MainWindow::onBloomView()
{
    settings.enableBloom = bloomView->isChecked();
    realtime->settingsChanged();
}

void MainWindow::onBloomIntensityChanged(int value)
{
    settings.bloomIntensity = value / 100.f;
    realtime->settingsChanged();
}

void MainWindow::onBloomThresholdChanged(int value)
{
    settings.bloomThreshold = value / 100.f;
    realtime->settingsChanged();
}

void MainWindow:: syncToggles() {
    normalMapBox->setChecked(settings.normalMapping);
    instancingBox->setChecked(settings.instancing);
    treesBox->setChecked(settings.lsystemTrees);
    pathPlayBox->setChecked(realtime->isCameraPathPlaying());
}