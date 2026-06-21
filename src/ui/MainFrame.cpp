#include "ui/MainFrame.h"
#include "ui/PhraseGridPanel.h"
#include "ui/wx_encoding.h"

#include <wx/display.h>
#include <wx/tglbtn.h>
#include <wx/statline.h>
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

    mainPanel_->Bind(wxEVT_LEFT_DOWN, &MainFrame::onPanelMouseDown_, this);
    mainPanel_->Bind(wxEVT_MOTION, &MainFrame::onPanelMouseMove_, this);
    mainPanel_->Bind(wxEVT_LEFT_UP, &MainFrame::onPanelMouseUp_, this);

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // ═══ 顶栏：水平滚动分类 + 固定右侧按钮 ═══
    auto* topBar = new wxBoxSizer(wxHORIZONTAL);

    // 分类滚动容器
    categoryScroll_ = new wxScrolledWindow(mainPanel_, wxID_ANY,
        wxDefaultPosition, wxDefaultSize, wxHSCROLL);
    categoryScroll_->SetScrollRate(10, 0);
    categorySizer_ = new wxBoxSizer(wxHORIZONTAL);
    categoryScroll_->SetSizer(categorySizer_);
    topBar->Add(categoryScroll_, 1, wxEXPAND | wxRIGHT, 4);

    // 新增分类按钮（放在滚动区域内末尾）
    addCategoryBtn_ = new wxButton(categoryScroll_, wxID_ANY, L"+",
                                    wxDefaultPosition, wxSize(22, 22));
    addCategoryBtn_->SetToolTip(L"新增分类");
    addCategoryBtn_->Bind(wxEVT_BUTTON, &MainFrame::onAddCategory_, this);
    // 一次性加入 sizer，rebuildCategoryTabs_ 不再操作此按钮
    categorySizer_->Add(addCategoryBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

    // 固定右侧按钮
    settingsBtn_ = new wxButton(mainPanel_, wxID_ANY, L"⚙",
                                 wxDefaultPosition, wxSize(24, 22));
    settingsBtn_->SetToolTip(L"设置");
    settingsBtn_->Bind(wxEVT_BUTTON, &MainFrame::onSettings_, this);
    topBar->Add(settingsBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    minimizeBtn_ = new wxButton(mainPanel_, wxID_ANY, L"—",
                                 wxDefaultPosition, wxSize(24, 22));
    minimizeBtn_->SetToolTip(L"最小化到任务栏");
    minimizeBtn_->Bind(wxEVT_BUTTON, &MainFrame::onMinimize_, this);
    topBar->Add(minimizeBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    closeBtn_ = new wxButton(mainPanel_, wxID_ANY, L"×",
                              wxDefaultPosition, wxSize(24, 22));
    closeBtn_->SetToolTip(L"关闭到托盘");
    closeBtn_->Bind(wxEVT_BUTTON, &MainFrame::onClose_, this);
    topBar->Add(closeBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    mainSizer->Add(topBar, 0, wxEXPAND | wxALL, 6);

    // ═══ 分隔线 ═══
    auto* sep = new wxStaticLine(mainPanel_, wxID_ANY);
    mainSizer->Add(sep, 0, wxEXPAND | wxLEFT | wxRIGHT, 4);

    // ═══ 主体：4×2 固定网格 ═══
    phraseGrid_ = new PhraseGridPanel(mainPanel_);
    phraseGrid_->Bind(wxEVT_RIGHT_UP, &MainFrame::onGridRightClick_, this);
    mainSizer->Add(phraseGrid_, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);

    mainPanel_->SetSizer(mainSizer);

    auto* frameSizer = new wxBoxSizer(wxVERTICAL);
    frameSizer->Add(mainPanel_, 1, wxEXPAND);
    SetSizer(frameSizer);
    SetMinSize(wxSize(440, 140));
    spdlog::info("[MainFrame] UI built");
}

void MainFrame::loadCategories(const std::vector<Column>& columns,
                                const std::string& selectedColumnId) {
    rebuildCategoryTabs_(columns);

    if (!selectedColumnId.empty()) {
        selectedColumnId_ = selectedColumnId;
    } else if (!columns.empty() && selectedColumnId_.empty()) {
        selectedColumnId_ = columns[0].id_;
    }
    syncCategoryTabs_();
    Layout();
    Refresh();
    spdlog::info("[MainFrame] {} categories loaded", columns.size());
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

    // 先添加标签，再在末尾追加 "+" 按钮
    for (const auto& col : columns) {
        auto* btn = new wxToggleButton(categoryScroll_, wxID_ANY,
                                        u8towx(col.name_),
                                        wxDefaultPosition, wxSize(80, 26));
        btn->Bind(wxEVT_TOGGLEBUTTON, &MainFrame::onCategoryButton_, this);
        categorySizer_->Add(btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        categoryIds_.push_back(col.id_);
    }
    // addCategoryBtn_ 已在 buildUI_ 中一次性加入 categorySizer_，此处不再操作

    categorySizer_->Layout();
    categoryScroll_->SetVirtualSize(categorySizer_->GetMinSize());
    categoryScroll_->Layout();
}

void MainFrame::loadPhrases(const std::vector<Phrase>& phrases) {
    phraseGrid_->loadPhrases(phrases);
}

void MainFrame::setOnCategorySelected(
    std::function<void(const std::string&)> cb) { onCategorySelected_ = std::move(cb); }

void MainFrame::setOnAddCategory(std::function<void()> cb) {
    onAddCategoryCallback_ = std::move(cb);
}

void MainFrame::setOnSettings(std::function<void()> cb) {
    onSettingsCallback_ = std::move(cb);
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
#endif
}

void MainFrame::showAtLastPosition() {
    if (lastPosition_ != wxDefaultPosition) SetPosition(lastPosition_);
    else { showAtCenter(); return; }
#ifdef _WIN32
    ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
    ensureTopmost_();
#endif
}

void MainFrame::ensureTopmost_() {
#ifdef _WIN32
    SetWindowPos(GetHandle(), HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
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

void MainFrame::onAddCategory_(wxCommandEvent&) {
    if (onAddCategoryCallback_) onAddCategoryCallback_();
}
void MainFrame::onSettings_(wxCommandEvent&) {
    if (onSettingsCallback_) onSettingsCallback_();
}
void MainFrame::onMinimize_(wxCommandEvent&) {
#ifdef _WIN32
    HWND hwnd = GetHandle();
    SetWindowLongPtr(hwnd, GWL_EXSTYLE,
        GetWindowLongPtr(hwnd, GWL_EXSTYLE) | WS_EX_APPWINDOW);
    ShowWindow(hwnd, SW_MINIMIZE);
#endif
}
void MainFrame::onClose_(wxCommandEvent&) { Hide(); }

// ═══ 拖动 ═══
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
void MainFrame::onPanelMouseUp_(wxMouseEvent&) {
    if (dragging_) {
        dragging_ = false;
        if (mainPanel_->HasCapture()) mainPanel_->ReleaseMouse();
    }
}
void MainFrame::onGridRightClick_(wxMouseEvent& event) {
    const wxPoint sp = ClientToScreen(event.GetPosition());
    if (onPhraseRightClick_) onPhraseRightClick_("", sp);
}

} // namespace lp
