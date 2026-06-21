#include "ui/MainFrame.h"
#include "ui/PhraseGridPanel.h"
#include "ui/wx_encoding.h"

#include <wx/display.h>
#include <wx/tglbtn.h>
#include <spdlog/spdlog.h>

namespace lp {

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, wxString(),
              wxDefaultPosition,
              wxSize(kDefaultWidth_, kDefaultHeight_),
              wxFRAME_NO_TASKBAR | wxBORDER_NONE) {
    buildUI_();
    lastPosition_ = wxDefaultPosition;

    // WS_EX_NOACTIVATE: 浮窗显示时不夺取系统焦点
    HWND hwnd = GetHandle();
    LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
    SetWindowLongPtr(hwnd, GWL_EXSTYLE, exStyle | WS_EX_NOACTIVATE);

    spdlog::info("[MainFrame] created");
}

void MainFrame::buildUI_() {
    mainPanel_ = new wxPanel(this, wxID_ANY);
    mainPanel_->SetBackgroundColour(
        wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));

    // 拖动：绑定在 panel 上（panel 覆盖整个 frame 客户区）
    mainPanel_->Bind(wxEVT_LEFT_DOWN, &MainFrame::onPanelMouseDown_, this);
    mainPanel_->Bind(wxEVT_MOTION, &MainFrame::onPanelMouseMove_, this);
    mainPanel_->Bind(wxEVT_LEFT_UP, &MainFrame::onPanelMouseUp_, this);

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // 顶栏：分类标签
    categorySizer_ = new wxBoxSizer(wxHORIZONTAL);
    mainSizer->Add(categorySizer_, 0, wxEXPAND | wxALL, 4);

    // "+" 按钮
    addCategoryBtn_ = new wxButton(mainPanel_, wxID_ANY, L"+",
                                    wxDefaultPosition, wxSize(32, 28));
    addCategoryBtn_->SetToolTip(L"新增分类（最多 10 个）");
    addCategoryBtn_->Bind(wxEVT_BUTTON, &MainFrame::onAddCategory_, this);
    categorySizer_->Add(addCategoryBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

    // 主体：网格面板 — 右键新增常用语
    phraseGrid_ = new PhraseGridPanel(mainPanel_);
    phraseGrid_->Bind(wxEVT_RIGHT_UP, &MainFrame::onGridRightClick_, this);
    mainSizer->Add(phraseGrid_, 1, wxEXPAND | wxALL, 4);

    mainPanel_->SetSizer(mainSizer);

    auto* frameSizer = new wxBoxSizer(wxVERTICAL);
    frameSizer->Add(mainPanel_, 1, wxEXPAND);
    SetSizer(frameSizer);
    SetMinSize(wxSize(480, 180));  // 最小尺寸：至少显示 2 行按钮
    spdlog::info("[MainFrame] UI built");
}

void MainFrame::loadCategories(const std::vector<Column>& columns,
                                const std::string& selectedColumnId) {
    spdlog::info("[MainFrame] loadCategories: {} columns, sel='{}'",
                 columns.size(), selectedColumnId);
    rebuildCategoryTabs_(columns);

    if (!selectedColumnId.empty()) {
        selectedColumnId_ = selectedColumnId;
    } else if (!columns.empty() && selectedColumnId_.empty()) {
        selectedColumnId_ = columns[0].id_;
    }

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
    spdlog::info("[MainFrame] loadCategories done, selected='{}'", selectedColumnId_);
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
        wxString label = u8towx(col.name_);
        auto* btn = new wxToggleButton(mainPanel_, wxID_ANY, label,
                                        wxDefaultPosition, wxSize(80, 28));
        btn->Bind(wxEVT_TOGGLEBUTTON, &MainFrame::onCategoryButton_, this);
        categorySizer_->Insert(categorySizer_->GetItemCount() - 1, btn,
                               0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        categoryIds_.push_back(col.id_);
    }
    categorySizer_->Layout();
}

void MainFrame::loadPhrases(const std::vector<Phrase>& phrases) {
    spdlog::info("[MainFrame] loadPhrases: {} items", phrases.size());
    phraseGrid_->loadPhrases(phrases);
}

void MainFrame::setOnCategorySelected(
    std::function<void(const std::string&)> cb) {
    onCategorySelected_ = std::move(cb);
}

