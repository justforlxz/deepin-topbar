#include <DApplication>
#include <QCoreApplication>
#include <QTranslator>
#include <QLocale>
#include <QString>
#include <QStringList>
#include <QFile>
#include <QDebug>

#include "dbusservice.h"
#include "mainframe.h"

DWIDGET_USE_NAMESPACE

int main(int argc, char *argv[])
{
    if (QString(getenv("XDG_CURRENT_DESKTOP")) != QStringLiteral("Deepin")) {
        qDebug() << "I only run the Deepin Desktop!";
        return -1;
    }

    DApplication::loadDXcbPlugin();
    DApplication a(argc, argv);

    if (a.setSingleInstance("deepin-topbar")) {
        a.setApplicationName("deepin-topbar");
        a.setOrganizationName("deepin");

        QTranslator translator;
        QString localeName = QLocale::system().name();
        QString translationFile = "deepin-topbar_" + localeName + ".qm";
        QStringList searchPaths;
        
        searchPaths << QCoreApplication::applicationDirPath() + "/../translations"
                    << QCoreApplication::applicationDirPath() + "/translations"
                    << "/usr/share/deepin-topbar/translations";
        
        bool loaded = false;
        for (const QString &path : searchPaths) {
            QString fullPath = path + "/" + translationFile;
            if (QFile::exists(fullPath)) {
                if (translator.load(fullPath)) {
                    qDebug() << "Loaded translation:" << fullPath;
                    loaded = true;
                    break;
                } else {
                    qWarning() << "Failed to load translation:" << fullPath;
                }
            }
        }
        
        if (!loaded) {
            qWarning() << "Translation file not found for locale:" << localeName;
        }
        
        a.installTranslator(&translator);

        MainFrame *mainFrame = new MainFrame;

        DBusService *dbus = new DBusService(mainFrame);
        Q_UNUSED(dbus);

        QDBusConnection::sessionBus().registerService("com.deepin.dde.topbar");
        QDBusConnection::sessionBus().registerObject("/com/deepin/dde/topbar",
                                                     "com.deepin.dde.topbar", mainFrame);

        return a.exec();
    }
    return 0;
}
