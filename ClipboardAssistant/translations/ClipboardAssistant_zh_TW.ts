<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_TW">
<context>
    <name>ActionSetRepository</name>
    <message>
        <location filename="../ActionSetRepository.cpp" line="135"/>
        <source>Skipped: Action entry is not a JSON object.</source>
        <translation>已略過：動作項目不是有效的 JSON 物件。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="141"/>
        <source>Skipped: Missing or invalid &apos;Name&apos; field.</source>
        <translation>已略過：缺少或無效的 &apos;Name&apos; 欄位。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="154"/>
        <source>Action &apos;%1&apos;: Shortcut &apos;%2&apos; duplicates &apos;%3&apos;.</source>
        <translation>動作 &apos;%1&apos;：快速鍵 &apos;%2&apos; 與 &apos;%3&apos; 重複。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="167"/>
        <source>Action &apos;%1&apos;: Invalid &apos;CompletionAction&apos; (%2), reset to Show Result.</source>
        <translation>動作 &apos;%1&apos;：無效的 &apos;CompletionAction&apos;（%2），已重設為「顯示結果」。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="175"/>
        <source>Action &apos;%1&apos;: Missing or invalid &apos;Steps&apos; array. Action skipped.</source>
        <translation>動作 &apos;%1&apos;：缺少或無效的 &apos;Steps&apos; 陣列，已略過此動作。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="184"/>
        <source>Action &apos;%1&apos;: Step %2 is not a JSON object. Step skipped.</source>
        <translation>動作 &apos;%1&apos;：步驟 %2 不是 JSON 物件，已略過此步驟。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="194"/>
        <source>Action &apos;%1&apos;: Step %2 is missing &apos;Module&apos; field. Step skipped.</source>
        <translation>動作 &apos;%1&apos;：步驟 %2 缺少 &apos;Module&apos; 欄位，已略過此步驟。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="201"/>
        <source>Action &apos;%1&apos;: Module &apos;%2&apos; not found. Step skipped.</source>
        <translation>動作 &apos;%1&apos;：找不到模組 &apos;%2&apos;。已略過此步驟。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="207"/>
        <source>Action &apos;%1&apos;: Step %2 (&apos;%3&apos;) may be incompatible with previous step (&apos;%4&apos;).</source>
        <translation>動作 &apos;%1&apos;：步驟 %2（&apos;%3&apos;）可能與前一步驟（&apos;%4&apos;）不相容。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="213"/>
        <source>Action &apos;%1&apos;: Step %2 &apos;Params&apos; is not an object. Using defaults.</source>
        <translation>動作 &apos;%1&apos;：步驟 %2 的 &apos;Params&apos; 不是物件，改用預設值。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="239"/>
        <source>Action &apos;%1&apos;: Step %2 param &apos;%3&apos; value &apos;%4&apos; is not in allowed options.</source>
        <translation>動作 &apos;%1&apos;：步驟 %2 的參數 &apos;%3&apos; 值 &apos;%4&apos; 不在允許選項中。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="253"/>
        <source>Action &apos;%1&apos;: Step %2 param &apos;%3&apos; has invalid type. Reset to default.</source>
        <translation>動作 &apos;%1&apos;：步驟 %2 的參數 &apos;%3&apos; 型別無效，已重設為預設值。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="268"/>
        <source>Action &apos;%1&apos; has no valid steps and was not imported.</source>
        <translation>動作 &apos;%1&apos; 沒有有效的步驟，未被匯入。</translation>
    </message>
    <message>
        <location filename="../ActionSetRepository.cpp" line="291"/>
        <source>Skipped: JSON root must be an object or array.</source>
        <translation>已略過：JSON 根節點必須為物件或陣列。</translation>
    </message>
