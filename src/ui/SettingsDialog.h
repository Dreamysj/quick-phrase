#pragma once

#include <wx/dialog.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/stattext.h>
#include <string>
#include <functional>

#include "phrase/Models.h"

namespace lp {

/// 独立设置对话框 — 正常激活窗口（非悬浮），可接收键盘输入
class SettingsDialog : public wxDialog {
public:
    SettingsDialog(wxWindow* parent,
                   const HotkeyConfig& hotkeyCfg,
                   const std::string& dataPath);

    HotkeyConfig getHotkeyConfig() const { return hotkeyCfg_; }
    std::string getDataPath() const { return dataPath_; }
    bool isSaved() const { return saved_; }

private:
    void buildUI_();
    void onModifyHotkey_(wxCommandEvent& event);
    void onBrowsePath_(wxCommandEvent& event);
    void onSave_(wxCommandEvent& event);
    void onCancel_(wxCommandEvent& event);

    // 将修饰键转为人读字符串
    static std::string hotkeyToString_(const HotkeyConfig& cfg);

    HotkeyConfig hotkeyCfg_;
    std::string dataPath_;
    bool saved_ = false;

    wxStaticText* hotkeyLabel_ = nullptr;
    wxTextCtrl* pathCtrl_ = nullptr;
    wxCheckBox* hotkeyEnabledCb_ = nullptr;
};

} // namespace lp
