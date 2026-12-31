#include "ModuleManager.h"
#include "RegExAssistant.h"
#include "ExternalAppAssistant.h"
#include "TextInputAssistant.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QPluginLoader>
#include <QSettings>

ModuleManager::ModuleManager(QObject* parent)
    : QObject(parent)
{
}

ModuleManager::~ModuleManager()
{
    unloadAll();
}

void ModuleManager::abortAll()
{
    for (const auto& info : m_modules) {
        if (info.module) {
            info.module->abort();
        }
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void ModuleManager::unloadAll()
{
    abortAll();
    m_modules.clear();
    m_globalSettingsMap.clear();

    delete m_regexAssistant;
    m_regexAssistant = nullptr;
    delete m_externalAppAssistant;
    m_externalAppAssistant = nullptr;
    delete m_textInputAssistant;
    m_textInputAssistant = nullptr;

    for (QPluginLoader* loader : m_pluginLoaders) {
        if (!loader) continue;
        loader->unload();
        delete loader;
    }
    m_pluginLoaders.clear();
}

void ModuleManager::loadAll()
{
    unloadAll();

    ModuleHostContext hostContext;
    hostContext.settingsOrganization = QCoreApplication::organizationName();
    hostContext.settingsApplication = QCoreApplication::applicationName();

    auto addBuiltInModule = [this, &hostContext](IClipboardModule* mod) {
        mod->setHostContext(hostContext);
        ModuleInfo info;
        info.module = mod;
        info.ownership = ModuleOwnership::HostOwned;
        info.moduleId = mod->id();
        info.displayName = mod->name();
        info.version = mod->version();
        info.filePath = tr("Built-in");
        info.sourceDescription = tr("<i>Built-in Module</i>");
        m_modules.append(info);
    };

    m_regexAssistant = new RegExAssistant(this);
    addBuiltInModule(m_regexAssistant);
    m_externalAppAssistant = new ExternalAppAssistant(this);
    addBuiltInModule(m_externalAppAssistant);
    m_textInputAssistant = new TextInputAssistant(this);
    addBuiltInModule(m_textInputAssistant);

    // Load external modules (DLLs)
    QDir dir(QCoreApplication::applicationDirPath() + "/modules");
    for (const QString& f : dir.entryList({"*.dll"}, QDir::Files)) {
        const QString fullPath = dir.absoluteFilePath(f);
        QPluginLoader* loader = new QPluginLoader(fullPath);
        QObject* p = loader->instance();
        if (p) {
            IClipboardModule* iM = qobject_cast<IClipboardModule*>(p);
            if (iM && iM->apiVersion() == IClipboardModuleApiVersion) {
                iM->setHostContext(hostContext);
                m_pluginLoaders.append(loader);
                ModuleInfo info;
                info.module = iM;
                info.ownership = ModuleOwnership::LoaderOwned;
                info.moduleId = iM->id();
                info.displayName = iM->name();
                info.version = iM->version();
                info.filePath = f;
                info.sourceDescription = tr("<i>External Module: %1</i>").arg(f);
                info.loader = loader;
                info.expectedApiVersion = IClipboardModuleApiVersion;
                info.reportedApiVersion = iM->apiVersion();
                m_modules.append(info);
            } else {
                const int reportedVersion = iM ? iM->apiVersion() : -1;
                const QString loaderErr = loader->errorString();
                const QString error = iM
                    ? tr("API version mismatch. Host expects %1, plugin reports %2.").arg(IClipboardModuleApiVersion).arg(reportedVersion)
                    : tr("Plugin does not implement the required IClipboardModule interface.");
                qWarning() << "Failed to load module:" << fullPath
                           << "| reason:" << error
                           << "| expectedApi:" << IClipboardModuleApiVersion
                           << "| reportedApi:" << reportedVersion
                           << "| loaderError:" << loaderErr;
                ModuleInfo info;
                info.ownership = ModuleOwnership::LoaderOwned;
                info.filePath = f;
                info.loadError = error;
                info.loadFailed = true;
                info.expectedApiVersion = IClipboardModuleApiVersion;
                info.reportedApiVersion = reportedVersion;
                info.loaderError = loaderErr;
                m_modules.append(info);
                loader->unload();
                delete loader;
            }
        } else {
            const QString loaderErr = loader->errorString();
            qWarning() << "Failed to load module:" << fullPath
                       << "| expectedApi:" << IClipboardModuleApiVersion
                       << "| loaderError:" << loaderErr;
            ModuleInfo info;
            info.ownership = ModuleOwnership::LoaderOwned;
            info.filePath = f;
            info.loadError = loaderErr;
            info.loadFailed = true;
            info.expectedApiVersion = IClipboardModuleApiVersion;
            info.reportedApiVersion = -1;
            info.loaderError = loaderErr;
            m_modules.append(info);
            delete loader;
        }
    }

    QSettings s(hostContext.settingsOrganization, hostContext.settingsApplication);
    for (const auto& info : m_modules) {
        if (!info.module) continue;
        const QString newGroup = "Modules/" + info.moduleId + "/Global";
        const QString legacyGroup = "Modules/" + info.displayName + "/Global";
        if (newGroup != legacyGroup) {
            s.beginGroup(newGroup);
            const bool hasNewKeys = !s.childKeys().isEmpty();
            s.endGroup();

            if (!hasNewKeys) {
                s.beginGroup(legacyGroup);
                const QStringList legacyKeys = s.childKeys();
                QVariantMap legacyValues;
                for (const QString& key : legacyKeys) {
                    legacyValues.insert(key, s.value(key));
                }
                s.endGroup();

                if (!legacyValues.isEmpty()) {
                    s.beginGroup(newGroup);
                    for (auto it = legacyValues.cbegin(); it != legacyValues.cend(); ++it) {
                        s.setValue(it.key(), it.value());
                    }
                    s.endGroup();
                    s.remove(legacyGroup);
                }
            }
        }

        s.beginGroup(newGroup);
        QVariantMap globalParams;
        for (const auto& def : info.module->globalParameterDefinitions()) {
            globalParams[def.id] = s.value(def.id, def.defaultValue);
        }
        m_globalSettingsMap[info.moduleId] = globalParams;
        s.endGroup();
    }
}

IClipboardModule* ModuleManager::findById(const QString& moduleId) const
{
    for (const auto& info : m_modules) {
        if (info.module && info.moduleId == moduleId) {
            return info.module;
        }
    }
    return nullptr;
}

