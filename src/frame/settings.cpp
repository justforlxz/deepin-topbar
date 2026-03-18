#include "settings.h"
#include <qsettingbackend.h>

#include <QStandardPaths>
#include <QApplication>
#include <QDebug>
#include <QFileInfo>
#include <QDateTime>
#include <QSettings>

using namespace dtb;

static Settings * _settings = nullptr;

Settings &Settings::InStance()
{
    if (!_settings) {
        _settings = new Settings;
    }

    return *_settings;
}

Settings::Settings(QObject *parent)
    : QObject(parent)
{
    m_configPath = QString("%1/%2/%3/config.conf")
            .arg(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation))
            .arg(qApp->organizationName())
            .arg(qApp->applicationName());
    qDebug() << "configPath" << m_configPath;
    auto backend = new DTK_CORE_NAMESPACE::QSettingBackend(m_configPath);

    m_settings = DTK_CORE_NAMESPACE::DSettings::fromJsonFile(":/settings.json");
    m_settings->setBackend(backend);

    connect(m_settings, &DTK_CORE_NAMESPACE::DSettings::valueChanged, this, &Settings::valueChanged);

    m_fileWatcher = new QFileSystemWatcher(this);

    qDebug() << "Adding config file to file watcher:" << m_configPath;

    bool watchResult = m_fileWatcher->addPath(m_configPath);
    qDebug() << "File watcher add result:" << watchResult;
    qDebug() << "File watcher files:" << m_fileWatcher->files();

    QFileInfo fileInfo(m_configPath);
    m_lastModified = fileInfo.lastModified();
    qDebug() << "Initial file modified time:" << m_lastModified;

    connect(m_fileWatcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        QFileInfo fileInfo(path);
        QDateTime newModified = fileInfo.lastModified();

        qDebug() << "!!! File watcher triggered for:" << path;
        qDebug() << "!!! New modified:" << newModified;
        qDebug() << "!!! Last modified:" << m_lastModified;

        if (newModified != m_lastModified) {
            m_lastModified = newModified;
            qDebug() << "!!! Config file was modified externally, triggering reload";

            qDebug() << "!!! Forcing DSettings to read from backend";
            m_settings->sync();

            qDebug() << "!!! Reading configuration file and verifying values";

            QSettings fileSettings(path, QSettings::IniFormat);
            qDebug() << "!!! File settings keys:" << fileSettings.allKeys();

            QList<QString> moduleKeys = {
                "base.Module.Indicator", "base.Module.Network", "base.Module.Notify",
                "base.Module.Power", "base.Module.Search", "base.Module.Sound",
                "base.Module.System-tray", "base.Module.SystemInfo", "base.Module.Time"
            };

            bool settingsChanged = false;

            for (const QString &key : moduleKeys) {
                QString fullKey = key + "/value";

                if (fileSettings.contains(fullKey)) {
                    QVariant fileValue = fileSettings.value(fullKey);
                    qDebug() << "!!! File value for" << fullKey << "=" << fileValue << fileValue.type();

                    QVariant dsettingsValue = m_settings->value(key);
                    qDebug() << "!!! DSettings value:" << key << "=" << dsettingsValue << dsettingsValue.type();

                    bool fileBoolValue = (fileValue.toString().toLower() == "true");
                    bool dsettingsBoolValue = dsettingsValue.toBool();

                    qDebug() << "!!! File bool:" << fileBoolValue << "DSettings bool:" << dsettingsBoolValue;

                    if (dsettingsBoolValue != fileBoolValue) {
                        qDebug() << "!!! VALUES DON'T MATCH! Forcing update:" << key << dsettingsBoolValue << "=>" << fileBoolValue;

                        m_settings->setOption(key, fileBoolValue);

                        m_settings->sync();

                        QVariant newValue = m_settings->value(key);
                        qDebug() << "!!! DSettings value after update:" << key << "=" << newValue << newValue.type() << newValue.toBool();

                        settingsChanged = true;
                    } else {
                        qDebug() << "!!! Values already match:" << key;
                    }
                } else {
                    qDebug() << "!!! Key not found in file:" << fullKey;
                }
            }

            qDebug() << "!!! Settings changed:" << settingsChanged;

            if (settingsChanged) {
                qDebug() << "!!! Delaying reload to let DSettings process changes";
                
                QTimer::singleShot(1000, [this, path]() {
                    qDebug() << "!!! Final reload triggered after delay";
                    qDebug() << "!!! Re-adding file watcher because it may have been lost";
                    
                    m_fileWatcher->removePath(path);
                    m_fileWatcher->addPath(path);
                    qDebug() << "!!! File watcher files:" << m_fileWatcher->files();
                    
                    emit settingsFileChanged();
                });
            } else {
                qDebug() << "!!! No setting changes detected";
                
                qDebug() << "!!! Re-adding file watcher anyway";
                m_fileWatcher->removePath(path);
                m_fileWatcher->addPath(path);
            }
        } else {
            qDebug() << "!!! File modified time is the same";
        }
    });

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(300);

    connect(m_debounceTimer, &QTimer::timeout, this, [this]() {
        qDebug() << "Reloading settings from file";
        m_settings->sync();
    });
}