</context>
<context>
    <name>ActionSetSettings</name>
    <message>
        <location filename="../ActionSetSettings.ui" line="20"/>
        <source>ActionSetSettings</source>
        <translation>動作集設定</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="38"/>
        <source>General Settings</source>
        <translation>一般設定</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="46"/>
        <source>Name:</source>
        <translation>名稱：</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="60"/>
        <source>Shortcut:</source>
        <translation>快捷鍵：</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="70"/>
        <source>Global</source>
        <translation>全域</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="82"/>
        <source>Auto-copy (Send Ctrl+C) when activated</source>
        <translation>啟動時自動複製 (傳送 Ctrl+C)</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="89"/>
        <source>Capture screen when activated</source>
        <translation>啟動時進行螢幕截圖</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="117"/>
        <source>Copy to clipboard after capture</source>
        <translation>截取後自動放進剪貼簿</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="128"/>
        <source>Completion Action:</source>
        <translation>完成後的動作：</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="136"/>
        <source>Show Result</source>
        <translation>僅顯示結果</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="141"/>
        <source>Copy to Clipboard</source>
        <translation>將結果複製到剪貼簿</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="146"/>
        <source>Paste to Active Window</source>
        <translation>貼上到使用中視窗</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="156"/>
        <source>Auto-close window after completion</source>
        <translation>完成後自動關閉主視窗</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="163"/>
        <source>Start hidden (don&apos;t show window initially)</source>
        <translation>執行時不顯示主視窗 (背景執行)</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="181"/>
        <source>Pipeline Steps</source>
        <translation>流程步驟</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="208"/>
        <source>+</source>
        <translation>+</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="227"/>
        <source>-</source>
        <translation>-</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="259"/>
        <source>/\</source>
        <translation>上移</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="278"/>
        <source>\/</source>
        <translation>下移</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.ui" line="290"/>
        <source>Step Configuration</source>
        <translation>步驟配置</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.cpp" line="88"/>
        <source>Action set name cannot be empty.</source>
        <translation>動作集名稱不能為空。</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.cpp" line="93"/>
        <source>Please add at least one step to this action set.</source>
        <translation>請至少為此動作集新增一個步驟。</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.cpp" line="112"/>
        <source>Step %1 references an unavailable module: %2</source>
        <translation>步驟 %1 參照了無法使用的模組：%2</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.cpp" line="121"/>
        <source>Step %1 (%2) is incompatible with the output of step %3 (%4).</source>
        <translation>步驟 %1（%2）與步驟 %3（%4）的輸出不相容。</translation>
    </message>
    <message>
        <location filename="../ActionSetSettings.cpp" line="160"/>
        <source>New %1 Action</source>
        <translation>新增 %1 動作</translation>
    </message>
    <message>
        <source>Select File</source>
        <translation type="vanished">選取檔案</translation>
    </message>
    <message>
        <source>Select Directory</source>
        <translation type="vanished">選取目錄</translation>
    </message>
    <message>
        <source>%1:</source>
        <translation type="vanished">%1:</translation>
    </message>
    <message>
        <source>Advanced Settings</source>
        <translation type="vanished">進階設定</translation>
    </message>
