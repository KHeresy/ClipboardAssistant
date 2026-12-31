# 更新日誌（Changelog）

[English](CHANGELOG.md) | [繁體中文](CHANGELOG_TW.md)

本文件記錄專案的所有重要變更。

格式參考 [Keep a Changelog](https://keepachangelog.com/zh-TW/1.1.0/)，版本編號遵循[語意化版本 2.0.0](https://semver.org/lang/zh-TW/)。

## [0.3.2] - Unreleased

### 變更（Changed）
- 拆分 `ClipboardAssistant`（God Object），抽離出獨立服務類別：`ModuleManager`、`HotkeyManager` / `InputSimulator` 與 `ScreenCaptureService`。
- 全域熱鍵改以 `QKeyCombination` 對應 Windows `VK_*` 虛擬鍵碼（精確追蹤已註冊熱鍵 ID），並恢復熱鍵衝突時的系統匣警告提示。
- 單實例偵測與視窗喚醒機制改用 `QLocalServer` / `QLocalSocket`（`UserAccessOption`），取代原本的 `QSharedMemory` + `FindWindowW`，解決語系切換與最小化至系統匣時無法正確喚醒的問題。
- 將 `PipelineExecutor` 與主視窗 UI 完全解耦，改以 Qt 訊號回報進度、輸出、錯誤、取消與完成，並明確化混合 MIME 資料傳遞規則。
- 抽離純資料模型 `ActionSet` 與 `ActionSetRepository`，統一 `QSettings` 與 JSON 的序列化與驗證邏輯。
- 強化 `ModuleInfo` 快取中繼資料（`moduleId`、`displayName`、`version`、`sourceDescription`）與 `ModuleOwnership` 擁有權模型。
- 抽離共用 `ParameterFormWidget`（補齊 `Setting` 對 `File`／`Directory` 的支援），拆離 `Setting` 一般設定讀寫，並於 `ActionSetSettings` 加上儲存前步驟相容性驗證。
- 將 `IClipboardModuleApiVersion` 升級至 `2` 並新增 `ModuleHostContext` 注入（`setHostContext()`），移除外掛對宿主 `QSettings` 識別字串的硬編碼相依。
- 新增共用標頭 `Common/AiAccountStore.h` 供 `OpenAIAssistant` 與 `GemmiAssistant` 共用帳號管理與圖片檔擷取；透過 `ParameterDefinition::optionValues` 改存穩定 Account ID（向下相容舊顯示名稱），並將 `supportedInputs()` 對齊實際實作（`Text | Image`）。

### 安全性（Security）
- 強化 `ExternalAppAssistant` 指令注入防護：改先以 `QProcess::splitCommand()` 解析參數後再替換 `{text}`、以 `QProcess::start(exe, args)` 啟動程式，並新增 `PassInputViaStdin` 選項支援透過標準輸入傳遞剪貼簿文字。
- 強化 `ScriptAssistant` 執行隔離與逾時保護：每次執行改於背景執行緒建立全新 `QJSEngine`（避免全域變數殘留），並新增進階逾時參數 `TimeoutMs` 與 `abort()` 中斷機制（`QJSEngine::setInterrupted(true)`）。

## [0.3.1] - 2026-12-30

### 新增（Added）
- 新增 GitHub Actions 自動建置、tag 版本驗證、打包、GitHub Release 與 Scoop manifest（`KHeresy/HeresyApps`）更新流程。

### 變更（Changed）
- 將主程式、內建模組與同 Repo 官方外掛的版本號統一集中至 `Common/Version.h` 管理（`IClipboardModule::version()` 介面仍保留給未來獨立／第三方外掛使用）。
- 於 `main.cpp` 設定 `app.setApplicationVersion()`，並讓 `ClipboardAssistant.rc` 改用 `Common/Version.h` 定義之版本巨集。
- 進版至 `0.3.1`。
- 補齊 `ClipboardAssistant.slnx` 中 `ClipboardAssistant` 對 `GemmiAssistant` 的 `BuildDependency`。
- Scoop 安裝路徑自動啟動正規化（偵測 `/scoop/apps/<app>/<version>/` 時改寫入穩定的 `current` junction 路徑）。

### 修正（Fixed）
- 修正 `PipelineExecutor::onTextData()` 僅在 `isFinal == true` 時累積文字的問題，確保串流模組輸出可正確傳遞給後續步驟。
- 在 `PipelineExecutor` 建構子補上 `initialData` 空指標檢查並複製 `urls()`，避免 `IClipboardModule::File` 類型遺失。
- 修正 `PipelineExecutor` 記憶體洩漏（釋放 `m_nextData`、於 `stop()` 安排 `deleteLater()`），以 `QPointer` 保護排隊的回呼，並在啟動新流程前中止舊的執行中模組。
- 修正 `ActionSetSettings::loadParamsForAction()` 未檢查空指標導致外掛載入失敗時當機的問題。
- 修正 `ClipboardAssistant::loadModules()` 重載時釋放舊內建助手與先 `unload()` 再刪除 `QPluginLoader`，並於匯入動作集後補呼叫 `updateButtonsState()`。
- 將 `OpenAIAssistant::process()` 的 `QByteArray* buf` 改為 `std::shared_ptr<QByteArray>`，避免中途 `abort()` 造成記憶體洩漏。
- 移除未使用的 `ModuleCallback` 死碼與孤立的 `QT_END_NAMESPACE` 巨集。
- 於關閉與重載模組時先停止執行中 Pipeline、中止所有模組並處理延遲釋放事件後再卸載 DLL，並以 `QPointer<ClipboardAssistant>` 保護 `PipelineExecutor`。
- 新增舊版模組全域設定自動遷移（`Modules/{module->name()}/Global` → `Modules/{module->id()}/Global`）。
- 強化 ActionSet JSON 匯入驗證（缺少欄位、參數型別、步驟輸入輸出相容性、`CompletionAction` 範圍與快捷鍵重複檢查）。
- 記錄並於設定視窗顯示完整外掛載入診斷資訊（預期／實際回報 API 版本與 `QPluginLoader` 錯誤內容）。

## [0.3.0] - 2026-05-05

### 新增（Added）
- 新增 `GemmiAssistant` 外掛模組，支援 Google Gemini API。
- 新增 `IClipboardModule::apiVersion()` API 版本相容性檢查與 `IClipboardModuleApiVersion`。
- 新增模組進階參數摺疊區，支援 `ParameterType::Decimal`、數值上下限、步進值與小數位數設定。
- 在設定視窗新增「載入失敗模組」按鈕，可檢視外掛載入失敗原因。
- 新增第三方元件授權聲明（`THIRD_PARTY_NOTICES.md` 與 `licenses/` 目錄）。

### 變更（Changed）
- 改進 `OpenAIAssistant`（進階參數、模型覆寫、驗證模式正規化與 URL 端點處理）。
- 改進模組載入器的錯誤記錄與 `QPluginLoader` 資源釋放。
- 改進多螢幕／高 DPI 螢幕擷取與設定視窗排版。
- 更新中英文 README 文件並補充使用細節。

### 修正（Fixed）
- 修正模組查詢改以唯一 `id()` 進行比對。
- 修正 `ActionSetSettings::saveCurrentParams()`。
- 修正螢幕擷取時按 `Esc` 取消的行為。
- 修正 `OpenAIAssistant` 與狀態檢查相關問題。

## [0.2.0] - 2026-02-01

### 新增（Added）
- 新增模組唯一識別碼（`id()`）。
- 新增動作集完成後動作（顯示結果／複製到剪貼簿／直接貼上）。
- 新增動作集「隱藏啟動」與「完成後自動關閉」選項。
- 新增非顯示視窗（背景執行）時的進度對話框。

### 變更（Changed）
- 將專案內「Plugin」用語統一重新命名為「Module」。
- 將螢幕擷取功能整合為主程式內建功能，不再作為獨立模組。
- 改進預設動作範本、UI 介面與熱鍵操作。

## [0.1.0] - 2026-01-31

### 新增（Added）
- 初版 Qt 6 Windows 桌面剪貼簿管理工具。
- 系統匣常駐與開機自動執行功能。
- 全域與區域快速鍵（支援執行前自動複製與按 `Esc` 關閉視窗）。
- 多步驟 ActionSet Pipeline，支援拖曳排序及單一／全部 JSON 匯入與匯出。
- 內建模組：`RegEx Assistant`、`External App Assistant`、`Text Input Assistant`。
- 外部外掛模組：
  - `OpenAIAssistant`（支援多帳號管理、Azure OpenAI、圖片輸入、串流回覆與中途取消）。
  - `ScriptAssistant`（透過 `QJSEngine` 執行 JavaScript）。
- 螢幕區域擷取與獨立全域截圖快速鍵。
- 輸出區 Markdown 渲染與輸入／輸出區獨立字體縮放。
- 英文與繁體中文（`zh_TW`）多語系支援（含外掛翻譯檔自動載入）。

