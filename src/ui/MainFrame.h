#pragma once

#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/button.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>

#include <functional>
#include <string>
#include <vector>

#include "phrase/Models.h"

namespace lp {

class PhraseGridPanel;

/// 浮窗主窗口 — 无边框悬浮窗
/// 顶栏: 水平滚动分类标签 + ⚙ — ×
/// 主体: 4×2 固定网格 + 垂直滚动
class MainFrame : public wxFrame {
public:
    MainFrame();

    void loadCategories(const std::vector<Column>& columns,
                        const std::string& selectedColumnId = "");
    void loadPhrases(const std::vector<Phrase>& phrases);

    const std::string& selectedColumnId() const { return selectedColumnId_; }

    void setOnCategorySelected(std::function<void(const std::string&)> cb);
    void setOnAddCategory(std::function<void()> cb);
    void setOnSettings(std::function<void()> cb);
    void setOnPhraseClick(std::function<void(const std::string&)> cb);
    void setOnPhraseRightClick(
        std::function<void(const std::string&, const wxPoint&)> cb);
    void setOnCategoryRightClick(
        std::function<void(const std::string&, const wxPoint&)> cb);

    void showAtCenter();
    void showAtLastPosition();
    void ensureTopmost_();

private:
    void buildUI_();
    void onCategoryButton_(wxCommandEvent& event);
    void onAddCategory_(wxCommandEvent& event);
    void onCategoryRightClick_(wxMouseEvent& event);
    void onSettings_(wxCommandEvent& event);
    void onMinimize_(wxCommandEvent& event);
    void onClose_(wxCommandEvent& event);
    void onSize_(wxSizeEvent& event);

    void onPanelMouseDown_(wxMouseEvent& event);
    void onPanelMouseMove_(wxMouseEvent& event);
    void onPanelMouseUp_(wxMouseEvent& event);
    void onGridRightClick_(wxMouseEvent& event);

    void rebuildCategoryTabs_(const std::vector<Column>& columns);
    void syncCategoryTabs_();

    wxPanel* mainPanel_ = nullptr;
    wxPanel* titleBar_ = nullptr;       // 纯蓝空拖动栏
    wxPanel* controlBar_ = nullptr;     // 白色控件行
    wxScrolledWindow* categoryScroll_ = nullptr;
    wxBoxSizer* categorySizer_ = nullptr;
    PhraseGridPanel* phraseGrid_ = nullptr;
    wxButton* addCategoryBtn_ = nullptr;
    wxButton* settingsBtn_ = nullptr;
    wxButton* minimizeBtn_ = nullptr;
    wxButton* closeBtn_ = nullptr;

    std::vector<std::string> categoryIds_;
    std::string selectedColumnId_;
    wxPoint lastPosition_;
    bool dragging_ = false;
    bool showInProgress_ = false;
    wxPoint dragStart_;

    std::function<void(const std::string&)> onCategorySelected_;
    std::function<void()> onAddCategoryCallback_;
    std::function<void()> onSettingsCallback_;
    std::function<void(const std::string&)> onPhraseClick_;
    std::function<void(const std::string&, const wxPoint&)> onPhraseRightClick_;
    std::function<void(const std::string&, const wxPoint&)> onCategoryRightClickCb_;

    static constexpr int kDefaultWidth_ = 530;
    static constexpr int kDefaultHeight_ = 182;
};

} // namespace lp
