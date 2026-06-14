#pragma once

#include <string>

namespace lp {

/// UI 控制器接口
class IUIController {
public:
    virtual ~IUIController() = default;

    /// 弹出浮窗主界面
    virtual void showPopup() = 0;

    /// 关闭浮窗
    virtual void hidePopup() = 0;

    /// 刷新指定分类的网格显示
    /// @param columnId 分类 ID
    virtual void refreshGrid(const std::string& columnId) = 0;

    /// 显示系统托盘图标
    virtual void showTrayIcon() = 0;

    /// 更新托盘图标状态（启用/暂停）
    /// @param enabled true 启用样式，false 暂停样式
    virtual void updateTrayStatus(bool enabled) = 0;
};

} // namespace lp
