#pragma once

#include <QMainWindow>
#include <QCheckBox>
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
    void captureTests(const QString &directory);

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

    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    // From old Project 6
    // QCheckBox *filter1;
    // QCheckBox *filter2;

    QCheckBox *pathPlay;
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

    //proj 6
    QCheckBox *depthCheckBox;
    QCheckBox *fogCheckBox;
    QDoubleSpinBox *fogEndBox;
    QDoubleSpinBox *fogStartBox;
    QCheckBox *shadowMapCheckBox;
    void connectFog();
    void connectShadowMap();

    QCheckBox *shadowsCheckBox;
    void connectShadows();

    void connectDepth();

    QCheckBox *bloomCheckBox;
    QDoubleSpinBox *bloomStrengthBox;
    QCheckBox *deferredCheckBox;
    void connectBloom();
    void connectDeferred();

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

    //proj 6
    void onDepthChanged(bool checked);
    void onFogChanged(bool checked);
    void onFogEndChanged(double newValue);
    void onFogStartChanged(double newValue);
    void onShadowMapChanged(bool checked);

    void onShadowsChanged(bool checked);

    void onBloomChanged(bool checked);
    void onBloomStrengthChanged(double newValue);
    void onDeferredChanged(bool checked);
};
