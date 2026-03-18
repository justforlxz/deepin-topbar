#include <DApplication>
#include <DSettingsDialog>
#include <DSettings>
#include <QSettings>
#include <QStandardPaths>
#include <QApplication>
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <QTranslator>
#include <QLocale>
#include <qsettingbackend.h>

DWIDGET_USE_NAMESPACE

DCORE_USE_NAMESPACE

int main(int argc, char *argv[])
{
    DApplication app(argc, argv);
    app.loadDXcbPlugin();

    app.setAttribute(Qt::AA_UseHighDpiPixmaps);
    app.setOrganizationName("deepin");
    app.setApplicationName("deepin-topbar-settings");

    QTranslator translator;
    QString localeName = QLocale::system().name();
    QString translationFile = "deepin-topbar_" + localeName + ".qm";
    QStringList searchPaths;
    
    searchPaths << QCoreApplication::applicationDirPath() + "/../../translations"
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
            }
        }
    }
    
    if (loaded) {
        app.installTranslator(&translator);
    }

    DSettingsDialog dialog;

    QString configPath = QString("%1/%2/%3/config.conf")
            .arg(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation))
            .arg(app.organizationName())
            .arg("deepin-topbar");

    QString settingsJsonPath = QFileInfo(__FILE__).absolutePath() + "/../../frame/settings.json";
    
    QString localeSettingsPath = QFileInfo(__FILE__).absolutePath() + "/../../frame/settings_" + localeName + ".json";
    if (QFile::exists(localeSettingsPath)) {
        settingsJsonPath = localeSettingsPath;
    }
    
    settingsJsonPath = QFileInfo(settingsJsonPath).absoluteFilePath();

    qDebug() << "Settings JSON path:" << settingsJsonPath;
    qDebug() << "File exists:" << QFileInfo(settingsJsonPath).exists();
    qDebug() << "Config path:" << configPath;

    DSettings *dsettings = DSettings::fromJsonFile(settingsJsonPath);

    auto backend = new QSettingBackend(configPath);
    dsettings->setBackend(backend);
    dialog.updateSettings(dsettings);

    dialog.show();
    int result = dialog.exec();

    qDebug() << "Dialog result:" << result;

    dsettings->sync();

    qDebug() << "Settings saved to:" << configPath;

    return 0;
}
