#pragma once

#include <wx/dialog.h>
#include <wx/textctrl.h>
#include <string>

namespace lp {

/// 编辑/新增常用语对话框
/// 多行文本框，预填原文或为空
class EditDialog : public wxDialog {
public:
    /// @param parent 父窗口
    /// @param title 对话框标题
    /// @param initialText 预填文本（新增时为空）
    EditDialog(wxWindow* parent, const std::string& title,
               const std::string& initialText = "");

    /// 获取编辑后的文本
    const std::string& getText() const { return text_; }

    /// 是否点击了"保存"
    bool isSaved() const { return saved_; }

private:
    void onSave_(wxCommandEvent& event);
    void onCancel_(wxCommandEvent& event);

    wxTextCtrl* textCtrl_ = nullptr;
    std::string text_;
    bool saved_ = false;

    wxDECLARE_EVENT_TABLE();
};

} // namespace lp
