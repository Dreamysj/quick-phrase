#include "ui/MainFrame.h"
#include "ui/PhraseGridPanel.h"

#include <wx/display.h>
#include <wx/tglbtn.h>
#include <spdlog/spdlog.h>

namespace lp {

wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    EVT_ACTIVATE(MainFrame::onActivate_)
    EVT_LEFT_DOWN(MainFrame::onMouseLeftDown_)
    EVT_MOTION(MainFrame::onMouseMotion_)
    EVT_LEFT_UP(MainFrame::onMouseLeftUp_)
wxEND_EVENT_TABLE()

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "LightPhrase",
              wxDefaultPosition,
              wxSize(kDefaultWidth_, kDefaultHeight_),
              wxFRAME_NO_TASKBAR | wxBORDER_NONE | wxSTAY_ON_TOP) {
    buildUI_();
    lastPosition_ = wxDefaultPosition;
    spdlog::info("MainFrame created");
}

// ═══════════════════════════════════════════
// 构建 UI
// ═══════════════════════════════════════════

void MainFrame::buildUI_() {
    mainPanel_ = new wxPanel(this, wxID_ANY);
    mainPanel_->SetBackgroundColour(
        wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // ── 顶栏：分类标签 ──
    categorySizer_ = new wxBoxSizer(wxHORIZONTAL);
    mainSizer->Add(categorySizer_, 0, wxEXPAND | wxALL, 4);

    // ── "新增分类" 按钮 ──
    addCategoryBtn_ = new wxButton(mainPanel_, wxID_ANY, L"+",
                                    wxDefaultPosition, wxSize(32, 28));
    addCategoryBtn_->SetToolTip(L"新增分类（最多 10 个）");
    addCategoryBtn_->Bind(wxEVT_BUTTON, &MainFrame::onAddCategory_, this);
    categorySizer_->Add(addCategoryBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

    // ── 主体：网格面板 ──
    phraseGrid_ = new PhraseGridPanel(mainPanel_);
    mainSizer->Add(phraseGrid_, 1, wxEXPAND | wxALL, 4);

    mainPanel_->SetSizer(mainSizer);

    // 关键：让 panel 填满 frame 客户区
    auto* frameSizer = new wxBoxSizer(wxVERTICAL);
    frameSizer->Add(mainPanel_, 1, wxEXPAND);
    SetSizer(frameSizer);
}

// ═══════════════════════════════════════════
// 分类管理
// ═══════════════════════════════════════════

void MainFrame::loadCategories(const std::vector<Column>& columns,
                                const std::string& selectedColumnId) {
    rebuildCategoryTabs_(columns);

    if (!selectedColumnId.empty()) {
        selectedColumnId_ = selectedColumnId;
    } else if (!columns.empty() && selectedColumnId_.empty()) {
        selectedColumnId_ = columns[0].id_;
    }

    // 高亮当前选中分类
    for (size_t i = 0; i < categoryIds_.size(); ++i) {
        if (i < categorySizer_->GetItemCount()) {
            auto* item = categorySizer_->GetItem(i);
            if (item && item->IsWindow()) {
                auto* btn = dynamic_cast<wxToggleButton*>(item->GetWindow());
                if (btn) {
                    btn->SetValue(categoryIds_[i] == selectedColumnId_);
                }
            }
        }
    }

    Layout();
    Refresh();
}

void MainFrame::rebuildCategoryTabs_(const std::vector<Column>& columns) {
    categoryIds_.clear();
    wxSizerItemList& items = categorySizer_->GetChildren();
    for (size_t i = items.size(); i > 0; --i) {
        auto* item = items[i - 1];
        if (item->IsWindow() && item->GetWindow() != addCategoryBtn_) {
            item->GetWindow()->Destroy();
        }
    }

    for (const auto& col : columns) {
        auto* btn = new wxToggleButton(mainPanel_, wxID_ANY, col.name_,
                                        wxDefaultPosition, wxSize(80, 28));
        btn->Bind(wxEVT_TOGGLEBUTTON, &MainFrame::onCategoryButton_, this);
        categorySizer_->Insert(categorySizer_->GetItemCount() - 1, btn,
                               0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        categoryIds_.push_back(col.id_);
    }

    categorySizer_->Layout();
}

// ═══════════════════════════════════════════
// 常用语加载
// ═══════════════════════════════════════════

void MainFrame::loadPhrases(const std::vector<Phrase>& phrases) {
    phraseGrid_->loadPhrases(phrases);
}

// ═══════════════════════════════════════════
// 回调设置
// ═══════════════════════════════════════════

void MainFrame::setOnCategorySelected(
    std::function<void(const std::string&)> cb) {
    onCategorySelected_ = std::move(cb);
}

void MainFrame::setOnAddCategory(std::function<void()> cb) {
    onAddCategoryCallback_ = std::move(cb);
}

void MainFrame::setOnPhraseClick(
    std::function<void(const std::string&)> cb) {
    onPhraseClick_ = std::move(cb);
    phraseGrid_->setOnPhraseClick(cb);
}

void MainFrame::setOnPhraseRightClick(
    std::function<void(const std::string&, const wxPoint&)> cb) {
    onPhraseRightClick_ = std::move(cb);
    phraseGrid_->setOnPhraseRightClick(cb);
}

// ═══════════════════════════════════════════
// 窗口显示
// ═══════════════════════════════════════════

void MainFrame::showAtCenter() {
    // 先计算布局，再获取正确尺寸
    Layout();
    Fit();
    const wxSize size = GetSize();
    const wxDisplay display(wxDisplay::GetFromWindow(this));
    const wxRect screen = display.GetClientArea();
    const int x = screen.x + (screen.width - size.x) / 2;
    const int y = screen.y + (screen.height - size.y) / 2;
    SetPosition(wxPoint(x, y));
    lastPosition_ = GetPosition();
    Show(true);
    Raise();
}

void MainFrame::showAtLastPosition() {
    if (lastPosition_ != wxDefaultPosition) {
        SetPosition(lastPosition_);
    } else {
        showAtCenter();
        return;
    }
    Show(true);
    Raise();
}

// ═══════════════════════════════════════════
// 分类标签点击
// ═══════════════════════════════════════════

void MainFrame::onCategoryButton_(wxCommandEvent& event) {
    for (size_t i = 0; i < categoryIds_.size(); ++i) {
        if (i < categorySizer_->GetItemCount()) {
            auto* item = categorySizer_->GetItem(i);
            if (item && item->IsWindow()
                && item->GetWindow()->GetId() == event.GetId()) {
                selectedColumnId_ = categoryIds_[i];
                if (onCategorySelected_) {
                    onCategorySelected_(selectedColumnId_);
                }
                return;
            }
        }
    }
}

void MainFrame::onAddCategory_(wxCommandEvent& /*event*/) {
    if (onAddCategoryCallback_) {
        onAddCategoryCallback_();
    }
}

// ═══════════════════════════════════════════
// 焦点管理：用 ACTIVATE 替代 KILL_FOCUS
// 只有窗口真正失活（用户点击窗外）才关闭
// ═══════════════════════════════════════════

void MainFrame::onActivate_(wxActivateEvent& event) {
    if (!event.GetActive()) {
        // 窗口失活 → 用户点击了窗外
        spdlog::debug("MainFrame deactivated — hiding");
        Hide();
    }
    event.Skip();
}

// ═══════════════════════════════════════════
// 拖动支持
// ═══════════════════════════════════════════

void MainFrame::onMouseLeftDown_(wxMouseEvent& event) {
    dragging_ = true;
    dragStart_ = ClientToScreen(event.GetPosition());
    CaptureMouse();
}

void MainFrame::onMouseMotion_(wxMouseEvent& event) {
    if (!dragging_) return;
    const wxPoint current = ClientToScreen(event.GetPosition());
    const wxPoint delta = current - dragStart_;
    SetPosition(GetPosition() + delta);
    dragStart_ = current;
    lastPosition_ = GetPosition();
}

void MainFrame::onMouseLeftUp_(wxMouseEvent& /*event*/) {
    if (dragging_) {
        dragging_ = false;
        if (HasCapture()) ReleaseMouse();
    }
}

} // namespace lp
