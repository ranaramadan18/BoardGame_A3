// main.cpp - Qt Widgets entry point (no console I/O, no Win32 entry point from the original repo).
#include "MainWindow.h"

#include <QApplication>
#include <QtGlobal>

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);  // always on in Qt 6
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Board Game Suite"));

    MainWindow window;  // stack-allocated: all child widgets are released with it
    window.show();
    return app.exec();
}
