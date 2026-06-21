#pragma once

#include <wx/taskbar.h>
#include <wx/menu.h>

namespace lp {

/// 系统托盘管理器
/// 左键单击：恢复主界面
/// 右键菜单：显示主界面 / 暂停快捷键 / 退出
class TrayManager : public wxTaskBarIcon {
public:
    TrayManager();
    ~TrayManager() override;

    /// 设置"显示主界面"回调
    void setOnShowCallback(std::function<void()> callback);

    /// 设置"退出"回调
    void setOnExitCallback(std::function<void()> callback);

    /// 设置"切换热键启用状态"回调
    void setOnToggleHotkeyCallback(std::function<void()> callback);

    /// 设置"打开设置"回调
    void setOnSettingsCallback(std::function<void()> callback);

    /// 更新托盘图标（启用/暂停状态）
    void updateIcon(bool hotkeyEnabled);

    /// 更新菜单中热键切换项的文本
    void updateHotkeyMenuItem(bool hotkeyEnabled);

    // ── wxTaskBarIcon 覆写 ──
    wxMenu* CreatePopupMenu() override;

private:
    void onLeftClick_(wxTaskBarIconEvent& event);

    std::function<void()> onShow_;
    std::function<void()> onExit_;
    std::function<void()> onToggleHotkey_;
    std::function<void()> onSettings_;

    wxMenu* popupMenu_ = nullptr;
    wxMenuItem* toggleHotkeyItem_ = nullptr;

    wxDECLARE_EVENT_TABLE();
};

} // namespace lp
