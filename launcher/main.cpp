#include "mainwindow.h"
#include <QApplication>
#include <QSettings>
#include <QDebug>
#include <QFileInfo>
#include <QResource>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QCoreApplication::setOrganizationName("Attorney Online");
    QCoreApplication::setOrganizationDomain("aceattorneyonline.com");
    QCoreApplication::setApplicationName("Attorney Online Launcher");
    QCoreApplication::setApplicationVersion(APP_VERSION);

    QString settingsPath = QCoreApplication::applicationDirPath();
#ifdef Q_OS_LINUX
    const QString appImage = qEnvironmentVariable("APPIMAGE");
    if (!appImage.isEmpty()) {
        settingsPath = QFileInfo(appImage).absolutePath();
        if (!QDir::setCurrent(settingsPath)) {
            qCritical() << "Unable to access AppImage directory:" << settingsPath;
            return 1;
        }
    }
#endif
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsPath);
    QDir::setSearchPaths("branding", {":/branding", ":/res"});

    const QSettings settings;
    qDebug() << "Settings:" << settings.fileName();

    MainWindow w;
    w.show();
    w.refresh();

    return a.exec();
}
