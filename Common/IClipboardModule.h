#pragma once

#include <QtPlugin>
#include <QString>
#include <QList>
#include <QKeySequence>
#include <QMimeData>
#include <QWidget>
#include <QVariant>
#include <QMap>

inline constexpr int IClipboardModuleApiVersion = 2;

enum class ParameterType {
    String,
    Text,
    Choice,
    Bool,
    Password,
    Number,
    Decimal,
    File,
    Directory
};

struct ParameterDefinition {
    QString id;
    QString name;
    ParameterType type;
    QVariant defaultValue;
    QStringList options;
    QString description;
    QVariant minimumValue;
    QVariant maximumValue;
    QVariant stepValue;
    int decimals = 4;
    bool advanced = false;
    QStringList optionValues;
};

struct ModuleHostContext {
    QString settingsOrganization;
    QString settingsApplication;
};

// Represents a single configured action instance in a pipeline
struct ModuleActionInstance {
    QString moduleId;
    QVariantMap parameters;
};

// Represents a template of an action provided by a module
struct ModuleActionTemplate {
    QString id;
    QString name;
    QVariantMap defaultParameters;
};

enum class ModuleOwnership {
    HostOwned,
    LoaderOwned
};

struct ModuleInfo {
    class IClipboardModule* module = nullptr;
    ModuleOwnership ownership = ModuleOwnership::LoaderOwned;
    QString moduleId;
    QString displayName;
    QString version;
    QString filePath;
    QString sourceDescription;
    class QPluginLoader* loader = nullptr;
    QString loadError;
    bool loadFailed = false;
    int expectedApiVersion = IClipboardModuleApiVersion;
    int reportedApiVersion = -1;
    QString loaderError;

    bool hostOwnsModule() const { return ownership == ModuleOwnership::HostOwned; }
    bool loaderOwnsModule() const { return ownership == ModuleOwnership::LoaderOwned && loader != nullptr; }
};

class IModuleCallback {
public:
    virtual ~IModuleCallback() = default;
    virtual void onTextData(const QString& text, bool isFinal) = 0;
    virtual void onMimeData(const QMimeData* data) {} // Allow passing full mime data
    virtual void onError(const QString& message) = 0;
    virtual void onFinished() = 0;
};

class IClipboardModule {
public:
    virtual ~IClipboardModule() = default;
    virtual int apiVersion() const { return IClipboardModuleApiVersion; }
    virtual void setHostContext(const ModuleHostContext& context) { Q_UNUSED(context); }
    
    virtual QString id() const = 0;
    virtual QString name() const = 0;
    virtual QString version() const = 0;
    
    // Definitions for the host to build UI
    virtual QList<ParameterDefinition> actionParameterDefinitions() const = 0;
    virtual QList<ParameterDefinition> globalParameterDefinitions() const { return {}; }

    // Templates for the "Add Step" menu
    virtual QList<ModuleActionTemplate> actionTemplates() const { return {}; }

    enum DataType { None = 0, Text = 1 << 0, Image = 1 << 1, Rtf = 1 << 2, File = 1 << 3 };
    Q_DECLARE_FLAGS(DataTypes, DataType)

    virtual DataTypes supportedInputs() const = 0;
    virtual DataTypes supportedOutputs() const = 0;
    virtual bool supportsStreaming() const { return false; }

    virtual void abort() {}
    virtual void process(const QMimeData* data, const QVariantMap& actionParams, const QVariantMap& globalParams, IModuleCallback* callback) = 0;
    
    virtual bool hasConfiguration() const { return false; }
    virtual void showConfiguration(QWidget* parent) {}
};

#define IClipboardModule_iid "org.gemini.ClipboardAssistant.IClipboardModule/1.0"
Q_DECLARE_INTERFACE(IClipboardModule, IClipboardModule_iid)
Q_DECLARE_OPERATORS_FOR_FLAGS(IClipboardModule::DataTypes)
