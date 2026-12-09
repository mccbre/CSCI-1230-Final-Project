#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QComboBox>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include "realtime.h"
#include "utils/aspectratiowidget/aspectratiowidget.hpp"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    void initialize();
    void finish();

private:
    void connectUIElements();
    void connectParam1();
    void connectParam2();
    void connectNear();
    void connectFar();

    // From old Project 6
    // void connectPerPixelFilter();
    // void connectKernelBasedFilter();

    void connectUploadFile();
    void connectSaveImage();
    void connectExtraCredit();

    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    // From old Project 6
    // QCheckBox *filter1;
    // QCheckBox *filter2;

    QPushButton *uploadFile;
    QPushButton *saveImage;
    QSlider *p1Slider;
    QSlider *p2Slider;
    QSpinBox *p1Box;
    QSpinBox *p2Box;
    QSlider *nearSlider;
    QSlider *farSlider;
    QDoubleSpinBox *nearBox;
    QDoubleSpinBox *farBox;
    QCheckBox *shadowsBox;
    QComboBox *shadowResBox;
    QDoubleSpinBox *shadowBiasBox;
    QCheckBox *showShadowMapBox;
    QComboBox *softModeBox;
    QSpinBox *pcfRadiusBox;
    QDoubleSpinBox *lightSizeBox;
    QCheckBox *frameTimeBox;

    QCheckBox *normalMapBox;
    QCheckBox *instancingBox;
    QCheckBox *treesBox;
    QCheckBox *pathPlayBox;
    QPushButton *pathRestartButton;
    void syncToggles();

    // Bryce FOG
    QCheckBox *fogBox;
    QComboBox *fogModeBox;
    QDoubleSpinBox *fogStartBox;
    QDoubleSpinBox *fogEndBox;
    QDoubleSpinBox *fogDensityBox;

    // Bryce Particles
    QCheckBox *particlesBox;
    // end of Bryce

    // Extra Credit:
    QCheckBox *ec1;
    QCheckBox *ec2;
    QCheckBox *ec3;
    QCheckBox *ec4;

    QCheckBox *depthView;
    QCheckBox *postProcessView;
    QCheckBox *colorGradingView;
    QSlider *gradingTimeSlider;
    QCheckBox *hdrView;
    QSlider *exposureSlider;
    QCheckBox *bloomView;
    QSlider *bloomIntensitySlider;
    QSlider *bloomThresholdSlider;
    void connectFinalProject();

private slots:
    // From old Project 6
    // void onPerPixelFilter();
    // void onKernelBasedFilter();

    void onUploadFile();
    void onSaveImage();
    void onValChangeP1(int newValue);
    void onValChangeP2(int newValue);
    void onValChangeNearSlider(int newValue);
    void onValChangeFarSlider(int newValue);
    void onValChangeNearBox(double newValue);
    void onValChangeFarBox(double newValue);

    // Extra Credit:
    void onExtraCredit1();
    void onExtraCredit2();
    void onExtraCredit3();
    void onExtraCredit4();

    void onDepthView();
    void onPostProcessView();
    void onColorGradingView();
    void onGradingTimeChanged(int value);
    void onHDRView();
    void onExposureChanged(int value);
    void onBloomView();
    void onBloomIntensityChanged(int value);
    void onBloomThresholdChanged(int value);
};
