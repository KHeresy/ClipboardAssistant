# ClipboardAssistant 架構改善 TODO

本清單整理自專案架構檢查結果，依風險與優先度分為三個階段，方便逐步追蹤與重構。

---

## 第一階段：Bug 修復與記憶體洩漏（高優先）

- [x] **修復串流模組多步驟串接遺失輸出**（`ClipboardAssistant/PipelineExecutor.cpp`）
  - `onTextData()` 目前只在 `isFinal == true` 時累積 `m_accumulatedText`，導致如 `OpenAIAssistant` 等串流輸出（逐塊 `isFinal == false`、最後才送出空字串 `isFinal == true`）的後續步驟收不到前一步結果。
- [x] **補上 `initialData` 空指標檢查與檔案清單複製**（`ClipboardAssistant/PipelineExecutor.cpp`）
  - 建構子應檢查 `initialData` 是否為 `nullptr`（剪貼簿有時會回傳空指標）。
  - 補上複製 `urls()`，避免 `IClipboardModule::File` 類型在 Pipeline 傳遞中遺失。
- [x] **修正 `PipelineExecutor` 記憶體洩漏**（`ClipboardAssistant/PipelineExecutor.cpp`）
  - `~PipelineExecutor()` 未釋放 `m_nextData`。
  - 呼叫 `stop()` 取消流程時未安排 `deleteLater()`，導致實例洩漏。
- [x] **修復外掛載入失敗時的空指標當機**（`ClipboardAssistant/ActionSetSettings.cpp`）
  - `loadParamsForAction()` 遍歷 `m_modules` 時補上 `if (!info.module) continue;` 空指標防護。
- [x] **修正 `loadModules()` 重複執行與匯入狀態更新**（`ClipboardAssistant/ClipboardAssistant.cpp`）
  - 重載模組時釋放舊的內建助手實例（如 `RegExAssistant`、`ExternalAppAssistant`、`TextInputAssistant`）。
  - 在 `qDeleteAll(m_pluginLoaders)` 前先呼叫 `loader->unload()`。
  - 在匯入動作集後補上 `updateButtonsState()`。
- [x] **修正 `OpenAIAssistant` 緩衝區記憶體洩漏**（`OpenAIAssistant/OpenAIAssistant.cpp`）
  - `process()` 中動態配置的 `QByteArray* buf` 僅在 `finished` lambda 內 `delete`，若中途呼叫 `abort()` 斷開訊號連線會造成洩漏；建議改用智慧指標（如 `std::shared_ptr<QByteArray>`）或成員變數管理。
- [x] **移除未使用的 `ModuleCallback` 死碼**（`ClipboardAssistant/ClipboardAssistant.h`、`ClipboardAssistant/ClipboardAssistant.cpp`）
  - 該類別已不再被使用，應予清除以簡化介面。
- [x] **修正孤立的 `QT_END_NAMESPACE` 巨集**（`Common/IClipboardModule.h`、`ClipboardAssistant/ClipboardAssistant.h`）
  - 補上對應的 `QT_BEGIN_NAMESPACE` 或移除多餘的 `QT_END_NAMESPACE`。

---

## 第二階段：核心解耦與消除重複（中優先）

- [ ] **`PipelineExecutor` 與主視窗解耦**（`ClipboardAssistant/PipelineExecutor.h`、`ClipboardAssistant/PipelineExecutor.cpp`）
  - 移除 `#include "ui_ClipboardAssistant.h"` 與 `friend class` 依賴。
  - 改以 Qt Signal/Slot 回報步驟開始、文字區塊、錯誤與完成狀態，由 `ClipboardAssistant` 負責更新 UI，讓執行引擎可獨立測試。
- [ ] **抽離 `ActionSet` 資料模型與 `ActionSetRepository`**
  - 將 `ActionSetInfo` 從 `ClipboardAssistant` 與 UI 元件指標（`QPushButton` / `QLabel`）中分離。
  - 統一 `QSettings` 讀寫與 JSON 匯入／匯出的序列化邏輯（單一 `toJson()` / `fromJson()`，或考慮直接以 JSON 儲存設定）。
