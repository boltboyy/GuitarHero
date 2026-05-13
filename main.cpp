#include "mainwindow.h"
#include "splashscreen.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    SplashScreen splash;
    MainWindow   w;

    QObject::connect(&splash, &SplashScreen::finished, [&]() {
        splash.close();
        w.show();
    });

    splash.show();

    return a.exec();
}