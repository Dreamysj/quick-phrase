#include "ui/EditDialog.h"

#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/stattext.h>
#include <wx/msgdlg.h>

namespace lp {

wxBEGIN_EVENT_TABLE(EditDialog, wxDialog)
    // 事件通过 Bind 绑定
wxEND_EVENT_TABLE()

EditDialog::EditDialog(wxWindow* parent, const std::string& title,
                        const std::string& initialText)
    : wxDialog(parent, wxID_ANY, title, wxDefaultPosition,
               wxSize(420, 280),
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER) {
    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // 提示文字
    mainSizer->Add(new wxStaticText(this, wxID_ANY, L"常用语文本："),
                    0, wxALL, 8);

    // 多行文本输入框
    textCtrl_ = new wxTextCtrl(this, wxID_ANY, initialText,
                                wxDefaultPosition, wxSize(400, 160),
                                wxTE_MULTILINE);
    mainSizer->Add(textCtrl_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

    // 按钮行
    auto* btnSizer = new wxBoxSizer(wxHORIZONTAL);
    auto* cancelBtn = new wxButton(this, wxID_CANCEL, L"取消");
    auto* saveBtn = new wxButton(this, wxID_OK, L"保存");
    saveBtn->SetDefault();
    btnSizer->AddStretchSpacer();
    btnSizer->Add(cancelBtn, 0, wxRIGHT, 8);
    btnSizer->Add(saveBtn, 0);
    mainSizer->Add(btnSizer, 0, wxEXPAND | wxALL, 8);

    SetSizer(mainSizer);
    textCtrl_->SetFocus();

    // 绑定事件
    Bind(wxEVT_BUTTON, &EditDialog::onSave_, this, wxID_OK);
    Bind(wxEVT_BUTTON, &EditDialog::onCancel_, this, wxID_CANCEL);
}

void EditDialog::onSave_(wxCommandEvent& /*event*/) {
    text_ = textCtrl_->GetValue().ToStdString();
    // 检查非空
    if (text_.empty()) {
        wxMessageBox(L"文本不能为空", L"提示", wxOK | wxICON_WARNING, this);
        return;
    }
    saved_ = true;
    EndModal(wxID_OK);
}

void EditDialog::onCancel_(wxCommandEvent& /*event*/) {
    saved_ = false;
    EndModal(wxID_CANCEL);
}

} // namespace lp
