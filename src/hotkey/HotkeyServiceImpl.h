#pragma once

#include "hotkey/IHotkeyService.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace lp {

/// Win32 全局热键实现
/// 使用 HWND_MESSAGE 消息窗口接收 WM_HOTKEY，避免 DispatchMessage NULL-hwnd 丢弃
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

    void onHotkey() const;

private:
    void createMessageWindow_();
    void destroyMessageWindow_();
    static int toWin32Modifiers_(int wxModifiers);
    static LRESULT CALLBACK WndProc_(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    static constexpr const wchar_t* kWindowClass_ = L"LightPhraseHotkeyMsg";
    static constexpr int kHotkeyId_ = 1;

    HWND msgHwnd_ = nullptr;
    HotkeyConfig config_;
    Callback callback_;
    bool registered_ = false;
};

} // namespace lp

#endif // _WIN32
