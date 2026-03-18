#ifndef SETTINGS_H
#define SETTINGS_H

#include <DSettings>
#include <QObject>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QDateTime>

namespace dtb {
class Settings : public QObject
{
    Q_OBJECT
public:
    static Settings &InStance();

    inline QPointer<DTK_CORE_NAMESPACE::DSettings> settings() { return m_settings; }

Q_SIGNALS:
    void valueChanged(const QString &key, const QVariant &value);
    void settingsFileChanged();

private:
    Settings(QObject *parent = nullptr);
    QString m_configPath;
    QPointer<DTK_CORE_NAMESPACE::DSettings> m_settings;
    QFileSystemWatcher *m_fileWatcher;
    QTimer *m_debounceTimer;
    QDateTime m_lastModified;
};
}

#endif // SETTINGS_H