</context>
<context>
    <name>ClipboardAssistant</name>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="310"/>
        <source>[Invalid Image]</source>
        <translation>[無效圖片]</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="313"/>
        <source>[Unknown]</source>
        <translation>[未知內容]</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="461"/>
        <source>Edit</source>
        <translation>編輯</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="464"/>
        <location filename="../ClipboardAssistant.cpp" line="749"/>
        <source>Export</source>
        <translation>匯出</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="467"/>
        <source>Delete</source>
        <translation>刪除</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="497"/>
        <source>Capture cancelled or failed.</source>
        <translation>螢幕截取已取消或失敗。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="481"/>
        <source>No actions in this set.</source>
        <translation>此動作集中沒有動作。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="574"/>
        <source>Edit Action Set</source>
        <translation>編輯動作集</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="669"/>
        <source>Failed to open file: %1</source>
        <translation>無法開啟檔案：%1</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="676"/>
        <source>Invalid JSON format: %1</source>
        <translation>無效的 JSON 格式：%1</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="685"/>
        <source>Main Window</source>
        <translation>主視窗</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="689"/>
        <source>Screen Capture</source>
        <translation>螢幕截取</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="776"/>
        <location filename="../ClipboardAssistant.cpp" line="793"/>
        <source>Clipboard Assistant</source>
        <translation>剪貼簿小幫手</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="795"/>
        <source>Show</source>
        <translation>顯示</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="615"/>
        <source>Delete pipeline?</source>
        <translation>確定要刪除此流程嗎？</translation>
    </message>
    <message>
        <source>Built-in</source>
        <translation type="vanished">內建</translation>
    </message>
    <message>
        <source>&lt;i&gt;Built-in Module&lt;/i&gt;</source>
        <translation type="vanished">&lt;i&gt;內建模組&lt;/i&gt;</translation>
    </message>
    <message>
        <source>&lt;i&gt;External Module: %1&lt;/i&gt;</source>
        <translation type="vanished">&lt;i&gt;外部模組：%1&lt;/i&gt;</translation>
    </message>
    <message>
        <source>API version mismatch. Host expects %1, plugin reports %2.</source>
        <translation type="vanished">API 版本不符合。需要 %1，但是外掛回報 %2。</translation>
    </message>
    <message>
        <source>Plugin does not implement the required IClipboardModule interface.</source>
        <translation type="vanished">外掛沒有實作需要的 IClipboardModule 介面</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="556"/>
        <source>Pipeline Done.</source>
        <translation>流程執行完畢。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="593"/>
        <location filename="../ClipboardAssistant.cpp" line="640"/>
        <source>Validation Error</source>
        <translation>驗證錯誤</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="615"/>
        <source>Confirm</source>
        <translation>確認</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="631"/>
        <source>Add Action Set</source>
        <translation>新增動作集</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="665"/>
        <source>Import Action Set</source>
        <translation>匯入動作集</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="665"/>
        <location filename="../ClipboardAssistant.cpp" line="721"/>
        <location filename="../ClipboardAssistant.cpp" line="743"/>
        <source>JSON Files (*.json)</source>
        <translation>JSON 檔案 (*.json)</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="669"/>
        <location filename="../ClipboardAssistant.cpp" line="676"/>
        <location filename="../ClipboardAssistant.cpp" line="880"/>
        <source>Error</source>
        <translation>錯誤</translation>
    </message>
    <message>
        <source>Invalid JSON format.</source>
        <translation type="vanished">無效的 JSON 格式。</translation>
    </message>
    <message>
        <source>Skipped: Missing &apos;Name&apos; field.</source>
        <translation type="vanished">已略過：缺少 &apos;Name&apos; 欄位。</translation>
    </message>
    <message>
        <source>Action &apos;%1&apos;: Module &apos;%2&apos; not found. Step skipped.</source>
        <translation type="vanished">動作 &apos;%1&apos;：找不到模組 &apos;%2&apos;。已略過此步驟。</translation>
    </message>
    <message>
        <source>Action &apos;%1&apos; has no valid steps and was not imported.</source>
        <translation type="vanished">動作 &apos;%1&apos; 沒有有效的步驟，未被匯入。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="706"/>
        <source>Import Report</source>
        <translation>匯入回報</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="708"/>
        <source>Issues found during import:</source>
        <translation>匯入時發現以下問題：</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="714"/>
        <source>Success</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="714"/>
        <source>Import completed successfully.</source>
        <translation>匯入成功完成。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="721"/>
        <source>Export All Action Sets</source>
        <translation>匯出所有動作集</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="735"/>
        <source>Export All</source>
        <translation>全部匯出</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="735"/>
        <source>All Action Sets exported successfully.</source>
        <translation>所有動作集已成功匯出。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="743"/>
        <source>Export Action Set</source>
        <translation>匯出動作集</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="749"/>
        <source>Action Set exported successfully.</source>
        <translation>動作集已成功匯出。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="537"/>
        <location filename="../ClipboardAssistant.cpp" line="767"/>
        <location filename="../ClipboardAssistant.cpp" line="877"/>
        <source>Cancelled.</source>
        <translation>已取消。</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="539"/>
        <source>
[Cancelled]</source>
        <translation>
