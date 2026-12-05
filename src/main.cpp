#include "mainwindow.h"

#include <QApplication>
#include <QScreen>
#include <iostream>
#include <QSettings>
#include <QTimer>
#include <QSurfaceFormat>

int main(int argc, char *argv[]) {
    QSurfaceFormat fmt;
    fmt.setVersion(4, 1);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication a(argc, argv);

    QCoreApplication::setApplicationName("Project 6: Neon City Gear Up");
    QCoreApplication::setOrganizationName("CS 1230");
    QCoreApplication::setApplicationVersion(QT_VERSION_STR);


    MainWindow w;
    w.initialize();
    w.resize(1280, 850);
    w.show();

    // optional capture mode for the test cases in submission-gearup.md
    const QStringList args = a.arguments();
    int captureIndex = args.indexOf("--capture-tests");
    if (captureIndex >= 0 && captureIndex + 1 < args.size()) {
        QString directory = args[captureIndex+1];
        QTimer::singleShot(1200, &w, [&w,&a,directory] {
            try {
                w.captureTests(directory);
                a.exit(0);
            } catch (const std::exception &e) {
                std::cerr << e.what() << std::endl;
                a.exit(1);
            }
        });
    }

    int return_val = a.exec();
    w.finish();
    return return_val;
}
