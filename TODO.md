# ClipboardAssistant 架構改善 TODO

## 第一階段：Bug 修復、生命週期與記憶體洩漏（高優先）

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
- [x] **程式關閉時安全停止 Pipeline 與清理模組**（`ClipboardAssistant/ClipboardAssistant.cpp`）
  - 在 `ClipboardAssistant::~ClipboardAssistant()` 卸載 plugin loader 前，先停止所有執行中的 `PipelineExecutor` 並等待非同步模組 `abort()` / cleanup 完成，避免已關閉視窗或卸載中模組仍收到回呼。
- [x] **舊版模組設定遷移**
  - 在升級／啟動流程中，自動將舊的 host 管理模組設定從 `Modules/{module->name()}/Global` 遷移到 `Modules/{module->id()}/Global`。
- [x] **強化匯入 ActionSet 的驗證**
  - 檢查缺少欄位、參數型別不正確、模組不相容與快捷鍵重複等情況。
- [x] **補齊外部外掛載入診斷資訊**
  - 記錄並顯示更完整的診斷資訊，包括預期 API 版本、實際回報版本與完整 `QPluginLoader` error 內容。

---

## 第二階段：核心解耦、模組介面與驗證（中優先）

- [x] **`PipelineExecutor` 與主視窗解耦**（`ClipboardAssistant/PipelineExecutor.h`、`ClipboardAssistant/PipelineExecutor.cpp`）
  - 移除 `#include "ui_ClipboardAssistant.h"` 與 `friend class` 依賴。
  - 改以 Qt Signal/Slot 回報步驟開始、文字區塊、錯誤與完成狀態，由 `ClipboardAssistant` 負責更新 UI，讓執行引擎可獨立測試。
- [x] **抽離 `ActionSet` 資料模型與 `ActionSetRepository`**
  - 將 `ActionSetInfo` 從 `ClipboardAssistant` 與 UI 元件指標（`QPushButton` / `QLabel`）中分離。
  - 統一 `QSettings` 讀寫與 JSON 匯入／匯出的序列化邏輯（單一 `toJson()` / `fromJson()`，或考慮直接以 JSON 儲存設定）。
- [x] **抽離共用 `ParameterFormWidget` 與拆離 `Setting` 持久化邏輯**
  - 整合 `ClipboardAssistant/Setting.cpp` 與 `ClipboardAssistant/ActionSetSettings.cpp` 中重複的 `ParameterType` 表單建構與讀值邏輯。
  - 補齊 `Setting.cpp` 對 `ParameterType::File` 與 `ParameterType::Directory` 的支援。
  - 將 `Setting` 的 UI 建構與持久化邏輯拆開，降低建構子複雜度並讓外掛診斷更容易擴充。
- [x] **整合 AI 外掛共用帳號管理與統一設定流程**（`OpenAIAssistant/OpenAISettings.*`、`GemmiAssistant/GemmiSettings.*`）
  - 減少兩者在帳號 CRUD、UI、`QSettings` 讀寫與 fallback `QInputDialog` 上的重複程式碼。
  - 統一外掛設定流程，減少 host-managed 設定與 plugin 自有進階對話框的分裂。
- [x] **帳號選擇改用穩定 Account ID**
  - 評估將動作集內的帳號參數改存穩定的 account ID 而非顯示名稱，避免帳號改名後既有 ActionSet 失效。
- [x] **解除外掛對宿主 `QSettings` 路徑的硬編碼相依**
  - 目前外掛直接寫死 `QSettings("Heresy", "ClipboardAssistant")`，建議改由宿主透過 `IClipboardModule` 注入設定命名空間或設定介面。
- [x] **強化 `ModuleInfo` 中繼資料與擁有權模型**（`Common/IClipboardModule.h`）
  - 新增快取中繼資料（例如 `moduleId`、`displayName`、`version` 與標準化來源資訊），避免每次都直接讀取 live module instance。
  - 將 `isInternal` 改為更清楚的擁有權模型，例如 `enum class ModuleOwnership { HostOwned, LoaderOwned }`。
- [x] **步驟相容性與輸入驗證**
  - 在 `ActionSetSettings` 儲存前與 Pipeline 執行前，依 `supportedInputs()` 與 `supportedOutputs()` 檢查步驟鏈相容性，並阻擋非法參數值或必填欄位空值。
- [x] **對齊 `supportedInputs()` 與實際實作**
  - 特別是檢查並對齊 `OpenAIAssistant` 與 `GemmiAssistant` 宣告的 `File` 輸入支援與實際處理邏輯。
- [x] **明確化 `PipelineExecutor` 混合資料傳遞規則**
  - 改善混合 mime data、累積串流文字與步驟間非文字輸出時的傳遞規則。
- [x] **強化隱藏執行 UX**
  - 改善 `startHidden`、`autoClose` 與 copy/paste 完成模式交互時的進度、取消與完成體驗。

---

## 第三階段：拆分主類別、安全性、介面擴充與工程化

### 拆分 `ClipboardAssistant`（God Object）
- [x] 拆出 `ModuleManager`：負責內建與 DLL 模組的 discovery、載入、查詢、診斷與卸載，讓 `ClipboardAssistant` 不再直接掌管外掛生命週期。
- [x] 拆出 `HotkeyManager` / `InputSimulator`：封裝 Win32 `RegisterHotKey`、`WM_HOTKEY` 與 `SendInput`。
- [x] 拆出 `ScreenCaptureService`：將 `SnippetOverlay` 與多螢幕截圖邏輯獨立成檔案。

