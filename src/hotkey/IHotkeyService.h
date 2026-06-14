#pragma once

#include <functional>
#include "phrase/Models.h"

namespace lp {

/// 全局热键服务接口
class IHotkeyService {
public:
    using Callback = std::function<void()>;

    virtual ~IHotkeyService() = default;

    /// 注册全局热键
    /// @param modifiers 修饰键组合（MOD_ALT | MOD_CONTROL 等）
    /// @param key 虚拟键码
    /// @return true 注册成功
    virtual bool registerHotkey(int modifiers, int key) = 0;

    /// 注销当前热键
    virtual void unregisterHotkey() = 0;

    /// 修改热键组合（先注销再注册）
    /// @return true 修改成功
    virtual bool setHotkey(int modifiers, int key) = 0;

    /// 启用/暂停热键
    virtual void setEnabled(bool enabled) = 0;

    /// 查询热键是否启用
    virtual bool isEnabled() const = 0;

    /// 获取当前热键配置
    virtual HotkeyConfig getConfig() const = 0;

    /// 设置热键触发回调
    virtual void setCallback(Callback callback) = 0;
};

} // namespace lp
