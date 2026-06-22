#include "ui/TrayManager.h"

#include <wx/icon.h>
#include <wx/artprov.h>
#include <wx/stdpaths.h>
#include <wx/filename.h>
#include <spdlog/spdlog.h>

namespace lp {

wxBEGIN_EVENT_TABLE(TrayManager, wxTaskBarIcon)
    EVT_TASKBAR_LEFT_UP(TrayManager::onLeftClick_)
wxEND_EVENT_TABLE()

TrayManager::TrayManager() {
    spdlog::info("TrayManager created");
}

TrayManager::~TrayManager() {
    spdlog::info("TrayManager destroyed");
}

void TrayManager::setOnShowCallback(std::function<void()> callback) {
    onShow_ = std::move(callback);
}

void TrayManager::setOnExitCallback(std::function<void()> callback) {
    onExit_ = std::move(callback);
}

void TrayManager::setOnToggleHotkeyCallback(std::function<void()> callback) {
    onToggleHotkey_ = std::move(callback);
}

void TrayManager::setOnSettingsCallback(std::function<void()> callback) {
    onSettings_ = std::move(callback);
}

void TrayManager::updateIcon(bool hotkeyEnabled) {
    wxIcon icon;
    // 使用 exe 所在目录的绝对路径，避免工作目录变化导致加载失败
    wxString exeDir = wxFileName(wxStandardPaths::Get().GetExecutablePath()).GetPath();
    if (!icon.LoadFile(exeDir + "/png/app图标.png", wxBITMAP_TYPE_PNG)) {
        // 加载失败时退回内建占位符
        icon.CopyFromBitmap(wxArtProvider::GetBitmap(
            hotkeyEnabled ? wxART_EXECUTABLE_FILE : wxART_TIP,
            wxART_OTHER, wxSize(16, 16)));
    }
    if (icon.IsOk()) {
        SetIcon(icon, L"LightPhrase");
    }
}

void TrayManager::updateHotkeyMenuItem(bool hotkeyEnabled) {
    if (toggleHotkeyItem_) {
        toggleHotkeyItem_->SetItemLabel(
            hotkeyEnabled ? L"暂停快捷键" : L"启用快捷键");
    }
}

wxMenu* TrayManager::CreatePopupMenu() {
    popupMenu_ = new wxMenu();
    popupMenu_->Append(wxID_HIGHEST + 1, L"显示主界面");
    popupMenu_->AppendSeparator();
    popupMenu_->Append(wxID_HIGHEST + 4, L"设置");
    popupMenu_->AppendSeparator();
    toggleHotkeyItem_ = popupMenu_->Append(
        wxID_HIGHEST + 2, L"暂停快捷键");
    popupMenu_->AppendSeparator();
    popupMenu_->Append(wxID_EXIT, L"退出");

    // 绑定事件
    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        if (onShow_) onShow_();
    }, wxID_HIGHEST + 1);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        if (onSettings_) onSettings_();
    }, wxID_HIGHEST + 4);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        if (onToggleHotkey_) onToggleHotkey_();
    }, wxID_HIGHEST + 2);

    Bind(wxEVT_MENU, [this](wxCommandEvent&) {
        if (onExit_) onExit_();
    }, wxID_EXIT);

    return popupMenu_;
}

void TrayManager::onLeftClick_(wxTaskBarIconEvent& /*event*/) {
    if (onShow_) {
        onShow_();
    }
}

} // namespace lp
