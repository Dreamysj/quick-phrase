#include "ui/MainFrame.h"
#include "ui/PhraseGridPanel.h"
#include "ui/wx_encoding.h"

#include <wx/display.h>
#include <wx/tglbtn.h>
#include <wx/statline.h>
#include <wx/icon.h>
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

    // 任务栏图标（"—" 最小化后显示在任务栏）
    wxIcon appIcon;
    if (appIcon.LoadFile("png/app图标.png", wxBITMAP_TYPE_PNG)) {
        SetIcon(appIcon);
        spdlog::info("[MainFrame] app icon loaded for taskbar");
    } else {
        spdlog::warn("[MainFrame] failed to load app icon from png/");
    }

#ifdef _WIN32
    HWND hwnd = GetHandle();
    LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
    SetWindowLongPtr(hwnd, GWL_EXSTYLE,
                     exStyle | WS_EX_NOACTIVATE | WS_EX_TOPMOST);
#endif
    spdlog::info("[MainFrame] created");
}

void MainFrame::buildUI_() {
    // ═══ 第 1 层：纯蓝色拖动栏（无控件） ═══
    titleBar_ = new wxPanel(this, wxID_ANY);
    titleBar_->SetBackgroundColour(wxColour(0, 120, 215));
    titleBar_->SetMinSize(wxSize(-1, 22));
    titleBar_->Bind(wxEVT_LEFT_DOWN, &MainFrame::onPanelMouseDown_, this);
    titleBar_->Bind(wxEVT_MOTION, &MainFrame::onPanelMouseMove_, this);
    titleBar_->Bind(wxEVT_LEFT_UP, &MainFrame::onPanelMouseUp_, this);

    // ═══ 第 2 层：白色控件行 ═══
    controlBar_ = new wxPanel(this, wxID_ANY);
    controlBar_->SetMinSize(wxSize(-1, 36));

    auto* topBar = new wxBoxSizer(wxHORIZONTAL);

    // 分类滚动容器
    categoryScroll_ = new wxScrolledWindow(controlBar_, wxID_ANY,
        wxDefaultPosition, wxDefaultSize, wxHSCROLL);
    categoryScroll_->SetScrollRate(10, 0);
    categoryScroll_->SetMinSize(wxSize(-1, 46));
    categorySizer_ = new wxBoxSizer(wxHORIZONTAL);
    categoryScroll_->SetSizer(categorySizer_);
    topBar->Add(categoryScroll_, 1, wxEXPAND | wxRIGHT, 4);

    // 新增分类按钮
    addCategoryBtn_ = new wxButton(controlBar_, wxID_ANY, L"+",
                                    wxDefaultPosition, wxSize(22, 22));
    addCategoryBtn_->SetToolTip(L"新增分类");
    addCategoryBtn_->Bind(wxEVT_BUTTON, &MainFrame::onAddCategory_, this);
    topBar->Add(addCategoryBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

    // 固定右侧按钮
    settingsBtn_ = new wxButton(controlBar_, wxID_ANY, L"⚙",
                                 wxDefaultPosition, wxSize(24, 22));
    settingsBtn_->SetToolTip(L"设置");
    settingsBtn_->Bind(wxEVT_BUTTON, &MainFrame::onSettings_, this);
    topBar->Add(settingsBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    minimizeBtn_ = new wxButton(controlBar_, wxID_ANY, L"—",
                                 wxDefaultPosition, wxSize(24, 22));
    minimizeBtn_->SetToolTip(L"最小化到任务栏");
    minimizeBtn_->Bind(wxEVT_BUTTON, &MainFrame::onMinimize_, this);
    topBar->Add(minimizeBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    closeBtn_ = new wxButton(controlBar_, wxID_ANY, L"×",
                              wxDefaultPosition, wxSize(24, 22));
    closeBtn_->SetToolTip(L"关闭到托盘");
    closeBtn_->Bind(wxEVT_BUTTON, &MainFrame::onClose_, this);
    topBar->Add(closeBtn_, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 2);

    controlBar_->SetSizer(topBar);

    // ═══ 第 3 层：内容区（系统默认色） ═══
    mainPanel_ = new wxPanel(this, wxID_ANY);

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // 分隔线
    auto* sep = new wxStaticLine(mainPanel_, wxID_ANY);
    mainSizer->Add(sep, 0, wxEXPAND | wxLEFT | wxRIGHT, 4);

    // 网格面板
    phraseGrid_ = new PhraseGridPanel(mainPanel_);
    phraseGrid_->Bind(wxEVT_RIGHT_UP, &MainFrame::onGridRightClick_, this);
    mainSizer->Add(phraseGrid_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);

    mainPanel_->SetSizer(mainSizer);

    // 外层布局：蓝拖动栏 + 控件行 + 内容区
    auto* frameSizer = new wxBoxSizer(wxVERTICAL);
    frameSizer->Add(titleBar_,   0, wxEXPAND);
    frameSizer->Add(controlBar_, 0, wxEXPAND);
    frameSizer->Add(mainPanel_,  1, wxEXPAND);
    SetSizer(frameSizer);
    SetMinSize(wxSize(440, 150));

    Bind(wxEVT_SIZE, &MainFrame::onSize_, this);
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
        if (items[i - 1]->IsWindow()) items[i - 1]->GetWindow()->Destroy();
    }

    for (const auto& col : columns) {
        auto* btn = new wxToggleButton(categoryScroll_, wxID_ANY,
                                        u8towx(col.name_),
                                        wxDefaultPosition, wxSize(80, 26));
        btn->Bind(wxEVT_TOGGLEBUTTON, &MainFrame::onCategoryButton_, this);
        btn->Bind(wxEVT_RIGHT_UP, &MainFrame::onCategoryRightClick_, this);
        btn->SetBackgroundColour(wxColour(0, 120, 215));
        categorySizer_->Add(btn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 2);
        categoryIds_.push_back(col.id_);
    }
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

void MainFrame::setOnCategoryRightClick(
    std::function<void(const std::string&, const wxPoint&)> cb) {
    onCategoryRightClickCb_ = std::move(cb);
}

void MainFrame::showAtCenter() {
    if (showInProgress_) {
        spdlog::warn("[MainFrame] showAtCenter skipped — re-entrant");
        return;
    }
    showInProgress_ = true;

    Layout();
    SetSize(wxSize(kDefaultWidth_, kDefaultHeight_));

    wxRect screen;
    const int dispIdx = wxDisplay::GetFromWindow(this);
    if (dispIdx != wxNOT_FOUND) {
        screen = wxDisplay(static_cast<unsigned int>(dispIdx)).GetClientArea();
    } else {
        spdlog::warn("[MainFrame] display lookup failed, using primary");
        screen = wxDisplay(0u).GetClientArea();
    }

    SetPosition(wxPoint(
        screen.x + (screen.width - GetSize().x) / 2,
        screen.y + (screen.height - GetSize().y) / 2));
    lastPosition_ = GetPosition();
#ifdef _WIN32
    ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
    ensureTopmost_();
#endif
    showInProgress_ = false;
}

void MainFrame::showAtLastPosition() {
    if (showInProgress_) return;
    if (lastPosition_ != wxDefaultPosition) {
        showInProgress_ = true;
        SetPosition(lastPosition_);
#ifdef _WIN32
        ShowWindow(GetHandle(), SW_SHOWNOACTIVATE);
        ensureTopmost_();
#endif
        showInProgress_ = false;
    } else {
        showAtCenter();
    }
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

void MainFrame::onCategoryRightClick_(wxMouseEvent& event) {
    for (size_t i = 0; i < categoryIds_.size(); ++i) {
        if (i < categorySizer_->GetItemCount()) {
            auto* item = categorySizer_->GetItem(i);
            if (item && item->IsWindow()
                && item->GetWindow()->GetId() == event.GetId()) {
                const wxPoint sp = item->GetWindow()->ClientToScreen(
                    event.GetPosition());
                spdlog::info("[MainFrame] category rightClick: {}",
                             categoryIds_[i]);
                if (onCategoryRightClickCb_) {
                    onCategoryRightClickCb_(categoryIds_[i], sp);
                }
                return;
            }
        }
    }
}

void MainFrame::onSettings_(wxCommandEvent&) {
    if (onSettingsCallback_) onSettingsCallback_();
}
void MainFrame::onMinimize_(wxCommandEvent&) {
    spdlog::info("[MainFrame] minimize -> taskbar");
#ifdef _WIN32
    HWND hwnd = GetHandle();
    SetWindowLongPtr(hwnd, GWL_EXSTYLE,
        GetWindowLongPtr(hwnd, GWL_EXSTYLE) | WS_EX_APPWINDOW);
    ShowWindow(hwnd, SW_MINIMIZE);
#endif
}
void MainFrame::onClose_(wxCommandEvent&) {
    spdlog::info("[MainFrame] close -> Hide to tray");
    Hide();
}

void MainFrame::onSize_(wxSizeEvent& evt) {
    evt.Skip();
#ifdef _WIN32
    if (!IsIconized()) {
        HWND hwnd = GetHandle();
        LONG_PTR ex = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        if (ex & WS_EX_APPWINDOW) {
            SetWindowLongPtr(hwnd, GWL_EXSTYLE, ex & ~WS_EX_APPWINDOW);
            spdlog::info("[MainFrame] WS_EX_APPWINDOW removed on restore");
        }
    }
#endif
}

// ═══ 拖动（仅蓝色顶栏可拖） ═══
void MainFrame::onPanelMouseDown_(wxMouseEvent& event) {
    dragging_ = true;
    dragStart_ = ClientToScreen(event.GetPosition());
    titleBar_->CaptureMouse();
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
        if (titleBar_->HasCapture()) titleBar_->ReleaseMouse();
    }
}
void MainFrame::onGridRightClick_(wxMouseEvent& event) {
    const wxPoint sp = ClientToScreen(event.GetPosition());
    if (onPhraseRightClick_) onPhraseRightClick_("", sp);
}

} // namespace lp
