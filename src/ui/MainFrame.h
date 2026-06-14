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

/// 浮窗主窗口
/// 无边框弹窗（FRAME_NO_TASKBAR | BORDER_NONE），失焦自动关闭
/// 布局：顶栏（分类标签 + 新增按钮）+ 主体（PhraseGridPanel）+ 底栏（搜索框 P1）
class MainFrame : public wxFrame {
public:
    MainFrame();

    /// 加载分类列表并重建标签栏
    void loadCategories(const std::vector<Column>& columns,
                        const std::string& selectedColumnId = "");

    /// 加载指定分类的常用语到网格
    void loadPhrases(const std::vector<Phrase>& phrases);

    /// 获取当前选中的分类 ID
    const std::string& selectedColumnId() const { return selectedColumnId_; }

    // ── 回调设置 ──
    void setOnCategorySelected(std::function<void(const std::string&)> callback);
    void setOnAddCategory(std::function<void()> callback);
    void setOnPhraseClick(std::function<void(const std::string&)> callback);
    void setOnPhraseRightClick(
        std::function<void(const std::string&, const wxPoint&)> callback);

    // ── 窗口控制 ──
    void showAtCenter();
    void showAtLastPosition();

private:
    /// 构建 UI 控件
    void buildUI_();

    /// 分类标签点击
    void onCategoryButton_(wxCommandEvent& event);

    /// 新增分类按钮点击
    void onAddCategory_(wxCommandEvent& event);

    /// 失焦事件
    void onKillFocus_(wxFocusEvent& event);

    /// 清除并重建分类标签
    void rebuildCategoryTabs_(const std::vector<Column>& columns);

    // ── 控件 ──
    wxPanel* mainPanel_ = nullptr;
    wxBoxSizer* categorySizer_ = nullptr;
    PhraseGridPanel* phraseGrid_ = nullptr;
    wxButton* addCategoryBtn_ = nullptr;

    // ── 状态 ──
    std::vector<std::string> categoryIds_;
    std::string selectedColumnId_;
    wxPoint lastPosition_;

    // ── 回调 ──
    std::function<void(const std::string&)> onCategorySelected_;
    std::function<void()> onAddCategoryCallback_;
    std::function<void(const std::string&)> onPhraseClick_;
    std::function<void(const std::string&, const wxPoint&)> onPhraseRightClick_;

    static constexpr int kDefaultWidth_ = 480;
    static constexpr int kDefaultHeight_ = 400;

    wxDECLARE_EVENT_TABLE();
};

} // namespace lp
