#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QGroupBox>
#include <iostream>
#include <QScrollArea>
#include <QComboBox>

void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout; // horizontal alignment
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical alignment
    vLayout->setAlignment(Qt::AlignTop);
    auto sidebar = new QWidget;
    sidebar->setLayout(vLayout);
    auto sidebarScroll = new QScrollArea;
    sidebarScroll->setWidget(sidebar);
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setMinimumWidth(275);
    sidebarScroll->setMaximumWidth(310);
    hLayout->addWidget(sidebarScroll);
    hLayout->addWidget(aspectRatioWidget, 1);
    this->setLayout(hLayout);

    // Create labels in sidebox
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    QLabel *tesselation_label = new QLabel(); // Parameters label
    tesselation_label->setText("Tesselation");
    tesselation_label->setFont(font);
    QLabel *camera_label = new QLabel(); // Camera label
    camera_label->setText("Camera");
    camera_label->setFont(font);

    // From old Project 6
    // QLabel *filters_label = new QLabel(); // Filters label
    // filters_label->setText("Filters");
    // filters_label->setFont(font);

    QLabel *ec_label = new QLabel(); // Extra Credit label
    ec_label->setText("Project 6");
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

    //proj 6:
    depthCheckBox = new QCheckBox();
    depthCheckBox->setText(QStringLiteral("Show Depth"));
    depthCheckBox->setChecked(settings.showDepth);

    fogCheckBox = new QCheckBox();
    fogCheckBox->setText(QStringLiteral("Enable Fog"));
    fogCheckBox->setChecked(settings.enableFog);

    fogStartBox = new QDoubleSpinBox();
    fogStartBox->setPrefix(QStringLiteral("Fog start: "));
    fogStartBox->setDecimals(1);
    fogStartBox->setMinimum(0.0);
    fogStartBox->setMaximum(settings.fogEnd - 0.1);
    fogStartBox->setSingleStep(1.0);
    fogStartBox->setValue(settings.fogStart);

    fogEndBox = new QDoubleSpinBox();
    fogEndBox->setPrefix(QStringLiteral("Fog end: "));
    fogEndBox->setDecimals(1);
    fogEndBox->setMinimum(settings.fogStart + 0.1f);
    fogEndBox->setMaximum(1000.0);
    fogEndBox->setSingleStep(1.0);
    fogEndBox->setValue(settings.fogEnd);

    shadowMapCheckBox = new QCheckBox();
    shadowMapCheckBox->setText(QStringLiteral("Show Shadow Map"));
    shadowMapCheckBox->setChecked(settings.showShadowMap);

    shadowsCheckBox = new QCheckBox();
    shadowsCheckBox->setText(QStringLiteral("Enable Shadows"));
    shadowsCheckBox->setChecked(settings.enableShadows);

    bloomCheckBox = new QCheckBox();
    bloomCheckBox->setText(QStringLiteral("Bloom (neon glow)"));
    bloomCheckBox->setChecked(settings.enableBloom);

    bloomStrengthBox = new QDoubleSpinBox();
    bloomStrengthBox->setPrefix(QStringLiteral("Bloom strength: "));
    bloomStrengthBox->setDecimals(2);
    bloomStrengthBox->setMinimum(0.0);
    bloomStrengthBox->setMaximum(10.0);
    bloomStrengthBox->setSingleStep(0.25);
    bloomStrengthBox->setValue(settings.bloomStrength);

    deferredCheckBox = new QCheckBox();
    deferredCheckBox->setText(QStringLiteral("Deferred lighting"));
    deferredCheckBox->setChecked(settings.enableDeferred);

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
    farSlider->setMaximum(10000);
    farSlider->setValue(10000);

    farBox = new QDoubleSpinBox();
    farBox->setMinimum(10.f);
    farBox->setMaximum(100.f);
    farBox->setSingleStep(0.1f);
    farBox->setValue(100.f);

    // Adds the slider and number box to the parameter layouts
    lnear->addWidget(nearSlider);
    lnear->addWidget(nearBox);
    nearLayout->setLayout(lnear);

    lfar->addWidget(farSlider);
    lfar->addWidget(farBox);
    farLayout->setLayout(lfar);

    vLayout->addWidget(uploadFile);
    vLayout->addWidget(saveImage);
    vLayout->addWidget(tesselation_label);
    vLayout->addWidget(param1_label);
    vLayout->addWidget(p1Layout);
    vLayout->addWidget(param2_label);
    vLayout->addWidget(p2Layout);
    vLayout->addWidget(camera_label);
    vLayout->addWidget(near_label);
    vLayout->addWidget(nearLayout);
    vLayout->addWidget(far_label);
    vLayout->addWidget(farLayout);

    // From old Project 6
    // vLayout->addWidget(filters_label);
    // vLayout->addWidget(filter1);
    // vLayout->addWidget(filter2);

    //proj6
    vLayout->addWidget(depthCheckBox);

    vLayout->addWidget(fogCheckBox);
    vLayout->addWidget(fogStartBox);
    vLayout->addWidget(fogEndBox);
    vLayout->addWidget(shadowMapCheckBox);

    vLayout->addWidget(shadowsCheckBox);

    vLayout->addWidget(bloomCheckBox);
    vLayout->addWidget(bloomStrengthBox);
    vLayout->addWidget(deferredCheckBox);

    vLayout->addWidget(new QLabel("Post-processing"));
    auto outlinesToggle = new QCheckBox("Depth outlines");
    auto retroToggle = new QCheckBox("Pixelate + dither");
    auto gradingToggle = new QCheckBox("Color grading (LUT)");
    auto lutBox = new QComboBox();
    lutBox->addItems({"Identity", "Invert", "Grayscale", "Cyberpunk Neon"});
    auto intensity = new QSlider(Qt::Horizontal);
    intensity->setRange(0, 100);
    intensity->setValue(100);
    vLayout->addWidget(outlinesToggle);
    vLayout->addWidget(retroToggle);
    vLayout->addWidget(gradingToggle);
    vLayout->addWidget(lutBox);
    vLayout->addWidget(new QLabel("Grading intensity"));
    vLayout->addWidget(intensity);
    connect(outlinesToggle, &QCheckBox::toggled, this, [](bool v) { settings.outlines = v; });
    connect(retroToggle, &QCheckBox::toggled, this, [](bool v) { settings.retro = v; });
    connect(gradingToggle, &QCheckBox::toggled, this, [](bool v) { settings.colorGrading = v; });
    connect(lutBox, &QComboBox::currentIndexChanged, this, [](int i) { settings.lutIndex = i; });
    connect(intensity, &QSlider::valueChanged, this, [](int v) { settings.gradeIntensity = v / 100.f; });

    vLayout->addWidget(ec_label);
    auto cityButton = new QPushButton("Neon city");
    auto testButton = new QPushButton("Material test scene");
    auto resetButton = new QPushButton("Reset camera / free movement");
    auto restartButton = new QPushButton("Restart animation");
    vLayout->addWidget(cityButton);
    vLayout->addWidget(testButton);
    vLayout->addWidget(resetButton);
    vLayout->addWidget(restartButton);

    auto normalToggle = new QCheckBox("Normal mapping");
    normalToggle->setChecked(true);
    vLayout->addWidget(normalToggle);

    vLayout->addWidget(new QLabel("Normal strength"));
    auto normalStrength = new QDoubleSpinBox;
    normalStrength->setRange(0,3);
    normalStrength->setSingleStep(0.25);
    normalStrength->setValue(1);
    vLayout->addWidget(normalStrength);

    auto scrollToggle = new QCheckBox("Scrolling textures");
    scrollToggle->setChecked(true);
    vLayout->addWidget(scrollToggle);
    auto verticalToggle = new QCheckBox("Vertical scroll");
    vLayout->addWidget(verticalToggle);
    vLayout->addWidget(new QLabel("Scroll speed"));
    auto scrollSpeed = new QDoubleSpinBox;
    scrollSpeed->setRange(-3,3);
    scrollSpeed->setSingleStep(0.25);
    scrollSpeed->setValue(1);
    vLayout->addWidget(scrollSpeed);

    pathPlay = new QCheckBox("camera path");
    vLayout->addWidget(pathPlay);
    auto overheadToggle = new QCheckBox("Use overhead loop");
    vLayout->addWidget(overheadToggle);
    vLayout->addWidget(new QLabel("Path speed"));
    auto pathSpeed = new QDoubleSpinBox;
    pathSpeed->setRange(-3,3);
    pathSpeed->setSingleStep(0.25);
    pathSpeed->setValue(1);
    vLayout->addWidget(pathSpeed);

    connect(cityButton,&QPushButton::clicked,this,[this] {
        pathPlay->setChecked(false);
        pathPlay->setEnabled(true);
        realtime->loadCity();
    });
    connect(testButton,&QPushButton::clicked,this,[this] {
        pathPlay->setChecked(false);
        pathPlay->setEnabled(false);
        realtime->loadMaterialTest();
    });
    connect(resetButton,&QPushButton::clicked,this,[this] {
        pathPlay->setChecked(false);
        realtime->resetCamera();
    });
    connect(restartButton,&QPushButton::clicked,realtime,&Realtime::restartAnimation);
    connect(normalToggle,&QCheckBox::toggled,this,[this](bool v) { settings.normalMapping=v; realtime->settingsChanged(); });
    connect(normalStrength,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v) { settings.normalStrength=float(v); realtime->settingsChanged(); });
    connect(scrollToggle,&QCheckBox::toggled,this,[](bool v) { settings.scrolling=v; });
    connect(verticalToggle,&QCheckBox::toggled,this,[this](bool v) { settings.verticalScroll=v; realtime->settingsChanged(); });
    connect(scrollSpeed,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[](double v) { settings.scrollSpeed=float(v); });
    connect(pathPlay,&QCheckBox::toggled,this,[this](bool v) { settings.playPath=v; realtime->setFocus(); });
    connect(overheadToggle,&QCheckBox::toggled,this,[](bool v) { settings.overheadPath=v; });
    connect(pathSpeed,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[](double v) { settings.pathSpeed=float(v); });

    connectUIElements();

    // Set default values of 5 for tesselation parameters
    onValChangeP1(5);
    onValChangeP2(5);

    // Set default values for near and far planes
    onValChangeNearBox(0.1f);
    onValChangeFarBox(100.f);
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    connectDepth();
    connectFog();
    connectShadowMap();
    connectShadows();
    connectBloom();
    connectDeferred();
    // From old Project 6
    //connectPerPixelFilter();
    //connectKernelBasedFilter();
    connectUploadFile();
    connectSaveImage();
    connectParam1();
    connectParam2();
    connectNear();
    connectFar();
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
    pathPlay->setChecked(false);
    pathPlay->setEnabled(false);
}

