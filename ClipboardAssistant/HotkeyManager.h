#pragma once

#include <QKeySequence>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QWidget>
#include "ActionSet.h"

class InputSimulator {
public:
    static void sendCtrlKey(char key);
    static void sendCtrlC();
    static void sendCtrlV();
    static void sendImeBreakDummyKey();
};

class HotkeyManager {
public:
    static constexpr int HOTKEY_ID_MAIN = 100;
    static constexpr int HOTKEY_ID_CAPTURE = 99;

    explicit HotkeyManager(QWidget* hostWindow);
    ~HotkeyManager();

    QStringList registerAll(const QList<ActionSet>& orderedActionSets, bool& mainHotkeyEnabledOut);
    void unregisterAll();
    bool handleNativeEvent(void* message, int& triggeredHotkeyIdOut, QString& triggeredActionSetIdOut) const;

private:
    bool registerSingleHotkey(int id, const QKeySequence& ks) const;

    QWidget* m_hostWindow = nullptr;
    QMap<int, QString> m_hotkeyMap;
    QList<int> m_registeredIds;
    int m_nextHotkeyId = 101;
};

