#include "ui/MainFrame.h"
#include "ui/PhraseGridPanel.h"
#include "ui/wx_encoding.h"

#include <wx/display.h>
#include <wx/tglbtn.h>
#include <spdlog/spdlog.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace lp {

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, wxString(),
              wxDefaultPosition,
              wxSize(kDefaultWidth_, kDefaultHeight_),
              wxFRAME_NO_TASKBAR | wxBORDER_NONE) {
    buildUI_();
    lastPosition_ = wxDefaultPosition;

    // WS_EX_NOACTIVATE | WS_EX_TOPMOST: 始终可见 + 不夺焦点
#ifdef _WIN32
    HWND hwnd = GetHandle();
    LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
    SetWindowLongPtr(hwnd, GWL_EXSTYLE,
                     exStyle | WS_EX_NOACTIVATE | WS_EX_TOPMOST);
#endif

    spdlog::info("[MainFrame] created");
}

void MainFrame::buildUI_() {
    mainPanel_ = new wxPanel(this, wxID_ANY);
    mainPanel_->SetBackgroundColour(
        wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));

    // 拖动事件
    mainPanel_->Bind(wxEVT_LEFT_DOWN, &MainFrame::onPanelMouseDown_, this);
    mainPanel_->Bind(wxEVT_MOTION, &MainFrame::onPanelMouseMove_, this);
    mainPanel_->Bind(wxEVT_LEFT_UP, &MainFrame::onPanelMouseUp_, this);

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // ═══ 顶栏：分类标签 + stretch + [—] [×] ═══
    auto* topBar = new wxBoxSizer(wxHORIZONTAL);

    categorySizer_ = new wxBoxSizer(wxHORIZONTAL);
    topBar->Add(categorySizer_, 0, wxALIGN_CENTER_VERTICAL);

    // 添加分类按钮（小 "+" 保留在标签栏末尾）
    addCategoryBtn_ = new wxButton(mainPanel_, wxID_ANY, L"+",
                                    wxDefaultPosition, wxSize(22, 22));
    addCategoryBtn_->SetToolTip(L"新增分类");
    addCategoryBtn_->Bind(wxEVT_BUTTON, &MainFrame::onAddCategory_, this);
    topBar->Add(addCategoryBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

    // 添加分类右键入口提示（标签栏空白处右键可管理分类）
    topBar->AddStretchSpacer();

    // 最小化按钮 "—"
    minimizeBtn_ = new wxButton(mainPanel_, wxID_ANY, L"—",
                                 wxDefaultPosition, wxSize(24, 22));
    minimizeBtn_->SetToolTip(L"最小化到托盘");
    minimizeBtn_->Bind(wxEVT_BUTTON, &MainFrame::onMinimize_, this);
    topBar->Add(minimizeBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    // 关闭按钮 "×"
    closeBtn_ = new wxButton(mainPanel_, wxID_ANY, L"×",
                              wxDefaultPosition, wxSize(24, 22));
    closeBtn_->SetToolTip(L"关闭浮窗（热键可重新打开）");
    closeBtn_->Bind(wxEVT_BUTTON, &MainFrame::onClose_, this);
    topBar->Add(closeBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    mainSizer->Add(topBar, 0, wxEXPAND | wxALL, 4);

    // ═══ 主体：4×N 网格 + 右键新增 ═══
    phraseGrid_ = new PhraseGridPanel(mainPanel_);
    phraseGrid_->Bind(wxEVT_RIGHT_UP, &MainFrame::onGridRightClick_, this);
    mainSizer->Add(phraseGrid_, 1, wxEXPAND | wxALL, 4);

    mainPanel_->SetSizer(mainSizer);

    auto* frameSizer = new wxBoxSizer(wxVERTICAL);
    frameSizer->Add(mainPanel_, 1, wxEXPAND);
    SetSizer(frameSizer);
    SetMinSize(wxSize(420, 160));
    spdlog::info("[MainFrame] UI built");
}

void MainFrame::loadCategories(const std::vector<Column>& columns,
                                const std::string& selectedColumnId) {
    spdlog::info("[MainFrame] loadCategories: {} cols, sel='{}'",
                 columns.size(), selectedColumnId);
    rebuildCategoryTabs_(columns);

    if (!selectedColumnId.empty()) {
        selectedColumnId_ = selectedColumnId;
    } else if (!columns.empty() && selectedColumnId_.empty()) {
        selectedColumnId_ = columns[0].id_;
    }

    syncCategoryTabs_();
    Layout();
    Refresh();
}

void MainFrame::rebuildCategoryTabs_(const std::vector<Column>& columns) {
    categoryIds_.clear();
    wxSizerItemList& items = categorySizer_->GetChildren();
    for (size_t i = items.size(); i > 0; --i) {
        auto* item = items[i - 1];
        if (item->IsWindow()) item->GetWindow()->Destroy();
    }

    for (const auto& col : columns) {
        auto* btn = new wxToggleButton(mainPanel_, wxID_ANY,
                                        u8towx(col.name_),
                                        wxDefaultPosition, wxSize(80, 26));
        btn->Bind(wxEVT_TOGGLEBUTTON, &MainFrame::onCategoryButton_, this);
        categorySizer_->Add(btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        categoryIds_.push_back(col.id_);
    }
    categorySizer_->Layout();
}

void MainFrame::loadPhrases(const std::vector<Phrase>& phrases) {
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
    SetPosition(wxPoint(
        screen.x + (screen.width - size.x) / 2,
        screen.y + (screen.height - size.y) / 2));
    lastPosition_ = GetPosition();
#ifdef _WIN32
    ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
    ensureTopmost_();
#else
    Show(true);
#endif
    spdlog::info("[MainFrame] shown at ({},{}) {}x{}",
                 GetPosition().x, GetPosition().y, size.x, size.y);
}

void MainFrame::showAtLastPosition() {
    if (lastPosition_ != wxDefaultPosition) SetPosition(lastPosition_);
    else { showAtCenter(); return; }
#ifdef _WIN32
    ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
    ensureTopmost_();
#else
    Show(true);
#endif
}

void MainFrame::onCategoryButton_(wxCommandEvent& event) {
    for (size_t i = 0; i < categoryIds_.size(); ++i) {
        if (i < categorySizer_->GetItemCount()) {
            auto* item = categorySizer_->GetItem(i);
            if (item && item->IsWindow()
                && item->GetWindow()->GetId() == event.GetId()) {
                selectedColumnId_ = categoryIds_[i];
                syncCategoryTabs_();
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
    if (onAddCategoryCallback_) onAddCategoryCallback_();
}

void MainFrame::onMinimize_(wxCommandEvent& /*event*/) {
    spdlog::info("[MainFrame] minimize -> taskbar");
    // —: 最小化到任务栏（临时加 WS_EX_APPWINDOW）
#ifdef _WIN32
    HWND hwnd = GetHandle();
    SetWindowLongPtr(hwnd, GWL_EXSTYLE,
        GetWindowLongPtr(hwnd, GWL_EXSTYLE) | WS_EX_APPWINDOW);
    ShowWindow(hwnd, SW_MINIMIZE);
#endif
}

void MainFrame::onClose_(wxCommandEvent& /*event*/) {
    spdlog::info("[MainFrame] close -> hide to tray");
    Hide();  // ×: 仅隐藏到托盘，无任务栏条目
}

// ═══════════════════════════════════════════
// Z-order: 每次显示后重确认 topmost
// ═══════════════════════════════════════════

void MainFrame::ensureTopmost_() {
#ifdef _WIN32
    HWND hwnd = GetHandle();
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
#endif
}

// ═══════════════════════════════════════════
// 拖动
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
// 网格右键 → 新增常用语
// ═══════════════════════════════════════════

void MainFrame::onGridRightClick_(wxMouseEvent& event) {
    const wxPoint screenPos = ClientToScreen(event.GetPosition());
    if (onPhraseRightClick_) onPhraseRightClick_("", screenPos);
}

} // namespace lp