- [ ] **抽離共用 `ParameterFormWidget`**
  - 整合 `ClipboardAssistant/Setting.cpp` 與 `ClipboardAssistant/ActionSetSettings.cpp` 中重複的 `ParameterType` 表單建構與讀值邏輯。
  - 補齊 `Setting.cpp` 對 `ParameterType::File` 與 `ParameterType::Directory` 的支援。
- [ ] **整合 AI 外掛共用帳號管理**（`OpenAIAssistant/OpenAISettings.*`、`GemmiAssistant/GemmiSettings.*`）
  - 減少兩者在帳號 CRUD、UI、`QSettings` 讀寫與 fallback `QInputDialog` 上的重複程式碼。
- [ ] **解除外掛對宿主 `QSettings` 路徑的硬編碼相依**
  - 目前外掛直接寫死 `QSettings("Heresy", "ClipboardAssistant")`，建議改由宿主透過 `IClipboardModule` 注入設定命名空間或設定介面。

---

## 第三階段：拆分主類別、安全性與工程化改善

### 拆分 `ClipboardAssistant`（God Object）
- [ ] 拆出 `ModuleManager`：負責內建與 DLL 模組的載入、查詢與卸載。
- [ ] 拆出 `HotkeyManager` / `InputSimulator`：封裝 Win32 `RegisterHotKey`、`WM_HOTKEY` 與 `SendInput`。
- [ ] 拆出 `ScreenCaptureService`：將 `SnippetOverlay` 與多螢幕截圖邏輯獨立成檔案。

### 安全性改善
- [ ] **API Key 加密儲存**（`OpenAIAssistant`、`GemmiAssistant`）
  - Windows 平台改用 DPAPI（`CryptProtectData` / `CryptUnprotectData`）或 Windows Credential Manager，避免明文寫入 Registry。
- [ ] **修正外部程式呼叫的指令注入風險**（`ClipboardAssistant/ExternalAppAssistant.cpp`）
  - 改用 `QProcess::start(exe, argsList)` 或提供 stdin 傳入內容，避免 `startCommand(exe + " " + argsStr)` 字串拼接帶來的參數注入與路徑含空白失敗問題。
- [ ] **強化 JavaScript 執行隔離與逾時保護**（`ScriptAssistant/ScriptAssistant.cpp`）
  - 每次執行使用獨立 `QJSEngine` 或隔離作用域，避免前一次腳本的全域變數殘留。
  - 加入執行逾時保護，避免無窮迴圈卡死主執行緒 UI。
- [ ] **剪貼簿 HTML 外部圖片下載改為可選設定**（`ClipboardAssistant/ClipboardAssistant.cpp`）
  - `processHtmlImages()` 目前會自動請求 HTML 中所有 `<img src="http...">`，建議新增開關避免觸發追蹤像素或非預期的外部連線。

### 熱鍵與單實例改善
- [ ] **改進全域熱鍵解析與衝突提示**（`ClipboardAssistant/ClipboardAssistant.cpp`）
  - 改以 `QKeyCombination` 對應 Windows `VK_*` 虛擬鍵碼，取代字串 `split("+")` 解析。
  - 恢復已被註解的熱鍵衝突提示訊息。
- [ ] **改進單實例視窗喚醒機制**（`ClipboardAssistant/main.cpp`）
  - 改用 `QLocalServer` / `QLocalSocket` 通知既有實例顯示視窗，避免 `FindWindowW(NULL, L"ClipboardAssistant")` 在語系切換後失效。

### 建置與測試
- [x] **集中管理版本號**：將分散在 `ClipboardAssistant.rc` 與各模組 `version()` 的版本字串統一至共用標頭（如 `Common/Version.h`），並在 `main.cpp` 呼叫 `app.setApplicationVersion()`。
- [ ] **補齊方案建置相依**（`ClipboardAssistant.slnx`）
  - 為 `ClipboardAssistant` 補上對 `GemmiAssistant` 的 `BuildDependency`。
- [ ] **抽離 Core 靜態函式庫並建立單元測試**
  - 將核心邏輯（`PipelineExecutor`、`ActionSetRepository`、`RegExAssistant`、`ScriptAssistant`）獨立成靜態函式庫，並撰寫 Qt Test / GoogleTest 涵蓋主要流程與回歸測試。

