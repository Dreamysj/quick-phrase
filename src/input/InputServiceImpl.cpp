#include "input/InputServiceImpl.h"

#include <spdlog/spdlog.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace lp {

bool InputServiceImpl::sendText(const std::string& text) {
    if (text.empty()) {
        return true;
    }

#ifdef _WIN32
    // 将 UTF-8 文本转换为 UTF-16（Windows Unicode）
    const int wideLen = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                             static_cast<int>(text.size()),
                                             nullptr, 0);
    if (wideLen <= 0) {
        spdlog::error("MultiByteToWideChar failed for text length {}", text.size());
        return false;
    }

    std::vector<wchar_t> wideText(wideLen + 1);
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                        wideText.data(), wideLen);
    wideText[wideLen] = L'\0';

    // 逐字符通过 SendInput 发送
    std::vector<INPUT> inputs;
    inputs.reserve(wideLen * 2); // 每个字符：按下 + 释放

    for (int i = 0; i < wideLen; ++i) {
        const wchar_t ch = wideText[i];

        if (ch == L'\n') {
            // 换行符：先检查前一个是否为 \r（CRLF 处理）
            if (i > 0 && wideText[i - 1] == L'\r') {
                continue; // \r\n 已由 \r 的 VK_RETURN 处理
            }
            // 单独的 \n（LF），发送 Enter 键
            INPUT down = {};
            down.type = INPUT_KEYBOARD;
            down.ki.wVk = VK_RETURN;
            inputs.push_back(down);

            INPUT up = {};
            up.type = INPUT_KEYBOARD;
            up.ki.wVk = VK_RETURN;
            up.ki.dwFlags = KEYEVENTF_KEYUP;
            inputs.push_back(up);
        } else if (ch == L'\r') {
            // 回车符 → 发送 Enter 键
            INPUT down = {};
            down.type = INPUT_KEYBOARD;
            down.ki.wVk = VK_RETURN;
            inputs.push_back(down);

            INPUT up = {};
            up.type = INPUT_KEYBOARD;
            up.ki.wVk = VK_RETURN;
            up.ki.dwFlags = KEYEVENTF_KEYUP;
            inputs.push_back(up);
        } else {
            // 普通 Unicode 字符
            INPUT down = {};
            down.type = INPUT_KEYBOARD;
            down.ki.dwFlags = KEYEVENTF_UNICODE;
            down.ki.wScan = ch;
            inputs.push_back(down);

            INPUT up = {};
            up.type = INPUT_KEYBOARD;
            up.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
            up.ki.wScan = ch;
            inputs.push_back(up);
        }
    }

    const UINT sent = SendInput(static_cast<UINT>(inputs.size()),
                                 inputs.data(), sizeof(INPUT));
    if (sent != inputs.size()) {
        spdlog::warn("SendInput: sent {}/{} events", sent, inputs.size());
        return false;
    }

    spdlog::debug("Text sent: {} chars", wideLen);
    return true;
#else
    spdlog::error("sendText not implemented for this platform");
    return false;
#endif
}

} // namespace lp