[已取消]</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="775"/>
        <source>Processing...</source>
        <translation>處理中…</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="775"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="796"/>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="798"/>
        <source>Quit</source>
        <translation>結束</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="877"/>
        <source>Error.</source>
        <translation>錯誤。</translation>
    </message>
    <message>
        <source>Screen Capture Assistant module not found.</source>
        <translation type="vanished">找不到「螢幕截圖」模組。</translation>
    </message>
    <message>
        <location filename="../HotkeyManager.cpp" line="152"/>
        <source>Main Window: %1</source>
        <translation>主視窗：%1</translation>
    </message>
    <message>
        <location filename="../HotkeyManager.cpp" line="159"/>
        <source>Screen Capture: %1</source>
        <translation>螢幕截圖：%1</translation>
    </message>
    <message>
        <location filename="../HotkeyManager.cpp" line="169"/>
        <source>Action &apos;%1&apos;: %2</source>
        <translation>動作 &apos;%1&apos;：%2</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="819"/>
        <source>Hotkey Conflict</source>
        <translation>快捷鍵衝突</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.cpp" line="820"/>
        <source>Failed to register the following global hotkeys (already in use):
%1</source>
        <translation>無法註冊以下全域快捷鍵 (已被佔用)：
%1</translation>
    </message>
</context>
<context>
    <name>ClipboardAssistantClass</name>
    <message>
        <location filename="../ClipboardAssistant.ui" line="14"/>
        <source>Clipboard Assistant</source>
        <translation>剪貼簿助手</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="60"/>
        <source>+</source>
        <translation>+</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="73"/>
        <source>Import</source>
        <translation>匯入</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="86"/>
        <source>Export All</source>
        <translation>全部匯出</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="113"/>
        <source>Clipboard Content</source>
        <translation>目前剪貼簿內容</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="127"/>
        <source>Output</source>
        <translation>輸出結果</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="138"/>
        <source>Ready</source>
        <translation>就緒</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="164"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="180"/>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="187"/>
        <source>Always on Top</source>
        <translation>視窗最上層</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="207"/>
        <source>In Font:</source>
        <translation>輸入字體：</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="227"/>
        <source>Out Font:</source>
        <translation>輸出字體：</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="260"/>
        <source>Copy Result</source>
        <translation>複製結果</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="263"/>
        <source>Alt+C</source>
        <translation>Alt+C</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="270"/>
        <source>Paste Result</source>
        <translation>貼上結果</translation>
    </message>
    <message>
        <location filename="../ClipboardAssistant.ui" line="273"/>
        <source>Alt+V</source>
        <translation>Alt+V</translation>
    </message>
</context>
<context>
    <name>ExternalAppAssistant</name>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="12"/>
        <source>External App Assistant</source>
        <translation>外部程式助手</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="18"/>
        <source>Executable Path</source>
        <translation>執行檔路徑</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="18"/>
        <source>Full path to the .exe file</source>
        <translation>執行檔 (.exe) 的完整路徑</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="19"/>
        <source>Working Directory</source>
        <translation>工作目錄</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="19"/>
        <source>Directory to run the app in</source>
        <translation>程式執行的起始目錄</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="20"/>
        <source>Arguments</source>
        <translation>命令列參數</translation>
    </message>
    <message>
        <source>Command line arguments. Use {text} for clipboard content.</source>
        <translation type="vanished">命令列參數。使用 {text} 代表剪貼簿內容。</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="20"/>
        <source>Command line arguments. Each argument is parsed before replacing {text} to avoid command injection.</source>
        <translation>命令列參數。會先解析各個參數再替換 {text}，以避免指令注入。</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="21"/>
        <source>Pass Clipboard via Stdin</source>
        <translation>透過標準輸入傳遞剪貼簿</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="21"/>
        <source>Write clipboard text to standard input instead of command line arguments.</source>
        <translation>將剪貼簿文字寫入標準輸入（stdin），而非透過命令列參數傳遞。</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="22"/>
        <source>Capture Output</source>
        <translation>擷取輸出</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="22"/>
        <source>If checked, the app&apos;s output will be displayed as the result.</source>
        <translation>若勾選，程式的標準輸出將會顯示在結果視窗中。</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="29"/>
        <source>Open in Notepad</source>
        <translation>在記事本中開啟</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="46"/>
        <source>No text in clipboard</source>
        <translation>剪貼簿中無文字</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="55"/>
        <source>Executable path is empty</source>
        <translation>執行檔路徑為空</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="80"/>
        <source>External app crashed.</source>
        <translation>外部程式崩潰。</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="86"/>
        <source>
