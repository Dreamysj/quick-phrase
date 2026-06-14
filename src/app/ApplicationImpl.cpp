#include "app/ApplicationImpl.h"

#include "phrase/PhraseStoreImpl.h"
#include "storage/StorageServiceImpl.h"
#include "hotkey/HotkeyServiceImpl.h"
#include "input/InputServiceImpl.h"
#include "ui/UIControllerImpl.h"

#include <wx/app.h>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace lp {

namespace {

/// 单实例互斥体名称
constexpr const wchar_t* kSingleInstanceMutex = L"LightPhrase_SingleInstance";

} // namespace

ApplicationImpl::ApplicationImpl() {
    spdlog::info("ApplicationImpl created");
}

ApplicationImpl::~ApplicationImpl() {
    if (initialized_) {
        shutdown();
    }
}

// ═══════════════════════════════════════════
// 初始化
// ═══════════════════════════════════════════

bool ApplicationImpl::initialize() {
    // ── 0. 日志初始化 ──
    try {
        auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
            "LightPhrase.log", true);
        auto logger = std::make_shared<spdlog::logger>("lightphrase", fileSink);
        spdlog::set_default_logger(logger);
        spdlog::set_level(spdlog::level::info);
    } catch (const std::exception&) {
        // 日志文件无法创建时使用 stderr
    }

    spdlog::info("Initializing LightPhrase...");

    // ── 1. 创建基础设施层 ──
    storage_ = std::make_unique<StorageServiceImpl>();

    // ── 2. 创建领域层 ──
    phraseStore_ = std::make_unique<PhraseStoreImpl>();
    StoreData data = storage_->load();

    if (data.categories_.size() < PhraseStoreImpl::kMinColumns) {
        spdlog::info("Insufficient categories ({}), creating defaults",
                     data.categories_.size());
        createDefaultData_();
    } else {
        phraseStore_->importData(data);
    }

    // ── 3. 创建平台服务层 ──
    hotkeyService_ = std::make_unique<HotkeyServiceImpl>();
    inputService_ = std::make_unique<InputServiceImpl>();

    // ── 4. 创建 UI 层 ──
    uiController_ = std::make_unique<UIControllerImpl>();
    uiController_->setPhraseStore(phraseStore_.get());
    uiController_->setInputService(inputService_.get());

    // ── 5. 设置 UI 回调 ──
    uiController_->setOnExitApp([this]() { onExit_(); });
    uiController_->setOnToggleHotkey([this]() { onToggleHotkey_(); });

    // ── 6. 注册热键 ──
    const auto& cfg = phraseStore_->exportData().settings_.hotkey_;
    hotkeyService_->setCallback([this]() { onHotkeyTriggered_(); });
    if (!hotkeyService_->registerHotkey(cfg.modifiers_, cfg.key_)) {
        spdlog::warn("Failed to register default hotkey");
    }

    // ── 7. 显示 UI ──
    uiController_->showTrayIcon();
    uiController_->showPopup();

    initialized_ = true;
    spdlog::info("LightPhrase initialized successfully");
    return true;
}

int ApplicationImpl::run() {
    // wxWidgets 主消息循环由 wxApp 管理
    // 此方法在 wxApp::OnInit 中被调用后，wxWidgets 自动进入消息循环
    return 0;
}

void ApplicationImpl::shutdown() {
    if (!initialized_) return;
    spdlog::info("Shutting down LightPhrase...");

    // 1. 导出并保存数据
    if (phraseStore_ && storage_) {
        const StoreData data = phraseStore_->exportData();
        storage_->save(data);
    }

    // 2. 注销热键
    if (hotkeyService_) {
        hotkeyService_->unregisterHotkey();
    }

    initialized_ = false;
    spdlog::info("LightPhrase shutdown complete");
}

// ═══════════════════════════════════════════
// 窗口控制
// ═══════════════════════════════════════════

void ApplicationImpl::showMainWindow() {
    if (uiController_) {
        uiController_->showPopup();
    }
}

void ApplicationImpl::hideMainWindow() {
    if (uiController_) {
        uiController_->hidePopup();
    }
}

// ═══════════════════════════════════════════
// 内部回调
// ═══════════════════════════════════════════

void ApplicationImpl::onHotkeyTriggered_() {
    if (uiController_) {
        uiController_->showPopup();
    }
}

void ApplicationImpl::onToggleHotkey_() {
    if (!hotkeyService_) return;
    const bool newState = !hotkeyService_->isEnabled();
    hotkeyService_->setEnabled(newState);
    if (uiController_) {
        uiController_->updateTrayStatus(newState);
    }
}

void ApplicationImpl::onExit_() {
    shutdown();
    wxTheApp->ExitMainLoop();
}

// ═══════════════════════════════════════════
// 默认数据
// ═══════════════════════════════════════════

void ApplicationImpl::createDefaultData_() {
    StoreData data;
    data.version_ = 1;
    data.categories_ = {
        {"c_001", "问候语", {}},
        {"c_002", "技术支持", {}},
        {"c_003", "代码片段", {}}
    };
    phraseStore_->importData(data);
}

} // namespace lp
