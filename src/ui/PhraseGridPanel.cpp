#include "ui/PhraseGridPanel.h"
#include "ui/wx_encoding.h"

#include <wx/stattext.h>
#include <spdlog/spdlog.h>

namespace lp {

PhraseGridPanel::PhraseGridPanel(wxWindow* parent, wxWindowID id)
    : wxScrolledWindow(parent, id, wxDefaultPosition, wxDefaultSize,
                       wxVSCROLL | wxTAB_TRAVERSAL) {
    gridSizer_ = new wxGridSizer(kColumns_, 2, 4);
    SetSizer(gridSizer_);
    SetScrollRate(0, kButtonHeight_ + 4);
    spdlog::debug("[PhraseGrid] created");
}

void PhraseGridPanel::clearGrid() {
    DestroyChildren();
    buttons_.clear();
    phraseIds_.clear();
    phraseTexts_.clear();
}

void PhraseGridPanel::loadPhrases(const std::vector<Phrase>& phrases) {
    spdlog::info("[PhraseGrid] loadPhrases: {}", phrases.size());
    Freeze();
    clearGrid();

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
        const std::string display = truncateText_(phrase.text_);
        wxString wxLabel = u8towx(display);

        auto* btn = new wxButton(this, wxID_ANY, wxLabel,
                                 wxDefaultPosition,
                                 wxSize(kButtonWidth_, kButtonHeight_),
                                 wxBU_LEFT | wxBU_EXACTFIT);

        // tooltip 显示全文
        btn->SetToolTip(u8towx(phrase.text_));

        gridSizer_->Add(btn, 0, wxEXPAND | wxALL, 2);

        btn->Bind(wxEVT_BUTTON, &PhraseGridPanel::onButtonClick_, this);
        btn->Bind(wxEVT_RIGHT_UP, &PhraseGridPanel::onButtonRightClick_, this);

        buttons_.push_back(btn);
        phraseIds_.push_back(phrase.id_);
        phraseTexts_.push_back(phrase.text_);

        spdlog::debug("[PhraseGrid] btn[{}]: label='{}', full='{}'",
                      buttons_.size() - 1, display, phrase.text_);
    }

    recalcScroll_();
    Thaw();
    Layout();
    spdlog::info("[PhraseGrid] {} buttons rendered", buttons_.size());
}

void PhraseGridPanel::setOnPhraseClick(
    std::function<void(const std::string&)> cb) {
    onPhraseClick_ = std::move(cb);
    spdlog::debug("[PhraseGrid] onClick set: {}", onPhraseClick_ ? "YES" : "NO");
}

void PhraseGridPanel::setOnPhraseRightClick(
    std::function<void(const std::string&, const wxPoint&)> cb) {
    onPhraseRightClick_ = std::move(cb);
    spdlog::debug("[PhraseGrid] onRightClick set: {}", onPhraseRightClick_ ? "YES" : "NO");
}

void PhraseGridPanel::onButtonClick_(wxCommandEvent& event) {
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i]->GetId() == event.GetId()) {
            spdlog::info("[PhraseGrid] click: id={}, text='{}'",
                         phraseIds_[i], phraseTexts_[i]);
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
            spdlog::info("[PhraseGrid] rightClick: id={}", phraseIds_[i]);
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
// UTF-8 安全截断：按 code point 数截断，不切割多字节字符
// ═══════════════════════════════════════════

std::string PhraseGridPanel::truncateText_(const std::string& text) {
    int charCount = 0;
    size_t bytePos = 0;
    const size_t len = text.size();

    while (bytePos < len && charCount < kMaxDisplayChars_) {
        const unsigned char c = static_cast<unsigned char>(text[bytePos]);
        if (c < 0x80) {
            bytePos += 1;        // ASCII
        } else if (c < 0xE0) {
            bytePos += 2;        // 2-byte UTF-8
        } else if (c < 0xF0) {
            bytePos += 3;        // 3-byte UTF-8 (CJK)
        } else {
            bytePos += 4;        // 4-byte UTF-8
        }
        ++charCount;
    }

    if (bytePos >= len) {
        return text;  // 文本不超过 kMaxDisplayChars_ 字符
    }
    return text.substr(0, bytePos) + "\xe2\x80\xa6";  // UTF-8 "…"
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
