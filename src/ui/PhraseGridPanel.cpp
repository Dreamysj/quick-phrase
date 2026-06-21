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
    SetScrollRate(0, kButtonHeight_ + 4);  // 行级滚动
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
            L"此分类暂无常用语\n点击下方 + 按钮新增");
        emptyText->SetForegroundColour(wxColour(128, 128, 128));
        gridSizer_->Add(emptyText, 0, wxALIGN_CENTER | wxALL, 20);
    } else {
        for (const auto& phrase : phrases) {
            wxString wxLabel = u8towx(truncateText_(phrase.text_));

            auto* btn = new wxButton(this, wxID_ANY, wxLabel,
                                     wxDefaultPosition,
                                     wxSize(kButtonWidth_, kButtonHeight_),
                                     wxBU_LEFT);
            btn->SetToolTip(u8towx(phrase.text_));
            gridSizer_->Add(btn, 0, wxALIGN_LEFT | wxALL, 2);

            btn->Bind(wxEVT_BUTTON, &PhraseGridPanel::onButtonClick_, this);
            btn->Bind(wxEVT_RIGHT_UP, &PhraseGridPanel::onButtonRightClick_, this);

            buttons_.push_back(btn);
            phraseIds_.push_back(phrase.id_);
            phraseTexts_.push_back(phrase.text_);
        }
    }

    // 末位 "+" 卡片（新增入口）
    if (buttons_.size() < static_cast<size_t>(kMaxPhrases_)) {
        addPlusCard_();
    }

    recalcScroll_();
    Thaw();
    Layout();
    spdlog::info("[PhraseGrid] {} btns + plus card", buttons_.size() - 1);
}

void PhraseGridPanel::addPlusCard_() {
    auto* plusBtn = new wxButton(this, wxID_ANY, L"+",
                                  wxDefaultPosition,
                                  wxSize(kButtonWidth_, kButtonHeight_));
    plusBtn->SetToolTip(L"新增常用语");
    plusBtn->Bind(wxEVT_BUTTON, &PhraseGridPanel::onButtonClick_, this);
    gridSizer_->Add(plusBtn, 0, wxALIGN_LEFT | wxALL, 2);

    buttons_.push_back(plusBtn);
    phraseIds_.push_back("");       // 空 ID → 新增
    phraseTexts_.push_back("+");
}

void PhraseGridPanel::setOnPhraseClick(
    std::function<void(const std::string&)> cb) {
    onPhraseClick_ = std::move(cb);
}

void PhraseGridPanel::setOnPhraseRightClick(
    std::function<void(const std::string&, const wxPoint&)> cb) {
    onPhraseRightClick_ = std::move(cb);
}

void PhraseGridPanel::onButtonClick_(wxCommandEvent& event) {
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i]->GetId() == event.GetId()) {
            spdlog::info("[PhraseGrid] click: id='{}'", phraseIds_[i]);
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
            spdlog::info("[PhraseGrid] rightClick: id='{}'", phraseIds_[i]);
            if (onPhraseRightClick_) {
                onPhraseRightClick_(phraseIds_[i],
                    buttons_[i]->ClientToScreen(event.GetPosition()));
            }
            return;
        }
    }
    event.Skip();
}

std::string PhraseGridPanel::truncateText_(const std::string& text) {
    int charCount = 0;
    size_t bytePos = 0;
    const size_t len = text.size();
    while (bytePos < len && charCount < kMaxDisplayChars_) {
        const unsigned char c = static_cast<unsigned char>(text[bytePos]);
        if (c < 0x80)       bytePos += 1;
        else if (c < 0xE0)  bytePos += 2;
        else if (c < 0xF0)  bytePos += 3;
        else                bytePos += 4;
        ++charCount;
    }
    if (bytePos >= len) return text;
    return text.substr(0, bytePos) + "\xe2\x80\xa6";
}

void PhraseGridPanel::recalcScroll_() {
    static constexpr int kVisibleRows = 2;
    const int rows = static_cast<int>(
        (buttons_.size() + kColumns_ - 1) / kColumns_);
    const int totalHeight = rows * (kButtonHeight_ + 4);
    const int fixedHeight = kVisibleRows * (kButtonHeight_ + 4);
    SetVirtualSize(kButtonWidth_ * kColumns_ + 20, totalHeight);
    SetMinSize(wxSize(kButtonWidth_ * kColumns_ + 20,
                       std::min(totalHeight, fixedHeight)));
    // 移除 SetMaxSize — 网格填满窗口剩余空间，滚动条轨道更长
}

} // namespace lp