void MainFrame::setOnAddCategory(std::function<void()> cb) {
    onAddCategoryCallback_ = std::move(cb);
}

void MainFrame::setOnPhraseClick(
    std::function<void(const std::string&)> cb) {
    onPhraseClick_ = cb;
    phraseGrid_->setOnPhraseClick(cb);
}

void MainFrame::setOnPhraseRightClick(
    std::function<void(const std::string&, const wxPoint&)> cb) {
    onPhraseRightClick_ = cb;
    phraseGrid_->setOnPhraseRightClick(cb);
}

void MainFrame::showAtCenter() {
    spdlog::info("[MainFrame] showAtCenter");
    Layout();
    SetSize(wxSize(kDefaultWidth_, kDefaultHeight_));
    const wxSize size = GetSize();
    const wxDisplay display(wxDisplay::GetFromWindow(this));
    const wxRect screen = display.GetClientArea();
    const int x = screen.x + (screen.width - size.x) / 2;
    const int y = screen.y + (screen.height - size.y) / 2;
    SetPosition(wxPoint(x, y));
    lastPosition_ = GetPosition();
    ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
    spdlog::info("[MainFrame] visible at ({},{}), {}x{}", x, y, size.x, size.y);
}

void MainFrame::showAtLastPosition() {
    if (lastPosition_ != wxDefaultPosition) {
        SetPosition(lastPosition_);
    } else {
        showAtCenter();
        return;
    }
    ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
}

void MainFrame::onCategoryButton_(wxCommandEvent& event) {
    for (size_t i = 0; i < categoryIds_.size(); ++i) {
        if (i < categorySizer_->GetItemCount()) {
            auto* item = categorySizer_->GetItem(i);
            if (item && item->IsWindow()
                && item->GetWindow()->GetId() == event.GetId()) {
                selectedColumnId_ = categoryIds_[i];
                // 互斥 — 取消其他标签高亮
                syncCategoryTabs_();
                spdlog::info("[MainFrame] category: {}", selectedColumnId_);
                if (onCategorySelected_) onCategorySelected_(selectedColumnId_);
                return;
            }
        }
    }
}

void MainFrame::syncCategoryTabs_() {
    for (size_t i = 0; i < categoryIds_.size(); ++i) {
        if (i < categorySizer_->GetItemCount()) {
            auto* item = categorySizer_->GetItem(i);
            if (item && item->IsWindow()) {
                auto* btn = dynamic_cast<wxToggleButton*>(item->GetWindow());
                if (btn) btn->SetValue(categoryIds_[i] == selectedColumnId_);
            }
        }
    }
}

void MainFrame::onAddCategory_(wxCommandEvent& /*event*/) {
    spdlog::info("[MainFrame] addCategory clicked");
    if (onAddCategoryCallback_) onAddCategoryCallback_();
}

// ═══════════════════════════════════════════
// 拖动实现（挂在 mainPanel_ 上）
// ═══════════════════════════════════════════

void MainFrame::onPanelMouseDown_(wxMouseEvent& event) {
    dragging_ = true;
    dragStart_ = ClientToScreen(event.GetPosition());
    mainPanel_->CaptureMouse();
}

void MainFrame::onPanelMouseMove_(wxMouseEvent& event) {
    if (!dragging_) return;
    const wxPoint current = ClientToScreen(event.GetPosition());
    SetPosition(GetPosition() + (current - dragStart_));
    dragStart_ = current;
    lastPosition_ = GetPosition();
}

void MainFrame::onPanelMouseUp_(wxMouseEvent& /*event*/) {
    if (dragging_) {
        dragging_ = false;
        if (mainPanel_->HasCapture()) mainPanel_->ReleaseMouse();
    }
}

// ═══════════════════════════════════════════
// 空分类右键 → 新增常用语
// ═══════════════════════════════════════════

void MainFrame::onGridRightClick_(wxMouseEvent& event) {
    spdlog::info("[MainFrame] grid right-click at ({},{})",
                 event.GetX(), event.GetY());
    // 委托给 PhraseGrid 的回调
    if (onPhraseRightClick_) {
        onPhraseRightClick_("", wxPoint(-1, -1)); // 空 id 表示新增
    }
}

} // namespace lp
