#pragma once

namespace lp {

/// 应用生命周期管理接口
class IApplication {
public:
    virtual ~IApplication() = default;

    /// 初始化：创建模块、注册热键、加载数据
    /// @return true 初始化成功
    virtual bool initialize() = 0;

    /// 进入主消息循环
    /// @return 退出码
    virtual int run() = 0;

    /// 保存数据、注销热键、清理资源
    virtual void shutdown() = 0;

    /// 显示主窗口（浮窗）
    virtual void showMainWindow() = 0;

    /// 隐藏主窗口
    virtual void hideMainWindow() = 0;
};

} // namespace lp
