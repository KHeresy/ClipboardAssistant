#include "HotkeyManager.h"
#include <QCoreApplication>
#include <QSettings>
#include <windows.h>

void InputSimulator::sendCtrlKey(char key)
{
    INPUT inputs[10];
    ZeroMemory(inputs, sizeof(inputs));
    int n = 0;
    auto rel = [&](WORD v) {
        inputs[n].type = INPUT_KEYBOARD;
        inputs[n].ki.wVk = v;
        inputs[n++].ki.dwFlags = KEYEVENTF_KEYUP;
    };
    rel(VK_CONTROL);
    rel(VK_MENU);
    rel(VK_SHIFT);
    rel(VK_LWIN);
    inputs[n].type = INPUT_KEYBOARD;
    inputs[n++].ki.wVk = VK_CONTROL;
    inputs[n].type = INPUT_KEYBOARD;
    inputs[n++].ki.wVk = static_cast<WORD>(key);
    inputs[n].type = INPUT_KEYBOARD;
    inputs[n].ki.wVk = static_cast<WORD>(key);
    inputs[n++].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[n].type = INPUT_KEYBOARD;
    inputs[n].ki.wVk = VK_CONTROL;
    inputs[n++].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(n, inputs, sizeof(INPUT));
}

void InputSimulator::sendCtrlC() { sendCtrlKey('C'); }
void InputSimulator::sendCtrlV() { sendCtrlKey('V'); }

void InputSimulator::sendImeBreakDummyKey()
{
    // Send a dummy key event to prevent IME switching (e.g. Ctrl+Shift)
    // by breaking the "only modifiers pressed" sequence.
    INPUT input[2] = {};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = 0xFF; // Unassigned key
    input[0].ki.dwFlags = 0;
    input[1].type = INPUT_KEYBOARD;
    input[1].ki.wVk = 0xFF;
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, input, sizeof(INPUT));
}

HotkeyManager::HotkeyManager(QWidget* hostWindow)
    : m_hostWindow(hostWindow)
{
}

HotkeyManager::~HotkeyManager()
{
    unregisterAll();
}

QStringList HotkeyManager::registerAll(const QList<ActionSet>& orderedActionSets, bool& mainHotkeyEnabledOut)
{
    unregisterAll();

    QSettings s(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    QStringList failedHotkeys;

    mainHotkeyEnabledOut = s.value("EnableGlobalHotkey", true).toBool();
    if (mainHotkeyEnabledOut) {
        const QKeySequence ks(s.value("GlobalHotkey", "Ctrl+Alt+V").toString());
        if (!registerSingleHotkey(HOTKEY_ID_MAIN, ks)) {
            failedHotkeys << QCoreApplication::translate("ClipboardAssistant", "Main Window: %1").arg(ks.toString());
        }
    }

    if (s.value("EnableCaptureHotkey", true).toBool()) {
        const QKeySequence ks(s.value("CaptureHotkey", "Ctrl+Alt+S").toString());
        if (!registerSingleHotkey(HOTKEY_ID_CAPTURE, ks)) {
            failedHotkeys << QCoreApplication::translate("ClipboardAssistant", "Screen Capture: %1").arg(ks.toString());
        }
    }

    m_hotkeyMap.clear();
    m_nextHotkeyId = 101;
    for (const ActionSet& info : orderedActionSets) {
        if (!info.customShortcut.isEmpty() && info.isCustomShortcutGlobal) {
            const int id = m_nextHotkeyId++;
            if (!registerSingleHotkey(id, info.customShortcut)) {
                failedHotkeys << QCoreApplication::translate("ClipboardAssistant", "Action '%1': %2")
                                     .arg(info.name, info.customShortcut.toString());
            }
            m_hotkeyMap.insert(id, info.actionSetId);
        }
    }

    return failedHotkeys;
}

bool HotkeyManager::registerSingleHotkey(int id, const QKeySequence& ks) const
{
    if (!m_hostWindow) return false;
    if (ks.isEmpty()) return true;

    const QString ksStr = ks.toString(QKeySequence::PortableText);
    UINT m = 0;
    if (ksStr.contains("Ctrl")) m |= MOD_CONTROL;
    if (ksStr.contains("Alt")) m |= MOD_ALT;
    if (ksStr.contains("Shift")) m |= MOD_SHIFT;
    if (ksStr.contains("Meta")) m |= MOD_WIN;
    m |= 0x4000; // MOD_NOREPEAT

    int k = 0;
    const QStringList p = ksStr.split("+");
    if (!p.isEmpty()) {
        const QString kp = p.last();
        if (kp.length() == 1) {
            k = kp.at(0).toUpper().unicode();
        } else if (kp.startsWith("F")) {
            bool ok = false;
            const int f = kp.mid(1).toInt(&ok);
            if (ok && f >= 1 && f <= 12) k = VK_F1 + (f - 1);
        } else if (kp == "Ins") k = VK_INSERT;
        else if (kp == "Del") k = VK_DELETE;
        else if (kp == "Home") k = VK_HOME;
        else if (kp == "End") k = VK_END;
        else if (kp == "Space") k = VK_SPACE;
        else if (kp == "Tab") k = VK_TAB;
    }

    if (k != 0) {
        return RegisterHotKey(reinterpret_cast<HWND>(m_hostWindow->winId()), id, m, k);
    }
    return false;
}

void HotkeyManager::unregisterAll()
{
    if (!m_hostWindow) return;
    const HWND hwnd = reinterpret_cast<HWND>(m_hostWindow->winId());
    for (int i = HOTKEY_ID_CAPTURE; i < m_nextHotkeyId + 20; ++i) {
        UnregisterHotKey(hwnd, i);
    }
}

bool HotkeyManager::handleNativeEvent(void* message, int& triggeredHotkeyIdOut, QString& triggeredActionSetIdOut) const
{
    MSG* msg = static_cast<MSG*>(message);
    if (!msg || msg->message != WM_HOTKEY) {
        return false;
    }

    InputSimulator::sendImeBreakDummyKey();

    triggeredHotkeyIdOut = static_cast<int>(msg->wParam);
    if (triggeredHotkeyIdOut == HOTKEY_ID_MAIN || triggeredHotkeyIdOut == HOTKEY_ID_CAPTURE) {
        triggeredActionSetIdOut.clear();
        return true;
    }
    if (m_hotkeyMap.contains(triggeredHotkeyIdOut)) {
        triggeredActionSetIdOut = m_hotkeyMap.value(triggeredHotkeyIdOut);
        return true;
    }
    return false;
}

