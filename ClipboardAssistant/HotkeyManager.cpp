#include "HotkeyManager.h"
#include <QCoreApplication>
#include <QDebug>
#include <QKeyCombination>
#include <QSettings>
#include <windows.h>

namespace {
bool translateKeySequence(const QKeySequence& ks, UINT& modifiersOut, UINT& vkOut)
{
    modifiersOut = MOD_NOREPEAT;
    vkOut = 0;

    if (ks.isEmpty()) {
        return false;
    }

    const QKeyCombination combo = ks[0];
    const Qt::KeyboardModifiers mods = combo.keyboardModifiers();
    const Qt::Key key = combo.key();

    if (mods.testFlag(Qt::ControlModifier)) modifiersOut |= MOD_CONTROL;
    if (mods.testFlag(Qt::AltModifier)) modifiersOut |= MOD_ALT;
    if (mods.testFlag(Qt::ShiftModifier)) modifiersOut |= MOD_SHIFT;
    if (mods.testFlag(Qt::MetaModifier)) modifiersOut |= MOD_WIN;

    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        vkOut = static_cast<UINT>('A' + (key - Qt::Key_A));
        return true;
    }
    if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        if (mods.testFlag(Qt::KeypadModifier)) {
            vkOut = static_cast<UINT>(VK_NUMPAD0 + (key - Qt::Key_0));
        } else {
            vkOut = static_cast<UINT>('0' + (key - Qt::Key_0));
        }
        return true;
    }
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
        vkOut = static_cast<UINT>(VK_F1 + (key - Qt::Key_F1));
        return true;
    }

    switch (key) {
    case Qt::Key_Escape: vkOut = VK_ESCAPE; return true;
    case Qt::Key_Tab:
    case Qt::Key_Backtab: vkOut = VK_TAB; return true;
    case Qt::Key_Backspace: vkOut = VK_BACK; return true;
    case Qt::Key_Return:
    case Qt::Key_Enter: vkOut = VK_RETURN; return true;
    case Qt::Key_Insert: vkOut = VK_INSERT; return true;
    case Qt::Key_Delete: vkOut = VK_DELETE; return true;
    case Qt::Key_Pause: vkOut = VK_PAUSE; return true;
    case Qt::Key_Print: vkOut = VK_SNAPSHOT; return true;
    case Qt::Key_Home: vkOut = VK_HOME; return true;
    case Qt::Key_End: vkOut = VK_END; return true;
    case Qt::Key_Left: vkOut = VK_LEFT; return true;
    case Qt::Key_Up: vkOut = VK_UP; return true;
    case Qt::Key_Right: vkOut = VK_RIGHT; return true;
    case Qt::Key_Down: vkOut = VK_DOWN; return true;
    case Qt::Key_PageUp: vkOut = VK_PRIOR; return true;
    case Qt::Key_PageDown: vkOut = VK_NEXT; return true;
    case Qt::Key_Space: vkOut = VK_SPACE; return true;
    case Qt::Key_VolumeUp: vkOut = VK_VOLUME_UP; return true;
    case Qt::Key_VolumeDown: vkOut = VK_VOLUME_DOWN; return true;
    case Qt::Key_VolumeMute: vkOut = VK_VOLUME_MUTE; return true;
    case Qt::Key_MediaPlay: vkOut = VK_MEDIA_PLAY_PAUSE; return true;
    case Qt::Key_MediaStop: vkOut = VK_MEDIA_STOP; return true;
    case Qt::Key_MediaPrevious: vkOut = VK_MEDIA_PREV_TRACK; return true;
    case Qt::Key_MediaNext: vkOut = VK_MEDIA_NEXT_TRACK; return true;
    default: break;
    }

    // Fallback for printable ASCII punctuation/symbols using active keyboard layout.
    if (key >= 0x21 && key <= 0x7E) {
        const SHORT mapped = VkKeyScanW(static_cast<wchar_t>(key));
        if (mapped != -1) {
            vkOut = static_cast<UINT>(LOBYTE(mapped));
            return vkOut != 0;
        }
    }

    return false;
}
}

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

    UINT modifiers = 0;
    UINT vk = 0;
    if (!translateKeySequence(ks, modifiers, vk)) {
        qWarning() << "Unsupported global hotkey sequence:" << ks.toString(QKeySequence::PortableText);
        return false;
    }

    const HWND hwnd = reinterpret_cast<HWND>(m_hostWindow->winId());
    if (RegisterHotKey(hwnd, id, modifiers, vk)) {
        const_cast<HotkeyManager*>(this)->m_registeredIds.append(id);
        return true;
    }

    qWarning() << "Failed to register global hotkey:" << ks.toString(QKeySequence::PortableText)
               << "| id:" << id
               << "| winError:" << GetLastError();
    return false;
}

void HotkeyManager::unregisterAll()
{
    if (!m_hostWindow) {
        m_registeredIds.clear();
        return;
    }
    const HWND hwnd = reinterpret_cast<HWND>(m_hostWindow->winId());
    for (int id : m_registeredIds) {
        UnregisterHotKey(hwnd, id);
    }
    m_registeredIds.clear();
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

