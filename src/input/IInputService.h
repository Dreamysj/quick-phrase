#pragma once

#include <string>

namespace lp {

/// 文本注入服务接口（基础设施层）
class IInputService {
public:
    virtual ~IInputService() = default;

    /// 将文本通过键盘模拟注入到当前焦点窗口
    /// 不触碰系统剪贴板
    /// @param text 要发送的文本（支持 Unicode）
    /// @return true 全部字符发送成功
    virtual bool sendText(const std::string& text) = 0;
};

} // namespace lp