### 安全性改善
- [ ] **API Key 加密儲存**（`OpenAIAssistant`、`GemmiAssistant`）
  - 抽離平台無關的 `ISecretStore` 介面（由宿主注入給外掛使用），避免外掛直接相依平台 API 或明文寫入 Registry。
  - 優先評估跨平台方案 `qtkeychain`（自動對應 Windows Credential Manager / macOS Keychain / Linux Secret Service）；若暫維持純 Windows `.vcxproj` 零額外相依，可先以 DPAPI（`CryptProtectData` / `CryptUnprotectData`）或 Windows Credential Manager 實作後端，日後再切換為 `qtkeychain`。
  - 讀取帳號時支援自動遷移舊的明文 `Key` 至 `ISecretStore` 並清除舊明文欄位。
- [x] **修正外部程式呼叫的指令注入風險**（`ClipboardAssistant/ExternalAppAssistant.cpp`）
  - 改用 `QProcess::start(exe, argsList)` 或提供 stdin 傳入內容，避免 `startCommand(exe + " " + argsStr)` 字串拼接帶來的參數注入與路徑含空白失敗問題。
- [x] **強化 JavaScript 執行隔離與逾時保護**（`ScriptAssistant/ScriptAssistant.cpp`）
  - 每次執行使用獨立 `QJSEngine` 或隔離作用域，避免前一次腳本的全域變數殘留。
  - 加入執行逾時保護，避免無窮迴圈卡死主執行緒 UI。
- [ ] **剪貼簿 HTML 外部圖片下載改為可選設定**（`ClipboardAssistant/ClipboardAssistant.cpp`）
  - `processHtmlImages()` 目前會自動請求 HTML 中所有 `<img src="http...">`，建議新增開關避免觸發追蹤像素或非預期的外部連線。

### 熱鍵與單實例改善
- [x] **改進全域熱鍵解析與衝突提示**（`ClipboardAssistant/HotkeyManager.cpp`、`ClipboardAssistant/ClipboardAssistant.cpp`）
  - 改以 `QKeyCombination` 對應 Windows `VK_*` 虛擬鍵碼，取代字串 `split("+")` 解析。
  - 恢復已被註解的熱鍵衝突提示訊息。
- [x] **改進單實例視窗喚醒機制**（`ClipboardAssistant/main.cpp`）
  - 改用 `QLocalServer` / `QLocalSocket` 通知既有實例顯示視窗，避免 `FindWindowW(NULL, L"ClipboardAssistant")` 在語系切換後失效。

### 模組介面與開發體驗（低優先）
- [ ] **擴充 `IModuleCallback`**
  - 支援結構化進度、狀態／警告訊息與更豐富的非文字結果（亦可支援 `AcpAssistant` 顯示思考／工具狀態）。
- [ ] **為 `ParameterDefinition` 加入 helper builder / factory function**
  - 減少長串 aggregate initializer，提高可讀性。
- [ ] **在設定詳細頁明確顯示 API 版本與模組版本**
  - 同時標示 `apiVersion` 與 `module version`，方便排查相容性問題。

### 建置與測試
- [x] **集中管理版本號**：將分散在 `ClipboardAssistant.rc` 與各模組 `version()` 的版本字串統一至共用標頭（如 `Common/Version.h`），並在 `main.cpp` 呼叫 `app.setApplicationVersion()`。
- [x] **補齊方案建置相依**（`ClipboardAssistant.slnx`）
  - 為 `ClipboardAssistant` 補上對 `GemmiAssistant` 的 `BuildDependency`。
- [ ] **抽離 Core 靜態函式庫並建立單元測試**
  - 將核心邏輯（`PipelineExecutor`、`ActionSetRepository`、`RegExAssistant`、`ScriptAssistant`）獨立成靜態函式庫，並撰寫 Qt Test / GoogleTest 涵蓋：
    - 動態參數 UI 產生（`Decimal`、進階設定區塊、失敗模組顯示）
    - ActionSet 匯入／匯出、排序持久化與快捷鍵註冊更新
    - `PipelineExecutor` 多步驟串接與取消流程

---

## 第四階段：新功能擴充（`AcpAssistant`）

透過 ACP（Agent Client Protocol）呼叫本機既有 AI Agent（如 Gemini CLI、Claude Code ACP adapter、Codex 等），免去手動管理 API Key。建議以 Qt 原生實作輕量 Client，不引入外部 C++ SDK。

- [ ] **實作輕量 Qt 原生 `AcpClient`**
  - 使用 `QProcess` + `QJsonDocument` 實作行分隔 JSON-RPC 2.0 over `stdio`。
  - 支援核心訊息：`initialize`（宣告最小 client capabilities）、`session/new`、`session/prompt`、`session/update`、`session/cancel`（對應 `abort()`）。
- [ ] **建立 `AcpAssistant` 外掛與 Agent Profile 管理**
  - 欄位包含：名稱、執行檔路徑、啟動參數（如 `--acp`）、工作目錄（預設空暫存目錄，避免誤掃專案）、權限策略。
  - 動作參數支援選擇 Agent Profile、Prompt（系統／指令提示詞）與是否保持常駐行程。
- [ ] **實作常駐子行程管理**
  - 依 Profile 懶啟動並保留常駐行程，搭配閒置逾時自動回收，降低每次熱鍵觸發的冷啟動延遲。
  - 處理 Windows `.cmd` 包裝檔、UTF-8 編碼與子行程樹清理。
- [ ] **輸出過濾與權限控制**
  - 僅將 `session/update` 中的 `agent_message_chunk` 送到 `onTextData()`，避免思考過程與工具日誌汙染剪貼簿。
  - 處理 `session/request_permission`，提供「自動拒絕（預設）」、「僅允許唯讀」、「彈窗確認」三種策略。
- [ ] **支援多模態輸入**
  - `session/prompt` 支援文字與 base64 圖片 content block（對接螢幕截圖與剪貼簿圖片）。
