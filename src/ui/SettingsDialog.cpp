#include "ui/SettingsDialog.h"
#include "ui/wx_encoding.h"

#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/stattext.h>
#include <wx/statline.h>
#include <wx/dirdlg.h>
#include <wx/msgdlg.h>
#include <wx/textdlg.h>
#include <spdlog/spdlog.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace lp {

SettingsDialog::SettingsDialog(wxWindow* parent,
                               const HotkeyConfig& hotkeyCfg,
                               const std::string& dataPath)
    : wxDialog(parent, wxID_ANY, L"设置", wxDefaultPosition,
               wxSize(380, 230),
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
      hotkeyCfg_(hotkeyCfg),
      dataPath_(dataPath) {
    buildUI_();

#ifdef _WIN32
    // 独立 topmost 窗口，正常激活接收键盘输入
    SetWindowPos(GetHandle(), HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE);
#endif
    spdlog::info("[SettingsDialog] created");
}

void SettingsDialog::buildUI_() {
    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // ── 热键 ──
    auto* hotkeySizer = new wxBoxSizer(wxHORIZONTAL);
    hotkeySizer->Add(new wxStaticText(this, wxID_ANY, L"快捷键："),
                     0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    hotkeyLabel_ = new wxStaticText(this, wxID_ANY,
        u8towx(hotkeyToString_(hotkeyCfg_)));
    hotkeySizer->Add(hotkeyLabel_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    auto* modifyBtn = new wxButton(this, wxID_ANY, L"修改",
                                    wxDefaultPosition, wxSize(60, 24));
    modifyBtn->Bind(wxEVT_BUTTON, &SettingsDialog::onModifyHotkey_, this);
    hotkeySizer->Add(modifyBtn, 0);

    mainSizer->Add(hotkeySizer, 0, wxEXPAND | wxALL, 12);

    // ── 启用/暂停 ──
    hotkeyEnabledCb_ = new wxCheckBox(this, wxID_ANY, L"启用快捷键");
    hotkeyEnabledCb_->SetValue(hotkeyCfg_.enabled_);
    mainSizer->Add(hotkeyEnabledCb_, 0, wxLEFT | wxRIGHT | wxBOTTOM, 12);

    mainSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 8);

    // ── 数据路径 ──
    auto* pathLabel = new wxStaticText(this, wxID_ANY, L"数据文件路径：");
    mainSizer->Add(pathLabel, 0, wxLEFT | wxRIGHT | wxTOP, 12);

    auto* pathSizer = new wxBoxSizer(wxHORIZONTAL);
    pathCtrl_ = new wxTextCtrl(this, wxID_ANY, u8towx(dataPath_),
                                wxDefaultPosition, wxDefaultSize,
                                wxTE_READONLY);
    pathSizer->Add(pathCtrl_, 1, wxEXPAND | wxRIGHT, 4);

    auto* browseBtn = new wxButton(this, wxID_ANY, L"浏览...");
    browseBtn->Bind(wxEVT_BUTTON, &SettingsDialog::onBrowsePath_, this);
    pathSizer->Add(browseBtn, 0);

    mainSizer->Add(pathSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12);

    // ── 底部按钮 ──
    auto* btnSizer = new wxBoxSizer(wxHORIZONTAL);
    btnSizer->AddStretchSpacer();
    auto* cancelBtn = new wxButton(this, wxID_CANCEL, L"取消");
    auto* saveBtn = new wxButton(this, wxID_OK, L"保存");
    saveBtn->SetDefault();
    btnSizer->Add(cancelBtn, 0, wxRIGHT, 8);
    btnSizer->Add(saveBtn, 0);
    mainSizer->Add(btnSizer, 0, wxEXPAND | wxALL, 12);

    SetSizer(mainSizer);

    Bind(wxEVT_BUTTON, &SettingsDialog::onSave_, this, wxID_OK);
    Bind(wxEVT_BUTTON, &SettingsDialog::onCancel_, this, wxID_CANCEL);
}

void SettingsDialog::onModifyHotkey_(wxCommandEvent&) {
    // 简单实现：弹出输入框让用户输入修饰键和按键值
    wxMessageBox(
        L"请在下方输入框中设置新快捷键\n"
        L"格式示例: Ctrl+Alt+\\ 或 Alt+F1\n"
        L"（P1 阶段使用文本输入，后续可改为按键捕获）",
        L"修改快捷键", wxOK | wxCENTRE, this);

    wxTextEntryDialog dlg(this,
        L"请输入修饰键组合（Ctrl/Alt/Shift/Win）\n"
        L"例如: Ctrl+Alt 或 Alt", L"修改快捷键", L"Ctrl+Alt");

    if (dlg.ShowModal() != wxID_OK) return;

    const std::string modsStr = dlg.GetValue().ToStdString();
    int modifiers = 0;
    if (modsStr.find("Ctrl") != std::string::npos)  modifiers |= MOD_CONTROL;
    if (modsStr.find("Alt") != std::string::npos)   modifiers |= MOD_ALT;
    if (modsStr.find("Shift") != std::string::npos)  modifiers |= MOD_SHIFT;
    if (modsStr.find("Win") != std::string::npos)    modifiers |= MOD_WIN;

    // 必须包含 Ctrl 或 Alt
    if (!(modifiers & (MOD_CONTROL | MOD_ALT))) {
        wxMessageBox(L"快捷键必须包含 Ctrl 或 Alt 至少之一",
                     L"提示", wxOK | wxICON_WARNING, this);
        return;
    }

    wxTextEntryDialog keyDlg(this,
        L"请输入按键（例如 \\ 或 F1）：", L"按键");
    if (keyDlg.ShowModal() != wxID_OK) return;

    // 简单按键解析
    const std::string keyStr = keyDlg.GetValue().ToStdString();
    int vk = 0;
    if (keyStr == "\\" || keyStr == "OEM_5")       vk = VK_OEM_5;
    else if (keyStr == "F1")                        vk = VK_F1;
    else if (keyStr == "F2")                        vk = VK_F2;
    else if (keyStr == "F3")                        vk = VK_F3;
    else if (keyStr == "F4")                        vk = VK_F4;
    else if (keyStr.size() == 1)                    vk = toupper(keyStr[0]);

    if (vk == 0) {
        wxMessageBox(L"无法识别按键: " + keyStr,
                     L"错误", wxOK | wxICON_ERROR, this);
        return;
    }

    hotkeyCfg_.modifiers_ = modifiers;
    hotkeyCfg_.key_ = vk;
    hotkeyLabel_->SetLabel(u8towx(hotkeyToString_(hotkeyCfg_)));
    spdlog::info("[Settings] hotkey changed: mods={}, key={}", modifiers, vk);
}

void SettingsDialog::onBrowsePath_(wxCommandEvent&) {
    wxDirDialog dlg(this, L"选择数据文件目录");
    if (dlg.ShowModal() == wxID_OK) {
        dataPath_ = dlg.GetPath().ToStdString() + "\\phrases.json";
        pathCtrl_->SetValue(u8towx(dataPath_));
        spdlog::info("[Settings] data path changed: {}", dataPath_);
    }
}

void SettingsDialog::onSave_(wxCommandEvent&) {
    hotkeyCfg_.enabled_ = hotkeyEnabledCb_->GetValue();
    saved_ = true;
    spdlog::info("[Settings] saved");
    EndModal(wxID_OK);
}

void SettingsDialog::onCancel_(wxCommandEvent&) {
    saved_ = false;
    spdlog::debug("[Settings] cancelled");
    EndModal(wxID_CANCEL);
}

std::string SettingsDialog::hotkeyToString_(const HotkeyConfig& cfg) {
    std::string s;
    if (cfg.modifiers_ & MOD_CONTROL) s += "Ctrl+";
    if (cfg.modifiers_ & MOD_ALT)     s += "Alt+";
    if (cfg.modifiers_ & MOD_SHIFT)   s += "Shift+";
    if (cfg.modifiers_ & MOD_WIN)     s += "Win+";
    // 常见按键
    if (cfg.key_ == VK_OEM_5)         s += "\\";
    else if (cfg.key_ >= VK_F1 && cfg.key_ <= VK_F12) s += "F" + std::to_string(cfg.key_ - VK_F1 + 1);
    else s += static_cast<char>(cfg.key_);
    return s;
}

} // namespace lp
