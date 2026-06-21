#include "hotkey/HotkeyServiceImpl.h"

#include <spdlog/spdlog.h>

#ifdef _WIN32

namespace lp {

// WndProc 前向声明（定义见文件末尾）
LRESULT CALLBACK HotkeyWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// ═══════════════════════════════════════════
// 消息窗口管理
// ═══════════════════════════════════════════

namespace {

constexpr const wchar_t* kMessageWindowClass = L"LightPhraseHotkeyWindow";

// 前向声明

// 窗口类是否已注册
bool g_classRegistered_ = false;

void ensureWindowClass_() {
    if (g_classRegistered_) {
        return;
    }
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = HotkeyWndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = kMessageWindowClass;
    RegisterClassExW(&wc);
    g_classRegistered_ = true;
}

} // namespace

// ═══════════════════════════════════════════
// 构造 / 析构
// ═══════════════════════════════════════════

HotkeyServiceImpl::HotkeyServiceImpl() {
    ensureWindowClass_();
    config_.modifiers_ = MOD_ALT | MOD_CONTROL;
    config_.key_ = VK_OEM_5;   // '\' 键
    config_.enabled_ = true;
    spdlog::info("HotkeyService initialized");
}

HotkeyServiceImpl::~HotkeyServiceImpl() {
    unregisterHotkey();
}

// ═══════════════════════════════════════════
// 热键注册
// ═══════════════════════════════════════════

bool HotkeyServiceImpl::registerHotkey(int modifiers, int key) {
    // IMPORTANT-009: 必须包含 Ctrl 或 Alt 至少之一
    if (!(modifiers & (MOD_CONTROL | MOD_ALT))) {
        spdlog::warn("Hotkey rejected: must include Ctrl or Alt");
        return false;
    }

    if (registered_) {
        unregisterHotkey();
    }

    const int winMods = toWin32Modifiers_(modifiers);
    const BOOL result = RegisterHotKey(nullptr, hotkeyId_, winMods, key);

    if (!result) {
        const DWORD err = GetLastError();
        spdlog::error("RegisterHotKey failed, error code: {}", err);
        return false;
    }

    registered_ = true;
    config_.modifiers_ = modifiers;
    config_.key_ = key;
    spdlog::info("Hotkey registered: mods={}, key={}", modifiers, key);
    return true;
}

void HotkeyServiceImpl::unregisterHotkey() {
    if (!registered_) {
        return;
    }
    UnregisterHotKey(nullptr, hotkeyId_);
    registered_ = false;
    spdlog::info("Hotkey unregistered");
}

bool HotkeyServiceImpl::setHotkey(int modifiers, int key) {
    return registerHotkey(modifiers, key);
}

// ═══════════════════════════════════════════
// 启用/暂停
// ═══════════════════════════════════════════

void HotkeyServiceImpl::setEnabled(bool enabled) {
    config_.enabled_ = enabled;
    spdlog::info("Hotkey {}", enabled ? "enabled" : "disabled");
}

bool HotkeyServiceImpl::isEnabled() const {
    return config_.enabled_;
}

HotkeyConfig HotkeyServiceImpl::getConfig() const {
    return config_;
}

// ═══════════════════════════════════════════
// 回调
// ═══════════════════════════════════════════

void HotkeyServiceImpl::setCallback(Callback callback) {
    callback_ = std::move(callback);
}

void HotkeyServiceImpl::onHotkey() const {
    if (config_.enabled_ && callback_) {
        callback_();
    }
}

// ═══════════════════════════════════════════
// 辅助
// ═══════════════════════════════════════════

int HotkeyServiceImpl::toWin32Modifiers_(int wxModifiers) {
    int winMods = 0;
    if (wxModifiers & MOD_ALT)    winMods |= MOD_ALT;
    if (wxModifiers & MOD_CONTROL) winMods |= MOD_CONTROL;
    if (wxModifiers & MOD_SHIFT)  winMods |= MOD_SHIFT;
    if (wxModifiers & MOD_WIN)    winMods |= MOD_WIN;
    return winMods;
}

// ═══════════════════════════════════════════
// 窗口过程（全局回调 → HotkeyServiceImpl 实例）
// ═══════════════════════════════════════════

// 单例指针，用于 WndProc 中访问服务实例
// 注意：此指针由 ApplicationImpl 管理生命周期
static HotkeyServiceImpl* g_instance_ = nullptr;

void setHotkeyServiceInstance(HotkeyServiceImpl* instance) {
    g_instance_ = instance;
}

LRESULT CALLBACK HotkeyWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_HOTKEY && g_instance_) {
        g_instance_->onHotkey();
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

} // namespace lp

#endif // _WIN32
