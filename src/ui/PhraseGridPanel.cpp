#include "ui/PhraseGridPanel.h"

#include <wx/stattext.h>
#include <spdlog/spdlog.h>

namespace lp {

wxBEGIN_EVENT_TABLE(PhraseGridPanel, wxScrolledWindow)
    // 按钮事件通过 Bind 动态绑定，不在事件表中声明
wxEND_EVENT_TABLE()

PhraseGridPanel::PhraseGridPanel(wxWindow* parent, wxWindowID id)
    : wxScrolledWindow(parent, id, wxDefaultPosition, wxDefaultSize,
                       wxVSCROLL | wxTAB_TRAVERSAL) {
    gridSizer_ = new wxGridSizer(kColumns_, 2, 4);
    SetSizer(gridSizer_);
    SetScrollRate(0, kButtonHeight_ + 4);
    spdlog::debug("PhraseGridPanel created");
}

void PhraseGridPanel::clearGrid() {
    // 销毁所有子控件（按钮 + 空状态文本等）
    DestroyChildren();
    buttons_.clear();
    phraseIds_.clear();
    phraseTexts_.clear();
}

void PhraseGridPanel::loadPhrases(const std::vector<Phrase>& phrases) {
    Freeze();
    clearGrid();

    // 空状态提示
    if (phrases.empty()) {
        auto* emptyText = new wxStaticText(this, wxID_ANY,
            L"此分类暂无常用语\n右键点击可新增");
        emptyText->SetForegroundColour(wxColour(128, 128, 128));
        gridSizer_->Add(emptyText, 0, wxALIGN_CENTER | wxALL, 20);
        Thaw();
        Layout();
        return;
    }

    for (const auto& phrase : phrases) {
        const std::string displayText = truncateText_(phrase.text_);

        auto* btn = new wxButton(this, wxID_ANY, displayText,
                                 wxDefaultPosition,
                                 wxSize(kButtonWidth_, kButtonHeight_),
                                 wxBU_LEFT);
        // 设置完整文本为 tooltip
        if (phrase.text_.size() > static_cast<size_t>(kMaxDisplayChars_)) {
            btn->SetToolTip(phrase.text_);
        }

        gridSizer_->Add(btn, 0, wxEXPAND | wxALL, 2);

        // 绑定事件
        btn->Bind(wxEVT_BUTTON, &PhraseGridPanel::onButtonClick_, this);
        btn->Bind(wxEVT_RIGHT_UP, &PhraseGridPanel::onButtonRightClick_, this);

        buttons_.push_back(btn);
        phraseIds_.push_back(phrase.id_);
        phraseTexts_.push_back(phrase.text_);
    }

    recalcScroll_();
    Thaw();
    Layout();
    spdlog::debug("PhraseGridPanel loaded {} phrases", phrases.size());
}

void PhraseGridPanel::setOnPhraseClick(
    std::function<void(const std::string&)> callback) {
    onPhraseClick_ = std::move(callback);
}

void PhraseGridPanel::setOnPhraseRightClick(
    std::function<void(const std::string&, const wxPoint&)> callback) {
    onPhraseRightClick_ = std::move(callback);
}

// ═══════════════════════════════════════════
// 事件处理
// ═══════════════════════════════════════════

void PhraseGridPanel::onButtonClick_(wxCommandEvent& event) {
    const int idx = event.GetId() - wxID_LOWEST - 1;
    // 找到被点击的按钮索引
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i]->GetId() == event.GetId()) {
            if (onPhraseClick_) {
                onPhraseClick_(phraseIds_[i]);
            }
            return;
        }
    }
}

void PhraseGridPanel::onButtonRightClick_(wxMouseEvent& event) {
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i]->GetId() == event.GetId()) {
            if (onPhraseRightClick_) {
                onPhraseRightClick_(phraseIds_[i],
                                    buttons_[i]->ClientToScreen(event.GetPosition()));
            }
            return;
        }
    }
    event.Skip();
}

// ═══════════════════════════════════════════
// 辅助
// ═══════════════════════════════════════════

std::string PhraseGridPanel::truncateText_(const std::string& text) {
    if (text.size() <= static_cast<size_t>(kMaxDisplayChars_)) {
        return text;
    }
    // 简单按字符截断（对于 CJK 字符可能存在宽度问题，P1 优化）
    return text.substr(0, kMaxDisplayChars_ - 1) + "…"; // … ellipsis
}

void PhraseGridPanel::recalcScroll_() {
    const int rows = static_cast<int>(
        (buttons_.size() + kColumns_ - 1) / kColumns_);
    const int totalHeight = rows * (kButtonHeight_ + 4);
    const int targetHeight = std::min(totalHeight, 350);
    SetVirtualSize(kButtonWidth_ * kColumns_ + 20, totalHeight);
    SetMinSize(wxSize(kButtonWidth_ * kColumns_ + 20, targetHeight));
}

} // namespace lp