Error:
</source>
        <translation>
錯誤：
</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="100"/>
        <source>Process error: </source>
        <translation>進程錯誤：</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="110"/>
        <source>Failed to start process: </source>
        <translation>無法啟動進程：</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="121"/>
        <source>Started external application...
</source>
        <translation>已啟動外部應用程式...
</translation>
    </message>
    <message>
        <location filename="../ExternalAppAssistant.cpp" line="127"/>
        <source>External application started.</source>
        <translation>外部應用程式已啟動。</translation>
    </message>
</context>
<context>
    <name>ModuleManager</name>
    <message>
        <location filename="../ModuleManager.cpp" line="69"/>
        <source>Built-in</source>
        <translation>內建</translation>
    </message>
    <message>
        <location filename="../ModuleManager.cpp" line="70"/>
        <source>&lt;i&gt;Built-in Module&lt;/i&gt;</source>
        <translation>&lt;i&gt;內建模組&lt;/i&gt;</translation>
    </message>
    <message>
        <location filename="../ModuleManager.cpp" line="99"/>
        <source>&lt;i&gt;External Module: %1&lt;/i&gt;</source>
        <translation>&lt;i&gt;外部模組：%1&lt;/i&gt;</translation>
    </message>
    <message>
        <location filename="../ModuleManager.cpp" line="108"/>
        <source>API version mismatch. Host expects %1, plugin reports %2.</source>
        <translation>API 版本不符合。需要 %1，但是外掛回報 %2。</translation>
    </message>
    <message>
        <location filename="../ModuleManager.cpp" line="109"/>
        <source>Plugin does not implement the required IClipboardModule interface.</source>
        <translation>外掛沒有實作需要的 IClipboardModule 介面</translation>
    </message>
</context>
<context>
    <name>ParameterFormWidget</name>
    <message>
        <location filename="../ParameterFormWidget.cpp" line="143"/>
        <source>Select File</source>
        <translation>選取檔案</translation>
    </message>
    <message>
        <location filename="../ParameterFormWidget.cpp" line="144"/>
        <source>Select Directory</source>
        <translation>選取目錄</translation>
    </message>
    <message>
        <location filename="../ParameterFormWidget.cpp" line="157"/>
        <location filename="../ParameterFormWidget.cpp" line="160"/>
        <source>%1:</source>
        <translation>%1:</translation>
    </message>
    <message>
        <location filename="../ParameterFormWidget.cpp" line="169"/>
        <source>Advanced Settings</source>
        <translation>進階設定</translation>
    </message>
</context>
<context>
    <name>PipelineExecutor</name>
    <message>
        <source>Pipeline Done.</source>
        <translation type="vanished">流程執行完畢。</translation>
    </message>
    <message>
        <location filename="../PipelineExecutor.cpp" line="123"/>
        <source>Module not found: </source>
        <translation>找不到模組：</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../main.cpp" line="72"/>
        <source>ClipboardAssistant</source>
        <translation>剪貼簿助手</translation>
    </message>
</context>
<context>
    <name>RegExAssistant</name>
    <message>
        <location filename="../RegExAssistant.cpp" line="18"/>
        <source>RegEx Assistant</source>
        <translation>正規表示式助手</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="24"/>
        <source>Regular expression to match</source>
        <translation>要比對的正規表達式 (Regular Expression)</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="24"/>
        <source>RegEx Pattern</source>
        <translation>RegEx 樣式</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="25"/>
        <source>Replacement</source>
        <translation>替換文字</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="25"/>
        <source>Replacement text (optional)</source>
        <translation>替換後的文字 (選填)</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="32"/>
        <source>Remove Extra Spaces</source>
        <translation>移除多餘空白</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="33"/>
        <source>Extract Email</source>
        <translation>擷取電子郵件</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="34"/>
        <source>Extract URL</source>
        <translation>擷取網址</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="40"/>
        <source>No text in clipboard</source>
        <translation>剪貼簿中無文字</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="47"/>
        <source>Invalid RegEx: </source>
        <translation>無效的正規表達式：</translation>
    </message>
    <message>
        <location filename="../RegExAssistant.cpp" line="57"/>
        <source>No matches found.</source>
        <translation>找不到匹配項目。</translation>
    </message>
