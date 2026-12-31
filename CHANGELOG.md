# Changelog

[English](CHANGELOG.md) | [繁體中文](CHANGELOG_TW.md)

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.3.2] - 2026-12-31

### Changed
- Split `ClipboardAssistant` into dedicated services: `ModuleManager`, `HotkeyManager` / `InputSimulator`, and `ScreenCaptureService`.
- Replaced string-splitting hotkey parsing with `QKeyCombination`-to-Win32 `VK_*` mapping (tracking registered hotkey IDs precisely) and restored system tray conflict notifications.
- Replaced `QSharedMemory` + `FindWindowW` single-instance detection with `QLocalServer` / `QLocalSocket` (`UserAccessOption`) so window activation works reliably across locales and tray-minimized states.
- Decoupled `PipelineExecutor` from main window UI via Qt signals, clarified mixed MIME data handoff rules, and centralized progress/cancel/completion handling.
- Extracted pure `ActionSet` data model and `ActionSetRepository` for unified `QSettings` and JSON serialization/validation.
- Enhanced `ModuleInfo` with cached metadata (`moduleId`, `displayName`, `version`, `sourceDescription`) and explicit `ModuleOwnership`.
- Extracted shared `ParameterFormWidget` (including `File` and `Directory` support in `Setting`), separated `Setting` general settings persistence, and added pre-save step compatibility validation in `ActionSetSettings`.
- Bumped `IClipboardModuleApiVersion` to `2` and added `ModuleHostContext` injection (`setHostContext()`) so plugins no longer hardcode host `QSettings` identifiers.
- Added shared `Common/AiAccountStore.h` for `OpenAIAssistant` and `GemmiAssistant`, stored stable Account IDs via `ParameterDefinition::optionValues` (with backward-compatible display-name lookup), and aligned `supportedInputs()` with image/image-file support (`Text | Image`).

### Security
- Hardened `ExternalAppAssistant` against command injection by parsing arguments via `QProcess::splitCommand()` before substituting `{text}`, launching with `QProcess::start(exe, args)`, and adding an optional `PassInputViaStdin` parameter.
- Isolated each `ScriptAssistant` execution in a fresh `QJSEngine` on a worker thread with configurable `TimeoutMs` interruption via `QJSEngine::setInterrupted(true)` and `abort()` support.

## [0.3.1] - 2026-12-30

### Added
- Added GitHub Actions workflow for Windows x64 build, tag version validation, packaging, GitHub Release creation, and Scoop manifest updates (`KHeresy/HeresyApps`).

### Changed
- Centralized version management in `Common/Version.h` for the main application, built-in modules, and bundled official plugins (`IClipboardModule::version()` remains available for future standalone or third-party plugins).
- Set `QCoreApplication::applicationVersion` in `main.cpp` and linked `ClipboardAssistant.rc` to `Common/Version.h`.
- Bumped version to `0.3.1`.
- Added missing `GemmiAssistant` build dependency to `ClipboardAssistant.slnx`.
- Normalized Scoop-installed auto-start executable paths to use the `current` junction when available.

### Fixed
- Fixed streaming output accumulation in `PipelineExecutor::onTextData()` so multi-step pipelines receive chunks emitted with `isFinal == false`.
- Added null check for `initialData` and copied `urls()` in `PipelineExecutor` to preserve `IClipboardModule::File` data.
- Fixed memory leaks in `PipelineExecutor` (`m_nextData` cleanup and `deleteLater()` in `stop()`), guarded queued callbacks with `QPointer`, and aborted the active module before restarting a pipeline.
- Added null-pointer check in `ActionSetSettings::loadParamsForAction()` when a plugin fails to load.
- Fixed `ClipboardAssistant::loadModules()` to delete old built-in assistant instances and unload plugins before deleting `QPluginLoader`, and refreshed button state after importing action sets.
- Replaced raw `QByteArray*` buffer with `std::shared_ptr<QByteArray>` in `OpenAIAssistant::process()` to prevent leaks on `abort()`.
- Removed unused `ModuleCallback` dead code and stray `QT_END_NAMESPACE` macros.
- Stopped active pipelines, aborted modules, and flushed deferred deletions before unloading plugins during shutdown/reload, and guarded `PipelineExecutor` with `QPointer<ClipboardAssistant>`.
- Added automatic migration of legacy host-managed module settings from `Modules/{module->name()}/Global` to `Modules/{module->id()}/Global`.
- Strengthened Action Set JSON import validation (missing fields, parameter types, step input/output compatibility, completion action bounds, and duplicate shortcuts).
- Recorded and displayed full plugin load diagnostics (expected/reported API version and `QPluginLoader` error details).

## [0.3.0] - 2026-05-05

### Added
- Added `GemmiAssistant` plugin for Google Gemini API support.
- Added `IClipboardModule::apiVersion()` compatibility check and `IClipboardModuleApiVersion`.
- Added collapsible advanced parameter section in module settings and action set editor, including `ParameterType::Decimal`, min/max range, step value, and decimal precision support.
- Added a "Failed Modules" button in the Settings dialog to inspect plugins that failed to load.
- Added third-party license notices (`THIRD_PARTY_NOTICES.md` and `licenses/`).

### Changed
- Improved `OpenAIAssistant` with additional parameters, model override, authentication mode normalization, and endpoint URL handling.
- Improved plugin/module loader error tracking and `QPluginLoader` cleanup.
- Improved multi-monitor and high-DPI screen capture handling and settings layout.
- Updated `README.md` and `README_TW.md` with more usage details.

### Fixed
- Fixed module lookup to use unique module `id()`.
- Fixed `ActionSetSettings::saveCurrentParams()`.
- Fixed `Esc` cancellation during screen capture.
- Fixed issues in `OpenAIAssistant` and status checks.

## [0.2.0] - 2026-02-01

### Added
- Added unique module identifiers (`id()`) to the module interface.
- Added completion actions for Action Sets (Show Result, Copy to Clipboard, Paste).
- Added Action Set options for starting hidden and auto-closing after completion.
- Added a progress dialog for background (hidden) execution.

### Changed
- Renamed "Plugin" terminology to "Module" across the project.
- Moved screen capture into the main application as a built-in feature instead of a separate module.
- Improved default action templates, UI layout, and hotkey handling.

## [0.1.0] - 2026-01-31

### Added
- Initial Windows desktop clipboard tool built with Qt 6.
- System tray integration and start-with-Windows option.
- Global and local shortcuts, including auto-copy before execution and optional close on `Esc`.
- Multi-step Action Set pipelines with drag-and-drop reordering and single/bulk JSON import and export.
- Built-in modules: `RegEx Assistant`, `External App Assistant`, and `Text Input Assistant`.
- External plugins:
  - `OpenAIAssistant` (multiple accounts, Azure OpenAI support, image input, streaming responses, and cancellation).
  - `ScriptAssistant` (JavaScript execution via `QJSEngine`).
- Screen region capture and dedicated global capture hotkey.
- Markdown rendering for output and independent font size zoom for input/output views.
- Localization support for English and Traditional Chinese (`zh_TW`), including automatic plugin translation loading.

