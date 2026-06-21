#include "ui/EditDialog.h"
#include "ui/wx_encoding.h"

#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/stattext.h>
#include <wx/msgdlg.h>
#include <spdlog/spdlog.h>

namespace lp {

wxBEGIN_EVENT_TABLE(EditDialog, wxDialog)
wxEND_EVENT_TABLE()

EditDialog::EditDialog(wxWindow* parent, const std::string& title,
                        const std::string& initialText)
    : wxDialog(parent, wxID_ANY, u8towx(title), wxDefaultPosition,
               wxSize(420, 280),
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER) {
    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    mainSizer->Add(new wxStaticText(this, wxID_ANY, L"常用语文本："),
                    0, wxALL, 8);

    // 关键修复：UTF-8 initialText → wxString
    textCtrl_ = new wxTextCtrl(this, wxID_ANY, u8towx(initialText),
                                wxDefaultPosition, wxSize(400, 160),
                                wxTE_MULTILINE);
    mainSizer->Add(textCtrl_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 8);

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

    // EVT_SHOW: HWND 此时已创建，SetWindowPos 才有效
    Bind(wxEVT_SHOW, [this](wxShowEvent& evt) {
        if (evt.IsShown()) {
#ifdef _WIN32
            SetWindowPos(GetHandle(), HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE);
#endif
            spdlog::debug("[EditDialog] topmost applied");
        }
        evt.Skip();
    });

    Bind(wxEVT_BUTTON, &EditDialog::onSave_, this, wxID_OK);
    Bind(wxEVT_BUTTON, &EditDialog::onCancel_, this, wxID_CANCEL);
    spdlog::debug("[EditDialog] created: title='{}'", title);
}

void EditDialog::onSave_(wxCommandEvent& /*event*/) {
    // 关键修复：wxString → UTF-8
    text_ = wx2u8(textCtrl_->GetValue());
    if (text_.empty()) {
        wxMessageBox(L"文本不能为空", L"提示", wxOK | wxICON_WARNING, this);
        return;
    }
    saved_ = true;
    spdlog::info("[EditDialog] saved: {} chars", text_.size());
    EndModal(wxID_OK);
}

void EditDialog::onCancel_(wxCommandEvent& /*event*/) {
    saved_ = false;
    spdlog::debug("[EditDialog] cancelled");
    EndModal(wxID_CANCEL);
}

} // namespace lp
