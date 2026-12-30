#pragma once

#include <QKeySequence>
#include <QList>
#include <QMetaType>
#include <QString>
#include "../Common/IClipboardModule.h"

enum CompletionAction {
    CA_ShowResult = 0,
    CA_CopyToClipboard = 1,
    CA_Paste = 2
};

struct ActionSet {
    QString actionSetId;
    QString name;
    QKeySequence customShortcut;
    bool isCustomShortcutGlobal = false;
    bool isAutoCopy = false;
    bool isCaptureScreen = false;
    bool isCaptureCopy = false;
    int completionAction = CA_ShowResult;
    bool autoClose = false;
    bool startHidden = false;
    QList<ModuleActionInstance> actions;
};

Q_DECLARE_METATYPE(ActionSet)

