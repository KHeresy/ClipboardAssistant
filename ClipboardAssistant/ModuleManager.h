#pragma once

#include <QList>
#include <QMap>
#include <QObject>
#include <QVariantMap>
#include "../Common/IClipboardModule.h"

class QPluginLoader;
class RegExAssistant;
class ExternalAppAssistant;
class TextInputAssistant;

class ModuleManager : public QObject {
    Q_OBJECT
public:
    explicit ModuleManager(QObject* parent = nullptr);
    ~ModuleManager() override;

    void loadAll();
    void abortAll();
    void unloadAll();

    const QList<ModuleInfo>& modules() const { return m_modules; }
    const QMap<QString, QVariantMap>& globalSettings() const { return m_globalSettingsMap; }
    IClipboardModule* findById(const QString& moduleId) const;

private:
    QList<ModuleInfo> m_modules;
    QList<QPluginLoader*> m_pluginLoaders;
    QMap<QString, QVariantMap> m_globalSettingsMap;
    RegExAssistant* m_regexAssistant = nullptr;
    ExternalAppAssistant* m_externalAppAssistant = nullptr;
    TextInputAssistant* m_textInputAssistant = nullptr;
};

