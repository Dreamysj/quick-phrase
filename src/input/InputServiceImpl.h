#pragma once

#include "input/IInputService.h"

namespace lp {

/// Win32 SendInput 文本注入实现
/// 使用 KEYEVENTF_UNICODE 逐字符发送，不触碰剪贴板
class InputServiceImpl : public IInputService {
public:
    bool sendText(const std::string& text) override;
};

} // namespace lp
