# AGENTS.md

本文件記錄在本專案中協作與修改程式碼時必須遵守的規範。

## Qt 翻譯檔（`.ts`）維護規範

- **修改顯示字串後務必更新 `.ts`**：只要新增、修改或刪除任何 Qt 顯示字串（包含 `tr()`、`QCoreApplication::translate()` 與 `.ui` 介面文字），都必須讓系統建置（Visual Studio / Qt `lupdate`）更新對應的 `*_zh_TW.ts` 檔案：
  - `ClipboardAssistant/translations/ClipboardAssistant_zh_TW.ts`
  - `OpenAIAssistant/translations/OpenAIAssistant_zh_TW.ts`
  - `GemmiAssistant/translations/GemmiAssistant_zh_TW.ts`
  - `ScriptAssistant/translations/ScriptAssistant_zh_TW.ts`
- **檢查並補齊未完成翻譯**：如果 `.ts` 檔案有變更，必須檢查其中的內容，將所有 `<translation type="unfinished">` 項目審閱並補齊正確的繁體中文翻譯（保留原有佔位符如 `%1`、HTML 標籤與換行格式），避免殘留未完成項目。
- **Commit 時一併納入 `.ts`**：提交變更時，若建置後對應的 `.ts` 檔案有更新，必須將 `.ts` 檔案一併加入 commit，不要遺漏或單獨排除。

## 其他專案慣例

- **版本號統一管理**：主程式與官方模組版本號統一維護於 `Common/Version.h`；進版時請同步更新 `CHANGELOG.md` 與 `CHANGELOG_TW.md`。
- **避免誤提交個人設定檔**：根目錄下的 `AllActionSets*.json` 為本機測試／匯出檔，請勿納入 commit。
