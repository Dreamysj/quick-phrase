#include "app/ApplicationImpl.h"

#include "phrase/PhraseStoreImpl.h"
#include "storage/StorageServiceImpl.h"
#include "hotkey/HotkeyServiceImpl.h"
#include "input/InputServiceImpl.h"
#include "ui/UIControllerImpl.h"

#include <wx/app.h>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace lp {

namespace {
constexpr const wchar_t* kSingleInstanceMutex = L"LightPhrase_SingleInstance";
} // namespace

ApplicationImpl::ApplicationImpl() {
    spdlog::info("ApplicationImpl created");
}

ApplicationImpl::~ApplicationImpl() {
    if (initialized_) shutdown();
}

// ═══════════════════════════════════════════
// 初始化
// ═══════════════════════════════════════════

bool ApplicationImpl::initialize() {
    // ── 0a. 单实例检查 (IMPORTANT-001) ──
#ifdef _WIN32
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, kSingleInstanceMutex);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        spdlog::info("Another instance is already running — exiting");
        if (hMutex) CloseHandle(hMutex);
        // 尝试恢复已有实例
        HWND hwnd = FindWindowW(nullptr, L"LightPhrase");
        if (hwnd) {
            SetForegroundWindow(hwnd);
            ShowWindow(hwnd, SW_RESTORE);
        }
        return false;  // 退出当前进程
    }
#endif

    // ── 0b. 日志初始化 (IMPORTANT-007: 写入 %APPDATA%) ──
    char appDataPath[MAX_PATH] = {};
#ifdef _WIN32
    if (SUCCEEDED(SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, appDataPath))) {
        std::string logDir = std::string(appDataPath) + "\\LightPhrase";
        CreateDirectoryA(logDir.c_str(), nullptr);
        std::string logPath = logDir + "\\app.log";
        try {
            auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logPath, true);
            auto logger = std::make_shared<spdlog::logger>("lightphrase", fileSink);
            spdlog::set_default_logger(logger);
            spdlog::set_level(spdlog::level::info);
        } catch (const std::exception&) {}
    }
#endif

    spdlog::info("Initializing LightPhrase...");

    // ── 1. 创建 infrastructure ──
    storage_ = std::make_unique<StorageServiceImpl>();

    // ── 2. 创建 domain ──
    phraseStore_ = std::make_unique<PhraseStoreImpl>();
    StoreData data = storage_->load();

    // IMPORTANT-006: 保护已有数据，仅补充不足的分类
    if (data.categories_.size() < PhraseStoreImpl::kMinColumns) {
        spdlog::info("Only {} categories, supplementing to {}",
                     data.categories_.size(), PhraseStoreImpl::kMinColumns);
        // 先导入已有数据（含 settings）
        phraseStore_->importData(data);
        // 补充缺失的默认分类
        const std::vector<std::string> defaults = {
            "问候语", "技术支持", "代码片段"
        };
        for (size_t i = data.categories_.size(); i < PhraseStoreImpl::kMinColumns; ++i) {
            phraseStore_->addColumn(defaults[i]);
        }
        // 确保 settings 也被保存
        phraseStore_->setSettings(data.settings_);
    } else {
        phraseStore_->importData(data);
    }

    // ── 3. 平台服务 ──
    hotkeyService_ = std::make_unique<HotkeyServiceImpl>();
    inputService_ = std::make_unique<InputServiceImpl>();

    // ── 4. UI 层 ──
    uiController_ = std::make_unique<UIControllerImpl>();
    uiController_->setPhraseStore(phraseStore_.get());
    uiController_->setInputService(inputService_.get());
    uiController_->setHotkeyService(hotkeyService_.get());
    uiController_->setStorageService(storage_.get());

    // ── 5. UI 回调 ──
    uiController_->setOnExitApp([this]() { onExit_(); });
    uiController_->setOnToggleHotkey([this]() { onToggleHotkey_(); });

    // ── 6. 热键注册 ──
    const auto& cfg = phraseStore_->exportData().settings_.hotkey_;
    hotkeyService_->setCallback([this]() { onHotkeyTriggered_(); });
    if (!hotkeyService_->registerHotkey(cfg.modifiers_, cfg.key_)) {
        spdlog::warn("Failed to register hotkey");
    }

    // ── 7. 显示 UI ──
    uiController_->showTrayIcon();
    uiController_->showPopup();

    initialized_ = true;
    spdlog::info("LightPhrase initialized successfully");
    return true;
}

int ApplicationImpl::run() { return 0; }

void ApplicationImpl::shutdown() {
    if (!initialized_) return;
    spdlog::info("Shutting down...");
    if (phraseStore_ && storage_) {
        storage_->save(phraseStore_->exportData());
    }
    if (hotkeyService_) hotkeyService_->unregisterHotkey();
    initialized_ = false;
    spdlog::info("Shutdown complete");
}

// ═══════════════════════════════════════════
// 窗口控制
// ═══════════════════════════════════════════

void ApplicationImpl::showMainWindow() {
    if (uiController_) uiController_->showPopup();
}

void ApplicationImpl::hideMainWindow() {
    if (uiController_) uiController_->hidePopup();
}

// ═══════════════════════════════════════════
// 热键回调 — IMPORTANT-003: toggle
// ═══════════════════════════════════════════

void ApplicationImpl::onHotkeyTriggered_() {
    spdlog::info("[App] onHotkeyTriggered, visible={}", mainFrameVisible_);
    if (!uiController_) return;
    if (mainFrameVisible_) {
        spdlog::info("[App] hiding popup");
        uiController_->hidePopup();
    } else {
        spdlog::info("[App] showing popup");
        uiController_->showPopup();
    }
    mainFrameVisible_ = !mainFrameVisible_;
    spdlog::info("[App] visible now {}", mainFrameVisible_);
}

void ApplicationImpl::onToggleHotkey_() {
    if (!hotkeyService_) return;
    const bool newState = !hotkeyService_->isEnabled();
    hotkeyService_->setEnabled(newState);
    if (uiController_) uiController_->updateTrayStatus(newState);
}

void ApplicationImpl::onExit_() {
    shutdown();
    wxTheApp->ExitMainLoop();
}

} // namespace lp