void MainWindow::onSaveImage() {
    std::string sceneName = settings.sceneFilePath.substr(0, settings.sceneFilePath.find_last_of("."));
    sceneName = sceneName.substr(sceneName.find_last_of("/")+1);
    if (sceneName.empty()) sceneName = "neon_city";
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

void MainWindow::captureTests(const QString &directory) {
    realtime->captureTests(directory);
}


void MainWindow::connectDepth() {
    connect(
        depthCheckBox,
        &QCheckBox::toggled,
        this,
        &MainWindow::onDepthChanged
        );
}

void MainWindow::onDepthChanged(bool checked) {
    settings.showDepth = checked;
    realtime->settingsChanged();
}

void MainWindow::connectFog() {
    connect(
        fogCheckBox,
        &QCheckBox::toggled,
        this,
        &MainWindow::onFogChanged
        );

    connect(
        fogEndBox,
        static_cast<void(QDoubleSpinBox::*)(double)>(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onFogEndChanged
        );

    connect(
        fogStartBox,
        static_cast<void(QDoubleSpinBox::*)(double)>(
            &QDoubleSpinBox::valueChanged
            ),
        this,
        &MainWindow::onFogStartChanged
        );
}

void MainWindow::onFogChanged(bool checked) {
    settings.enableFog = checked;
    realtime->settingsChanged();
}

void MainWindow::onFogStartChanged(double newValue) {
    settings.fogStart = static_cast<float>(newValue);

    fogEndBox->setMinimum(newValue + 0.1);

    realtime->settingsChanged();
}

void MainWindow::onFogEndChanged(double newValue) {
    settings.fogEnd = static_cast<float>(newValue);

    fogStartBox->setMaximum(newValue - 0.1);

    realtime->settingsChanged();
}

void MainWindow::connectShadowMap() {
    connect(
        shadowMapCheckBox,
        &QCheckBox::toggled,
        this,
        &MainWindow::onShadowMapChanged
        );
}

void MainWindow::onShadowMapChanged(bool checked) {
    settings.showShadowMap = checked;
    realtime->settingsChanged();
}

void MainWindow::connectShadows() {
    connect(
        shadowsCheckBox,
        &QCheckBox::toggled,
        this,
        &MainWindow::onShadowsChanged
        );
}

void MainWindow::onShadowsChanged(bool checked) {
    settings.enableShadows = checked;
    realtime->settingsChanged();
}

void MainWindow::connectBloom() {
    connect(bloomCheckBox, &QCheckBox::toggled, this, &MainWindow::onBloomChanged);
    connect(
        bloomStrengthBox,
        static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
        this,
        &MainWindow::onBloomStrengthChanged
        );
}

void MainWindow::onBloomChanged(bool checked) {
    settings.enableBloom = checked;
    realtime->settingsChanged();
}

void MainWindow::onBloomStrengthChanged(double newValue) {
    settings.bloomStrength = static_cast<float>(newValue);
    realtime->settingsChanged();
}

void MainWindow::connectDeferred() {
    connect(deferredCheckBox, &QCheckBox::toggled, this, &MainWindow::onDeferredChanged);
}

void MainWindow::onDeferredChanged(bool checked) {
    settings.enableDeferred = checked;
    realtime->settingsChanged();
}