#pragma once

#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/tooltip.h>

#include <functional>
#include <string>
#include <vector>

#include "phrase/Models.h"

namespace lp {

/// 常用语网格面板 — 4 列横扁卡片 + 末位 "+" 新增入口
class PhraseGridPanel : public wxScrolledWindow {
public:
    PhraseGridPanel(wxWindow* parent, wxWindowID id = wxID_ANY);

    void loadPhrases(const std::vector<Phrase>& phrases);
    void clearGrid();

    void setOnPhraseClick(std::function<void(const std::string&)> callback);
    void setOnPhraseRightClick(
        std::function<void(const std::string&, const wxPoint&)> callback);

private:
    void onButtonClick_(wxCommandEvent& event);
    void onButtonRightClick_(wxMouseEvent& event);

    static std::string truncateText_(const std::string& text);
    void recalcScroll_();
    void addPlusCard_();

    wxGridSizer* gridSizer_ = nullptr;
    std::vector<wxButton*> buttons_;
    std::vector<std::string> phraseIds_;
    std::vector<std::string> phraseTexts_;

    std::function<void(const std::string&)> onPhraseClick_;
    std::function<void(const std::string&, const wxPoint&)> onPhraseRightClick_;

    static constexpr int kColumns_ = 4;
    static constexpr int kButtonWidth_ = 110;
    static constexpr int kButtonHeight_ = 28;
    static constexpr int kMaxDisplayChars_ = 15;
    static constexpr int kMaxPhrases_ = 200;
};

} // namespace lp
