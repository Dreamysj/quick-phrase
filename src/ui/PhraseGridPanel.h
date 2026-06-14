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

/// 常用语网格面板
/// 4 列布局，每行 4 个条目按钮，超出可垂直滚动
class PhraseGridPanel : public wxScrolledWindow {
public:
    PhraseGridPanel(wxWindow* parent, wxWindowID id = wxID_ANY);

    /// 加载常用语数据并渲染
    void loadPhrases(const std::vector<Phrase>& phrases);

    /// 清空网格
    void clearGrid();

    /// 设置左键点击回调（参数：phrase.id）
    void setOnPhraseClick(std::function<void(const std::string&)> callback);

    /// 设置右键回调（参数：phrase.id, screen position）
    void setOnPhraseRightClick(
        std::function<void(const std::string&, const wxPoint&)> callback);

private:
    /// 条目按钮点击
    void onButtonClick_(wxCommandEvent& event);

    /// 条目右键
    void onButtonRightClick_(wxMouseEvent& event);

    /// 从条目文本生成截断显示文本（前 15 字符）
    static std::string truncateText_(const std::string& text);

    /// 重新计算并设置滚动区域
    void recalcScroll_();

    wxGridSizer* gridSizer_ = nullptr;
    std::vector<wxButton*> buttons_;
    std::vector<std::string> phraseIds_;  // 与 buttons_ 一一对应
    std::vector<std::string> phraseTexts_;

    std::function<void(const std::string&)> onPhraseClick_;
    std::function<void(const std::string&, const wxPoint&)> onPhraseRightClick_;

    static constexpr int kColumns_ = 4;
    static constexpr int kButtonWidth_ = 110;
    static constexpr int kButtonHeight_ = 32;
    static constexpr int kMaxDisplayChars_ = 15;

    wxDECLARE_EVENT_TABLE();
};

} // namespace lp
