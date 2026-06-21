#pragma once

#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/button.h>
#include <wx/sizer.h>

#include <functional>
#include <string>
#include <vector>

#include "phrase/Models.h"

namespace lp {

class PhraseGridPanel;

/// 浮窗主窗口 — 无边框悬浮窗（WS_EX_NOACTIVATE | WS_EX_TOPMOST）
/// 布局：顶栏(分类标签 + — × 按钮) + 主体(4×N 网格 + "+" 卡片)
class MainFrame : public wxFrame {
public:
    MainFrame();

    void loadCategories(const std::vector<Column>& columns,
                        const std::string& selectedColumnId = "");
    void loadPhrases(const std::vector<Phrase>& phrases);

    const std::string& selectedColumnId() const { return selectedColumnId_; }

    void setOnCategorySelected(std::function<void(const std::string&)> cb);
    void setOnAddCategory(std::function<void()> cb);
    void setOnPhraseClick(std::function<void(const std::string&)> cb);
    void setOnPhraseRightClick(
        std::function<void(const std::string&, const wxPoint&)> cb);

    void showAtCenter();
    void showAtLastPosition();

private:
    void buildUI_();
    void onCategoryButton_(wxCommandEvent& event);
    void onAddCategory_(wxCommandEvent& event);
    void onMinimize_(wxCommandEvent& event);
    void onClose_(wxCommandEvent& event);

    // 拖动
    void onPanelMouseDown_(wxMouseEvent& event);
    void onPanelMouseMove_(wxMouseEvent& event);
    void onPanelMouseUp_(wxMouseEvent& event);

    // 网格右键
    void onGridRightClick_(wxMouseEvent& event);

    // Z-order: 确保浮窗在最顶层
    void ensureTopmost_();

    void rebuildCategoryTabs_(const std::vector<Column>& columns);
    void syncCategoryTabs_();

    wxPanel* mainPanel_ = nullptr;
    wxBoxSizer* categorySizer_ = nullptr;
    PhraseGridPanel* phraseGrid_ = nullptr;
    wxButton* addCategoryBtn_ = nullptr;
    wxButton* minimizeBtn_ = nullptr;
    wxButton* closeBtn_ = nullptr;

    std::vector<std::string> categoryIds_;
    std::string selectedColumnId_;
    wxPoint lastPosition_;
    bool dragging_ = false;
    wxPoint dragStart_;

    std::function<void(const std::string&)> onCategorySelected_;
    std::function<void()> onAddCategoryCallback_;
    std::function<void(const std::string&)> onPhraseClick_;
    std::function<void(const std::string&, const wxPoint&)> onPhraseRightClick_;

    static constexpr int kDefaultWidth_ = 520;
    static constexpr int kDefaultHeight_ = 210;
};

} // namespace lp