</context>
<context>
    <name>ScreenCaptureAssistant</name>
    <message>
        <source>Screen Capture</source>
        <translation type="vanished">螢幕截取</translation>
    </message>
    <message>
        <source>Capture Region</source>
        <translation type="vanished">截取區域</translation>
    </message>
    <message>
        <source>Primary screen not found.</source>
        <translation type="vanished">找不到主螢幕。</translation>
    </message>
    <message>
        <source>Failed to capture screen content.</source>
        <translation type="vanished">無法截取螢幕內容。</translation>
    </message>
    <message>
        <source>[Image Captured]</source>
        <translation type="vanished">[已截取圖片]</translation>
    </message>
    <message>
        <source>No region selected.</source>
        <translation type="vanished">未選取區域。</translation>
    </message>
    <message>
        <source>Capture cancelled.</source>
        <translation type="vanished">截取已取消。</translation>
    </message>
</context>
<context>
    <name>Setting</name>
    <message>
        <location filename="../Setting.cpp" line="251"/>
        <source>System Default</source>
        <translation>系統預設</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="252"/>
        <source>English</source>
        <translation>英文 (English)</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="206"/>
        <source>N/A</source>
        <translation>無</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="207"/>
        <source>Module: %1
Reason: %2
API Version: expected %3, reported %4</source>
        <translation>模組：%1
原因：%2
API 版本：預期 %3，回報 %4</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="209"/>
        <source>Unknown error</source>
        <translation>未知的錯誤</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="63"/>
        <source>ID: %1</source>
        <translation>ID: %1</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="75"/>
        <source>&lt;i&gt;Built-in Module&lt;/i&gt;</source>
        <translation>&lt;i&gt;內建模組&lt;/i&gt;</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="75"/>
        <source>&lt;i&gt;External Module: %1&lt;/i&gt;</source>
        <translation>&lt;i&gt;外部模組：%1&lt;/i&gt;</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="86"/>
        <source>Text</source>
        <translation>文字</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="87"/>
        <source>Image</source>
        <translation>圖片</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="88"/>
        <source>RTF</source>
        <translation>富文字 (RTF)</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="89"/>
        <source>File</source>
        <translation>檔案</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="90"/>
        <source>None</source>
        <translation>無</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="93"/>
        <source>&lt;b&gt;Module Capabilities:&lt;/b&gt;</source>
        <translation>&lt;b&gt;模組能力：&lt;/b&gt;</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="96"/>
        <source> - Inputs: %1</source>
        <translation> - 輸入：%1</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="97"/>
        <source> - Outputs: %1</source>
        <translation> - 輸出：%1</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="98"/>
        <source> - Streaming: %1</source>
        <translation> - 串流支援：%1</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="98"/>
        <source>Yes</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="98"/>
        <source>No</source>
        <translation>否</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="105"/>
        <source>&lt;b&gt;Module Configuration:&lt;/b&gt;</source>
        <translation>&lt;b&gt;模組配置：&lt;/b&gt;</translation>
    </message>
    <message>
        <source>%1:</source>
        <translation type="vanished">%1:</translation>
    </message>
    <message>
        <source>Advanced Settings</source>
        <translation type="vanished">進階設定</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="123"/>
        <source>Advanced Configuration</source>
        <translation>進階設定</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="213"/>
        <source>
Loader Error: %1</source>
        <translation>
載入器錯誤：%1</translation>
    </message>
    <message>
        <source>Module: %1
Reason: %2</source>
        <translation type="vanished">模組： %1
