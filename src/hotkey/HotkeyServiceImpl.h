#pragma once

#include "hotkey/IHotkeyService.h"

// Windows 前置声明
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace lp {

/// Win32 全局热键实现
/// 主方案: RegisterHotKey + WM_HOTKEY
/// 降级方案: WH_KEYBOARD_LL (P1 实现)
class HotkeyServiceImpl : public IHotkeyService {
public:
    HotkeyServiceImpl();
    ~HotkeyServiceImpl() override;

    bool registerHotkey(int modifiers, int key) override;
    void unregisterHotkey() override;
    bool setHotkey(int modifiers, int key) override;
    void setEnabled(bool enabled) override;
    bool isEnabled() const override;
    HotkeyConfig getConfig() const override;
    void setCallback(Callback callback) override;

    /// 处理 WM_HOTKEY 消息（由消息循环调用）
    void onHotkey() const;

    /// 获取当前注册的热键 ID（用于 WM_HOTKEY 匹配）
    int hotkeyId() const { return hotkeyId_; }

private:
    /// 将 modifiers 转换为 Win32 MOD_ALT/MOD_CONTROL 等
    static int toWin32Modifiers_(int wxModifiers);

    static constexpr int kHotkeyId_ = 1;

    HotkeyConfig config_;
    Callback callback_;
    int hotkeyId_ = kHotkeyId_;
    bool registered_ = false;
};

} // namespace lp

#endif // _WIN32
