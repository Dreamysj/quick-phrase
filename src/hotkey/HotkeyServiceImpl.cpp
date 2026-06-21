#include "hotkey/HotkeyServiceImpl.h"

#include <spdlog/spdlog.h>

#ifdef _WIN32

namespace lp {

// ═══════════════════════════════════════════
// 构造 / 析构
// ═══════════════════════════════════════════

HotkeyServiceImpl::HotkeyServiceImpl() {
    createMessageWindow_();
    config_.modifiers_ = MOD_ALT | MOD_CONTROL;
    config_.key_ = VK_OEM_5;
    config_.enabled_ = true;
    spdlog::info("[Hotkey] created, msgHwnd={}", static_cast<void*>(msgHwnd_));
}

HotkeyServiceImpl::~HotkeyServiceImpl() {
    unregisterHotkey();
    destroyMessageWindow_();
    spdlog::info("[Hotkey] destroyed");
}

// ═══════════════════════════════════════════
// 消息窗口（关键：RegisterHotKey 需要真实 HWND）
// ═══════════════════════════════════════════

void HotkeyServiceImpl::createMessageWindow_() {
    // 确保窗口类只注册一次
    static bool classRegistered = false;
    if (!classRegistered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc = WndProc_;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = kWindowClass_;
        if (!RegisterClassExW(&wc)) {
            spdlog::error("[Hotkey] RegisterClassEx failed, err={}", GetLastError());
            return;
        }
        classRegistered = true;
    }

    msgHwnd_ = CreateWindowExW(0, kWindowClass_, L"", 0,
                                0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                GetModuleHandle(nullptr), nullptr);
    if (!msgHwnd_) {
        spdlog::error("[Hotkey] CreateWindowEx(HWND_MESSAGE) failed, err={}",
                      GetLastError());
        return;
    }

    // 将 this 指针存入窗口用户数据，WndProc 中取回
    SetWindowLongPtr(msgHwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    spdlog::info("[Hotkey] message window created, hwnd={}",
                 static_cast<void*>(msgHwnd_));
}

void HotkeyServiceImpl::destroyMessageWindow_() {
    if (msgHwnd_) {
        spdlog::info("[Hotkey] destroying message window");
        DestroyWindow(msgHwnd_);
        msgHwnd_ = nullptr;
    }
}

// ═══════════════════════════════════════════
// 热键注册
// ═══════════════════════════════════════════

bool HotkeyServiceImpl::registerHotkey(int modifiers, int key) {
    if (!(modifiers & (MOD_CONTROL | MOD_ALT))) {
        spdlog::warn("[Hotkey] rejected: must include Ctrl or Alt");
        return false;
    }

    if (registered_) {
        unregisterHotkey();
    }

    if (!msgHwnd_) {
        spdlog::error("[Hotkey] no message window, cannot register");
        return false;
    }

    const int winMods = toWin32Modifiers_(modifiers);
    spdlog::info("[Hotkey] RegisterHotKey(hwnd={}, id={}, mods={}, key={})",
                 static_cast<void*>(msgHwnd_), kHotkeyId_, winMods, key);

    const BOOL result = RegisterHotKey(msgHwnd_, kHotkeyId_, winMods, key);
    if (!result) {
        const DWORD err = GetLastError();
        spdlog::error("[Hotkey] RegisterHotKey FAILED, err={}", err);
        // 1409 = 热键已被占用, 87 = 参数无效
        return false;
    }

    registered_ = true;
    config_.modifiers_ = modifiers;
    config_.key_ = key;
    spdlog::info("[Hotkey] RegisterHotKey OK, mods={}, key={}", modifiers, key);
    return true;
}

void HotkeyServiceImpl::unregisterHotkey() {
    if (!registered_) {
        spdlog::debug("[Hotkey] unregisterHotkey: not registered");
        return;
    }
    spdlog::info("[Hotkey] unregisterHotkey");
    UnregisterHotKey(msgHwnd_, kHotkeyId_);
    registered_ = false;
}

bool HotkeyServiceImpl::setHotkey(int modifiers, int key) {
    spdlog::info("[Hotkey] setHotkey: mods={}, key={}", modifiers, key);
    return registerHotkey(modifiers, key);
}

// ═══════════════════════════════════════════
// 启用/暂停
// ═══════════════════════════════════════════

void HotkeyServiceImpl::setEnabled(bool enabled) {
    spdlog::info("[Hotkey] setEnabled({})", enabled);
    config_.enabled_ = enabled;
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
    spdlog::info("[Hotkey] callback set: {}", callback_ ? "YES" : "NO");
}

void HotkeyServiceImpl::onHotkey() const {
    spdlog::info("[Hotkey] onHotkey: enabled={}, hasCallback={}",
                 config_.enabled_, callback_ ? true : false);
    if (config_.enabled_ && callback_) {
        callback_();
    }
}

// ═══════════════════════════════════════════
// Win32 WndProc（通过 GWLP_USERDATA 获取实例）
// ═══════════════════════════════════════════

LRESULT CALLBACK HotkeyServiceImpl::WndProc_(HWND hwnd, UINT msg,
                                              WPARAM wp, LPARAM lp) {
    if (msg == WM_HOTKEY) {
        auto* self = reinterpret_cast<HotkeyServiceImpl*>(
            GetWindowLongPtr(hwnd, GWLP_USERDATA));
        spdlog::debug("[Hotkey] WM_HOTKEY received, self={}",
                      static_cast<void*>(self));
        if (self) {
            self->onHotkey();
        }
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ═══════════════════════════════════════════
// 辅助
// ═══════════════════════════════════════════

int HotkeyServiceImpl::toWin32Modifiers_(int wxModifiers) {
    int winMods = 0;
    if (wxModifiers & MOD_ALT)     winMods |= MOD_ALT;
    if (wxModifiers & MOD_CONTROL) winMods |= MOD_CONTROL;
    if (wxModifiers & MOD_SHIFT)   winMods |= MOD_SHIFT;
    if (wxModifiers & MOD_WIN)     winMods |= MOD_WIN;
    return winMods;
}

} // namespace lp

#endif // _WIN32