原因： %2</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="219"/>
        <source>Failed Modules</source>
        <translation>失敗的模組</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="316"/>
        <source>Restart Required</source>
        <translation>需要重啟</translation>
    </message>
    <message>
        <location filename="../Setting.cpp" line="317"/>
        <source>Language changed. Do you want to restart the application now to apply changes?</source>
        <translation>語言已變更。您是否要立即重啟應用程式以套用變更？</translation>
    </message>
</context>
<context>
    <name>SettingClass</name>
    <message>
        <location filename="../Setting.ui" line="14"/>
        <source>Settings</source>
        <translation>設定</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="27"/>
        <source>General</source>
        <translation>一般</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="35"/>
        <source>Language:</source>
        <translation>語言：</translation>
    </message>
    <message>
        <source>Global Hotkey:</source>
        <translation type="vanished">全域快捷鍵：</translation>
    </message>
    <message>
        <source>Screen Capture Hotkey:</source>
        <translation type="vanished">螢幕截圖快捷鍵：</translation>
    </message>
    <message>
        <source>Auto-copy (Send Ctrl+C) when activated via hotkey</source>
        <translation type="vanished">使用全域快捷鍵啟動時自動複製 (傳送 Ctrl+C)</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="60"/>
        <source>Close main window with Esc key</source>
        <translation>按下 Esc 鍵隱藏主視窗</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="67"/>
        <source>Auto-start on boot</source>
        <translation>開機時自動啟動</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="74"/>
        <source>Start minimized to tray</source>
        <translation>啟動時最小化到系統匣</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="84"/>
        <source>Global Hotkey</source>
        <translation>全域快捷鍵</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="92"/>
        <source>Show main window:</source>
        <translation>顯示主視窗：</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="125"/>
        <source>Auto-copy (Send Ctrl+C) when activated</source>
        <translation>啟動時自動複製 (傳送 Ctrl+C)</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="136"/>
        <source>Screen Capture:</source>
        <translation>螢幕截圖：</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="169"/>
        <source>Show main window after screen capture</source>
        <translation>螢幕截圖後顯示主視窗</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="196"/>
        <source>About</source>
        <translation>關於</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="202"/>
        <source>&lt;html&gt;&lt;head/&gt;&lt;body&gt;&lt;p align=&quot;center&quot;&gt;&lt;img src=&quot;:/ClipboardAssistant/app_icon.png&quot; width=&quot;64&quot; height=&quot;64&quot;/&gt;&lt;br/&gt;&lt;span style=&quot; font-weight:700;&quot;&gt;Clipboard Assistant&lt;/span&gt; v%1&lt;/p&gt;&lt;p align=&quot;center&quot;&gt;Developed by Heresy&lt;br/&gt;&lt;a href=&quot;https://github.com/KHeresy/ClipboardAssistant&quot;&gt;&lt;span style=&quot; text-decoration: underline; color:#5b0c6d;&quot;&gt;GitHub Project Page&lt;/span&gt;&lt;/a&gt;&lt;/p&gt;&lt;hr/&gt;&lt;p&gt;&lt;span style=&quot; font-weight:700;&quot;&gt;Open source notice&lt;/span&gt;&lt;br/&gt;This application uses Qt 6 libraries, including QtCore, QtGui and QtWidgets, under the GNU Lesser General Public License (LGPL).&lt;/p&gt;&lt;p&gt;A copy of the applicable third-party notices and license texts should be distributed with this application in the files &lt;span style=&quot; font-weight:700;&quot;&gt;THIRD_PARTY_NOTICES.md&lt;/span&gt; and the &lt;span style=&quot; font-weight:700;&quot;&gt;licenses&lt;/span&gt; folder.&lt;/p&gt;&lt;p&gt;Qt source code and license information:&lt;br/&gt;&lt;a href=&quot;https://www.qt.io/licensing/&quot;&gt;&lt;span style=&quot; text-decoration: underline; color:#5b0c6d;&quot;&gt;https://www.qt.io/licensing/&lt;/span&gt;&lt;/a&gt;&lt;br/&gt;&lt;a href=&quot;https://code.qt.io/&quot;&gt;&lt;span style=&quot; text-decoration: underline; color:#5b0c6d;&quot;&gt;https://code.qt.io/&lt;/span&gt;&lt;/a&gt;&lt;/p&gt;&lt;/body&gt;&lt;/html&gt;</source>
        <translation>&lt;html&gt;&lt;head/&gt;&lt;body&gt;&lt;p align=&quot;center&quot;&gt;&lt;img src=&quot;:/ClipboardAssistant/app_icon.png&quot; width=&quot;64&quot; height=&quot;64&quot;/&gt;&lt;br/&gt;&lt;span style=&quot; font-weight:700;&quot;&gt;Clipboard Assistant&lt;/span&gt; v%1&lt;/p&gt;&lt;p align=&quot;center&quot;&gt;開發者：Heresy&lt;br/&gt;&lt;a href=&quot;https://github.com/KHeresy/ClipboardAssistant&quot;&gt;&lt;span style=&quot; text-decoration: underline; color:#5b0c6d;&quot;&gt;GitHub 專案頁面&lt;/span&gt;&lt;/a&gt;&lt;/p&gt;&lt;hr/&gt;&lt;p&gt;&lt;span style=&quot; font-weight:700;&quot;&gt;開放原始碼聲明&lt;/span&gt;&lt;br/&gt;本程式使用 GNU Lesser General Public License (LGPL) 授權之 Qt 6 函式庫，包含 QtCore、QtGui 與 QtWidgets。&lt;/p&gt;&lt;p&gt;相關的第三方聲明與授權條款副本應隨本程式一同發佈於 &lt;span style=&quot; font-weight:700;&quot;&gt;THIRD_PARTY_NOTICES.md&lt;/span&gt; 與 &lt;span style=&quot; font-weight:700;&quot;&gt;licenses&lt;/span&gt; 資料夾中。&lt;/p&gt;&lt;p&gt;Qt 原始碼與授權資訊：&lt;br/&gt;&lt;a href=&quot;https://www.qt.io/licensing/&quot;&gt;&lt;span style=&quot; text-decoration: underline; color:#5b0c6d;&quot;&gt;https://www.qt.io/licensing/&lt;/span&gt;&lt;/a&gt;&lt;br/&gt;&lt;a href=&quot;https://code.qt.io/&quot;&gt;&lt;span style=&quot; text-decoration: underline; color:#5b0c6d;&quot;&gt;https://code.qt.io/&lt;/span&gt;&lt;/a&gt;&lt;/p&gt;&lt;/body&gt;&lt;/html&gt;</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="256"/>
        <source>Failed Modules</source>
        <translation>失敗的模組</translation>
    </message>
    <message>
        <location filename="../Setting.ui" line="220"/>
        <source>Module Settings</source>
        <translation>模組設定</translation>
    </message>
