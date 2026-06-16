#include "ui/PhraseGridPanel.h"
#include "ui/wx_encoding.h"

#include <wx/stattext.h>
#include <spdlog/spdlog.h>

namespace lp {

wxBEGIN_EVENT_TABLE(PhraseGridPanel, wxScrolledWindow)
wxEND_EVENT_TABLE()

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
    spdlog::info("[PhraseGrid] loadPhrases: {} phrases", phrases.size());
    Freeze();
    clearGrid();

    if (phrases.empty()) {
        auto* emptyText = new wxStaticText(this, wxID_ANY,
            L"此分类暂无常用语\n右键点击可新增");
        emptyText->SetForegroundColour(wxColour(128, 128, 128));
        gridSizer_->Add(emptyText, 0, wxALIGN_CENTER | wxALL, 20);
        Thaw();
        Layout();
        spdlog::info("[PhraseGrid] showing empty state");
        return;
    }

    for (const auto& phrase : phrases) {
        const std::string displayText = truncateText_(phrase.text_);
        // 关键修复：UTF-8 → wxString
        wxString wxLabel = u8towx(displayText);

        auto* btn = new wxButton(this, wxID_ANY, wxLabel,
                                 wxDefaultPosition,
                                 wxSize(kButtonWidth_, kButtonHeight_),
                                 wxBU_LEFT);
        // 关键修复：tooltip 也用 UTF-8
        if (phrase.text_.size() > static_cast<size_t>(kMaxDisplayChars_)) {
            btn->SetToolTip(u8towx(phrase.text_));
        }

        gridSizer_->Add(btn, 0, wxEXPAND | wxALL, 2);

        btn->Bind(wxEVT_BUTTON, &PhraseGridPanel::onButtonClick_, this);
        btn->Bind(wxEVT_RIGHT_UP, &PhraseGridPanel::onButtonRightClick_, this);

        buttons_.push_back(btn);
        phraseIds_.push_back(phrase.id_);
        phraseTexts_.push_back(phrase.text_);
    }

    recalcScroll_();
    Thaw();
    Layout();
    spdlog::info("[PhraseGrid] loaded {} buttons", buttons_.size());
}

void PhraseGridPanel::setOnPhraseClick(
    std::function<void(const std::string&)> callback) {
    onPhraseClick_ = std::move(callback);
    spdlog::debug("[PhraseGrid] onPhraseClick set: {}", onPhraseClick_ ? "valid" : "NULL");
}

void PhraseGridPanel::setOnPhraseRightClick(
    std::function<void(const std::string&, const wxPoint&)> callback) {
    onPhraseRightClick_ = std::move(callback);
    spdlog::debug("[PhraseGrid] onPhraseRightClick set: {}", onPhraseRightClick_ ? "valid" : "NULL");
}

void PhraseGridPanel::onButtonClick_(wxCommandEvent& event) {
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i]->GetId() == event.GetId()) {
            spdlog::info("[PhraseGrid] button clicked: id={}", phraseIds_[i]);
            if (onPhraseClick_) {
                onPhraseClick_(phraseIds_[i]);
            } else {
                spdlog::warn("[PhraseGrid] onPhraseClick callback is NULL!");
            }
            return;
        }
    }
}

void PhraseGridPanel::onButtonRightClick_(wxMouseEvent& event) {
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i]->GetId() == event.GetId()) {
            spdlog::info("[PhraseGrid] button right-click: id={}", phraseIds_[i]);
            if (onPhraseRightClick_) {
                onPhraseRightClick_(phraseIds_[i],
                                    buttons_[i]->ClientToScreen(event.GetPosition()));
            } else {
                spdlog::warn("[PhraseGrid] onPhraseRightClick callback is NULL!");
            }
            return;
        }
    }
    event.Skip();
}

std::string PhraseGridPanel::truncateText_(const std::string& text) {
    if (text.size() <= static_cast<size_t>(kMaxDisplayChars_)) {
        return text;
    }
    return text.substr(0, kMaxDisplayChars_ - 1) + "\xe2\x80\xa6"; // UTF-8 ellipsis …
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
