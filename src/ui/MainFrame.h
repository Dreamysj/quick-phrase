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

/// 浮窗主窗口 — 无边框弹窗
/// 布局：顶栏(分类标签+新增)+主体(短语网格)
class MainFrame : public wxFrame {
public:
    MainFrame();

    void loadCategories(const std::vector<Column>& columns,
                        const std::string& selectedColumnId = "");
    void loadPhrases(const std::vector<Phrase>& phrases);

    const std::string& selectedColumnId() const { return selectedColumnId_; }

    // 回调
    void setOnCategorySelected(std::function<void(const std::string&)> cb);
    void setOnAddCategory(std::function<void()> cb);
    void setOnPhraseClick(std::function<void(const std::string&)> cb);
    void setOnPhraseRightClick(
        std::function<void(const std::string&, const wxPoint&)> cb);

    // 窗口控制
    void showAtCenter();
    void showAtLastPosition();

private:
    void buildUI_();
    void onCategoryButton_(wxCommandEvent& event);
    void onAddCategory_(wxCommandEvent& event);

    // 焦点：用 ACTIVATE 替代 KILL_FOCUS
    void onActivate_(wxActivateEvent& event);

    // 拖动
    void onMouseLeftDown_(wxMouseEvent& event);
    void onMouseMotion_(wxMouseEvent& event);
    void onMouseLeftUp_(wxMouseEvent& event);

    void rebuildCategoryTabs_(const std::vector<Column>& columns);

    // 控件
    wxPanel* mainPanel_ = nullptr;
    wxBoxSizer* categorySizer_ = nullptr;
    PhraseGridPanel* phraseGrid_ = nullptr;
    wxButton* addCategoryBtn_ = nullptr;

    // 状态
    std::vector<std::string> categoryIds_;
    std::string selectedColumnId_;
    wxPoint lastPosition_;
    bool dragging_ = false;
    wxPoint dragStart_;

    // 回调
    std::function<void(const std::string&)> onCategorySelected_;
    std::function<void()> onAddCategoryCallback_;
    std::function<void(const std::string&)> onPhraseClick_;
    std::function<void(const std::string&, const wxPoint&)> onPhraseRightClick_;

    static constexpr int kDefaultWidth_ = 480;
    static constexpr int kDefaultHeight_ = 400;

    wxDECLARE_EVENT_TABLE();
};

} // namespace lp