</context>
<context>
    <name>TextInputAssistant</name>
    <message>
        <location filename="../TextInputAssistant.cpp" line="38"/>
        <source>Text Input Assistant</source>
        <translation>文字輸入助手</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="44"/>
        <source>Input Mode</source>
        <translation>輸入模式</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="44"/>
        <source>Choose how to get the text.</source>
        <translation>選擇獲取文字的方式。</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="45"/>
        <source>Text Content</source>
        <translation>文字內容</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="45"/>
        <source>The text to insert (for Static Content mode).</source>
        <translation>要插入的文字 (用於固定內容模式)。</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="46"/>
        <source>Placement</source>
        <translation>放置位置</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="46"/>
        <source>Where to put the new text relative to current content.</source>
        <translation>新文字相對於目前內容的插入位置。</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="53"/>
        <source>Insert Fixed Text</source>
        <translation>插入固定文字</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="54"/>
        <source>Prompt for Input</source>
        <translation>執行時提示輸入</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="80"/>
        <source>Manual Input</source>
        <translation>手動輸入</translation>
    </message>
    <message>
        <location filename="../TextInputAssistant.cpp" line="81"/>
        <source>Enter text for the pipeline:&lt;br/&gt;(Ctrl+Enter to Finish, Esc to Cancel)</source>
        <translation>請輸入文字：&lt;br/&gt;(Ctrl+Enter 完成，Esc 取消)</translation>
    </message>
</context>
</TS>
