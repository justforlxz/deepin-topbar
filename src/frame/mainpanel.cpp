#include "mainpanel.h"
#include <DSettingsDialog>

#include "../modules/account/accountplugin.h"
#include "../modules/indicator/indicatorplugin.h"
#include "../modules/network/networkplugin.h"
#include "../modules/power/powerplugin.h"
#include "../modules/sound/soundplugin.h"
#include "../modules/timewidget/datetimeplugin.h"
#include "../modules/system-tray/systemtrayplugin.h"
#include "../modules/systeminfo/systeminfoplugin.h"
#include "../modules/notify/notifyplugin.h"
#include "../modules/search/searchmodule.h"

#include "item/pluginsitem.h"
#include "frame/utils/global.h"
#include "settings.h"

#include <QPainter>
#include <QPen>
#include <QKeyEvent>
#include <QEvent>
#include <QProcess>
#include <QSettings>
#include <QFileInfo>
#include <QCoreApplication>

DWIDGET_USE_NAMESPACE

using namespace dtb;

MainPanel::MainPanel(QWidget *parent)
    : QWidget(parent)
    , m_settings(&Settings::InStance())
    , m_mainFrame(parent)
{
    initUI();
    initConnect();

    reload();
}

void MainPanel::initUI()
{
    setWindowFlags(Qt::WindowDoesNotAcceptFocus);
    setAttribute(Qt::WA_TranslucentBackground);

    m_mainLayout = new QHBoxLayout;

    m_mainLayout->setMargin(0);
    m_mainLayout->setSpacing(3);
    m_mainLayout->setContentsMargins(5, 0, 5, 1);

    setLayout(m_mainLayout);
}

void MainPanel::initConnect()
{
    connect(m_settings, &Settings::valueChanged, this, [=] (const QString &key, const QVariant &value) {
        qDebug() << "Settings changed:" << key << value;

        if (key == "base.base_setting.enable_dock") {
            QSettings setting("deepin", "dde-dock");
            setting.beginGroup("tray");
            setting.setValue("enable", value.toBool());
        }

        QTimer::singleShot(300, this, &MainPanel::reload);
    });

    connect(m_settings, &Settings::settingsFileChanged, this, [=]() {
        qDebug() << "Settings file changed externally, synchronizing DSettings";

        m_settings->settings()->sync();

        QTimer::singleShot(300, this, &MainPanel::reload);
    });
}

void MainPanel::addItem(PluginsItemInterface * const module, const QString &itemKey)
{
    // check

    if (m_moduleMap.contains(module))
        if (m_moduleMap[module].contains(itemKey))
            return;

    PluginsItem *item = new PluginsItem(module, itemKey);

    m_moduleMap[module][itemKey] = item;

    m_mainLayout->addWidget(item);
}

void MainPanel::removeItem(PluginsItemInterface * const module, const QString &itemKey)
{
    if (!m_moduleMap.contains(module))
        return;

    PluginsItem * item = m_moduleMap[module][itemKey];

    if (!item)
        return;

    m_mainLayout->removeWidget(item);

    m_moduleMap[module].remove(itemKey);

    item->deleteLater();
}

bool MainPanel::saveConfig(const QString &itemKey, const QJsonObject &json)
{
    const QString &configFile = QStandardPaths::standardLocations(QStandardPaths::ConfigLocation).first() + "/deepin-topbar/" + itemKey + "/config.json";

    QFileInfo info(configFile);

    QDir dir(info.path());
    if (!dir.exists())
        dir.mkpath(info.path());

    QFile file(configFile);
    if (file.exists() && file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(QJsonDocument(json).toJson());
        file.close();
        return true;
    }

    file.setFileName(configFile);
    if (file.open(QIODevice::ReadWrite | QIODevice::Text)) {
        QTextStream out(&file);
        out << QJsonDocument(json).toJson();
        out.flush();
        file.close();
        return true;
    }

    return false;
}

const QJsonObject MainPanel::loadConfig(const QString &itemKey)
{
    const QString &configFile = QStandardPaths::standardLocations(QStandardPaths::ConfigLocation).first() + "/deepin-topbar/" + itemKey +"/config.json";

    QFile file(configFile);

    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QJsonDocument::fromJson(file.readAll()).object();
    else
        return QJsonObject();
}

void MainPanel::loadModules()
{
    // indicator is special
    loadModule(new indicator::IndicatorPlugin);

    //Stretch
    m_mainLayout->addStretch();

    loadModule(new systeminfo::SystemInfoPlugin);

    loadModule(new systemtray::SystemTrayPlugin);

    loadModule(new sound::SoundPlugin);

#ifdef QT_DEBUG
    loadModule(new network::NetworkPlugin);
#endif

    loadModule(new search::SearchModule);

    loadModule(new power::PowerPlugin);

    loadModule(new datetime::DateTimePlugin);

    loadModule(new notify::NotifyPlugin);
}

void MainPanel::loadModule(PluginsItemInterface * const module)
{
    QString key = QString("base.Module.%1").arg(module->pluginName());
    bool shouldLoad = m_settings->settings()->value(key).toBool();

    qDebug() << "Loading module:" << module->pluginName() << "Key:" << key << "Should load:" << shouldLoad;

    if (!shouldLoad) {
        qDebug() << "Skipping module:" << module->pluginName();
        delete module;
        return;
    }

    // init
    module->init(this);
}

void MainPanel::reload()
{
    qDebug() << "=== Starting reload process ===";

    qDebug() << "Syncing DSettings before reload";
    m_settings->settings()->sync();

    for (int i = 0; i != m_moduleMap.size(); i++) {
        PluginsItemInterface *inter = m_moduleMap.keys().at(i);

        QMap<QString, PluginsItem*> map = m_moduleMap[inter];

        for (PluginsItem * item : map.values()) {
            item->deleteLater();
        }

        delete inter;
    }

    m_moduleMap.clear();

    QLayoutItem* item;
    while ( ( item = m_mainLayout->takeAt( 0 ) ) != NULL )
    {
        delete item->widget();
        delete item;
    }

    loadModules();

    qDebug() << "=== Reload process completed ===";
}

void MainPanel::hidePopupWindow()
{
    for (int i = 0; i != m_moduleMap.size(); i++) {
        PluginsItemInterface *inter = m_moduleMap.keys().at(i);

        QMap<QString, PluginsItem*> map = m_moduleMap[inter];

        for (PluginsItem * item : map.values()) {
            item->hidePopupWindow();
        }
    }
}

void MainPanel::showSettingDialog()
{
    QString programPath = QCoreApplication::applicationDirPath() + "/deepin-topbar-settings";
    QString buildPath = "/home/pifw/Desktop/deepin-topbar/Build/src/tools/topbar-settings/deepin-topbar-settings";

    QString pathToUse = QFileInfo::exists(programPath) ? programPath : buildPath;

    qDebug() << "Opening settings program:" << pathToUse;
    QProcess::startDetached(pathToUse);
}
