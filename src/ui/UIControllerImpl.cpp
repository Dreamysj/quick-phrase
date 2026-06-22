#include "ui/UIControllerImpl.h"
#include "ui/MainFrame.h"
#include "ui/TrayManager.h"
#include "ui/ContextMenu.h"
#include "ui/EditDialog.h"
#include "ui/SettingsDialog.h"
#include "ui/wx_encoding.h"
#include "phrase/IPhraseStore.h"
#include "hotkey/IHotkeyService.h"
#include "storage/IStorageService.h"
#include "input/IInputService.h"

#include <wx/msgdlg.h>
#include <spdlog/spdlog.h>

namespace lp {

UIControllerImpl::UIControllerImpl() {
    mainFrame_ = new MainFrame();
    trayManager_ = new TrayManager();

    ContextMenu::setOnView([this](const std::string& id) { onViewPhrase_(id); });
    ContextMenu::setOnEdit([this](const std::string& id) { onEditPhrase_(id); });
    ContextMenu::setOnDelete([this](const std::string& id) { onDeletePhrase_(id); });

    spdlog::info("[UICtrl] created");
}

UIControllerImpl::~UIControllerImpl() {
    delete trayManager_;
    spdlog::info("[UICtrl] destroyed");
}

// ═══════════════════════════════════════════
// IUIController 接口
// ═══════════════════════════════════════════

void UIControllerImpl::showPopup() {
    spdlog::info("[UICtrl] showPopup START");
    if (!phraseStore_) {
        spdlog::error("[UICtrl] phraseStore is NULL");
        return;
    }

    const auto columns = phraseStore_->getColumns();
    spdlog::info("[UICtrl] {} columns loaded", columns.size());
    for (const auto& c : columns) {
        spdlog::debug("[UICtrl]   col: id={}, name='{}', phrases={}",
                      c.id_, c.name_, c.phrases_.size());
    }

    const auto& colId = mainFrame_->selectedColumnId();
    const std::string targetColId = (!colId.empty()) ? colId :
        (!columns.empty() ? columns[0].id_ : "");

    mainFrame_->loadCategories(columns, targetColId);

    // 回调绑定
    mainFrame_->setOnCategorySelected(
        [this](const std::string& id) { onCategorySelected_(id); });
    mainFrame_->setOnAddCategory([this]() { onAddCategory_(); });
    mainFrame_->setOnCategoryRightClick(
        [this](const std::string& id, const wxPoint& pos) {
            onCategoryRightClicked_(id, pos);
        });
    mainFrame_->setOnSettings([this]() { onSettings_(); });
    mainFrame_->setOnPhraseClick(
        [this](const std::string& id) { onPhraseClicked_(id); });
    mainFrame_->setOnPhraseRightClick(
        [this](const std::string& id, const wxPoint& pos) {
            onPhraseRightClicked_(id, pos);
        });

    refreshGrid(targetColId);
    mainFrame_->showAtCenter();
    spdlog::info("[UICtrl] showPopup DONE");
}

void UIControllerImpl::hidePopup() {
    spdlog::info("[UICtrl] hidePopup");
    mainFrame_->Hide();
}

void UIControllerImpl::refreshGrid(const std::string& columnId) {
    if (!phraseStore_) return;
    spdlog::info("[UICtrl] refreshGrid: columnId='{}'", columnId);
    const auto phrases = phraseStore_->getPhrases(columnId);
    spdlog::info("[UICtrl] refreshGrid: {} phrases for column '{}'",
                 phrases.size(), columnId);
    mainFrame_->loadPhrases(phrases);
}

void UIControllerImpl::showTrayIcon() {
    trayManager_->updateIcon(true);
    trayManager_->updateHotkeyMenuItem(true);
    trayManager_->setOnShowCallback([this]() { showPopup(); });
    trayManager_->setOnSettingsCallback([this]() { onSettings_(); });
    trayManager_->setOnExitCallback([this]() {
        if (onExitApp_) onExitApp_();
    });
    trayManager_->setOnToggleHotkeyCallback([this]() {
        if (onToggleHotkey_) onToggleHotkey_();
    });
    spdlog::info("[UICtrl] tray icon shown");
}

void UIControllerImpl::updateTrayStatus(bool enabled) {
    trayManager_->updateIcon(enabled);
    trayManager_->updateHotkeyMenuItem(enabled);
}

// ═══════════════════════════════════════════
// 分类交互
// ═══════════════════════════════════════════

void UIControllerImpl::onCategorySelected_(const std::string& columnId) {
    spdlog::info("[UICtrl] category selected: {}", columnId);
    refreshGrid(columnId);
}

void UIControllerImpl::onAddCategory_() {
    spdlog::info("[UICtrl] onAddCategory START");
    if (!phraseStore_) {
        spdlog::error("[UICtrl] phraseStore is NULL in onAddCategory");
        return;
    }

    // 使用独立 EditDialog（nullptr 父窗口，脱离 NOACTIVATE 影响）
    EditDialog dlg(nullptr, "新增分类", "");
    if (dlg.ShowModal() != wxID_OK || !dlg.isSaved()) {
        spdlog::info("[UICtrl] addCategory dialog cancelled");
        return;
    }

    const std::string name = dlg.getText();  // 已是 UTF-8
    spdlog::info("[UICtrl] addCategory name='{}' ({} chars)", name, name.size());

    if (name.empty()) {
        wxMessageBox(L"分类名不能为空", L"提示", wxOK | wxICON_WARNING);
        return;
    }
    if (name.size() > 20) {
        wxMessageBox(L"分类名最多 20 个字符", L"提示", wxOK | wxICON_WARNING);
        return;
    }

    Column col = phraseStore_->addColumn(name);
    if (col.id_.empty()) {
        wxMessageBox(L"无法新增分类（已达到上限 10 个）",
                     L"提示", wxOK | wxICON_WARNING);
        spdlog::warn("[UICtrl] addColumn failed (limit reached?)");
        return;
    }

    spdlog::info("[UICtrl] column added: id={}, name='{}'", col.id_, col.name_);

    // 刷新浮窗
    const auto columns = phraseStore_->getColumns();
    mainFrame_->loadCategories(columns, col.id_);
    refreshGrid(col.id_);
    spdlog::info("[UICtrl] onAddCategory DONE");
}

// ═══════════════════════════════════════════
// 常用语左键点击
// ═══════════════════════════════════════════

void UIControllerImpl::onPhraseClicked_(const std::string& phraseId) {
    spdlog::info("[UICtrl] phrase clicked: id='{}'", phraseId);
    // 空 ID = "+" 卡片 → 新增常用语
    if (phraseId.empty()) {
        onAddPhraseToCurrentCategory_();
        return;
    }
    if (!phraseStore_ || !inputService_) {
        spdlog::error("[UICtrl] phraseStore or inputService is NULL");
        return;
    }

    const auto columns = phraseStore_->getColumns();
    for (const auto& col : columns) {
        for (const auto& p : col.phrases_) {
            if (p.id_ == phraseId) {
                spdlog::info("[UICtrl] sending text: {} chars", p.text_.size());
                inputService_->sendText(p.text_);
                hidePopup();
                return;
            }
        }
    }
    spdlog::warn("[UICtrl] phrase not found: {}", phraseId);
}

// ═══════════════════════════════════════════
// 常用语右键菜单
// ═══════════════════════════════════════════

void UIControllerImpl::onPhraseRightClicked_(const std::string& phraseId,
                                               const wxPoint& pos) {
    spdlog::info("[UICtrl] rightClick: phraseId='{}'", phraseId);

    // 空 phraseId = 右键空分类 → 直接弹出编辑框新增常用语
    if (phraseId.empty()) {
        onAddPhraseToCurrentCategory_();
        return;
    }

    std::string phraseText;
    if (phraseStore_) {
        const auto columns = phraseStore_->getColumns();
        for (const auto& col : columns) {
            for (const auto& p : col.phrases_) {
                if (p.id_ == phraseId) { phraseText = p.text_; break; }
            }
            if (!phraseText.empty()) break;
        }
    }

    spdlog::info("[UICtrl] showing context menu for '{}'", phraseId);
    ContextMenu::Show(mainFrame_, pos, phraseId, phraseText);
}

void UIControllerImpl::onViewPhrase_(const std::string& phraseId) {
    std::string text;
    if (phraseStore_) {
        const auto columns = phraseStore_->getColumns();
        for (const auto& col : columns) {
            for (const auto& p : col.phrases_) {
                if (p.id_ == phraseId) { text = p.text_; break; }
            }
        }
    }

    // wxMessageBox 需要 wxString
    wxMessageBox(u8towx(text), L"查看全部文字",
                 wxOK | wxCENTRE, mainFrame_);
}

void UIControllerImpl::onEditPhrase_(const std::string& phraseId) {
    spdlog::info("[UICtrl] edit phrase: {}", phraseId);
    if (!phraseStore_) return;

    std::string originalText;
    const auto columns = phraseStore_->getColumns();
    for (const auto& col : columns) {
        for (const auto& p : col.phrases_) {
            if (p.id_ == phraseId) { originalText = p.text_; break; }
        }
    }

    EditDialog dlg(nullptr, "Edit Phrase", originalText);
    if (dlg.ShowModal() == wxID_OK && dlg.isSaved()) {
        // getText() 返回 UTF-8
        phraseStore_->updatePhrase(phraseId, dlg.getText());
        refreshGrid(mainFrame_->selectedColumnId());
        spdlog::info("[UICtrl] phrase {} updated", phraseId);
    }
}

void UIControllerImpl::onDeletePhrase_(const std::string& phraseId) {
    spdlog::info("[UICtrl] delete phrase: {}", phraseId);
    if (!phraseStore_) return;

    const int answer = wxMessageBox(
        L"确定要删除这条常用语吗？此操作不可撤销。",
        L"确认删除", wxYES_NO | wxICON_WARNING, mainFrame_);

    if (answer == wxYES) {
        phraseStore_->deletePhrase(phraseId);
        refreshGrid(mainFrame_->selectedColumnId());
        spdlog::info("[UICtrl] phrase {} deleted", phraseId);
    }
}

void UIControllerImpl::onAddPhraseToCurrentCategory_() {
    spdlog::info("[UICtrl] addPhrase to current category");
    if (!phraseStore_) return;

    const std::string colId = mainFrame_->selectedColumnId();
    // 检查是否达到上限（200 = kMaxPhrasesPerColumn）
    const auto phrases = phraseStore_->getPhrases(colId);
    if (phrases.size() >= 200) {
        wxMessageBox(L"此分类已达到上限（200 条）",
                     L"提示", wxOK | wxICON_WARNING, mainFrame_);
        return;
    }

    EditDialog dlg(nullptr, "新增常用语", "");
    if (dlg.ShowModal() == wxID_OK && dlg.isSaved()) {
        Phrase p = phraseStore_->addPhrase(colId, dlg.getText());
        if (p.id_.empty()) {
            wxMessageBox(L"新增失败（文本为空或超过上限）",
                         L"提示", wxOK | wxICON_WARNING, mainFrame_);
            return;
        }
        refreshGrid(colId);
        spdlog::info("[UICtrl] phrase added: id={}", p.id_);
    }
}

void UIControllerImpl::onSettings_() {
    spdlog::info("[UICtrl] onSettings START");

    // 获取当前配置
    HotkeyConfig hotkeyCfg;
    if (hotkeyService_) hotkeyCfg = hotkeyService_->getConfig();

    std::string dataPath;
    if (storageService_) dataPath = storageService_->getFilePath();

    // 隐藏浮窗，避免遮挡设置对话框
    mainFrame_->Hide();

    SettingsDialog dlg(nullptr, hotkeyCfg, dataPath); // 独立窗口
    if (dlg.ShowModal() == wxID_OK && dlg.isSaved()) {
        // 保存热键
        if (hotkeyService_) {
            const auto& newCfg = dlg.getHotkeyConfig();
            hotkeyService_->setHotkey(newCfg.modifiers_, newCfg.key_);
            hotkeyService_->setEnabled(newCfg.enabled_);
        }
        // 保存路径
        if (storageService_) {
            storageService_->setFilePath(dlg.getDataPath());
        }
        // 通知托盘更新状态
        if (hotkeyService_) {
            updateTrayStatus(hotkeyService_->isEnabled());
        }
        spdlog::info("[UICtrl] settings saved");
    }

    // 恢复浮窗
    mainFrame_->showAtLastPosition();
}

// ═══════════════════════════════════════════
// 分类右键菜单
// ═══════════════════════════════════════════

void UIControllerImpl::onCategoryRightClicked_(const std::string& colId,
                                                const wxPoint& pos) {
    spdlog::info("[UICtrl] category rightClick: {}", colId);
    wxMenu menu;
    menu.Append(wxID_HIGHEST + 20, L"重命名");
    menu.Append(wxID_HIGHEST + 21, L"删除");
    menu.AppendSeparator();
    menu.Append(wxID_CANCEL, L"取消");

    mainFrame_->Bind(wxEVT_MENU,
        [this, colId](wxCommandEvent&) { onRenameCategory_(colId); },
        wxID_HIGHEST + 20);
    mainFrame_->Bind(wxEVT_MENU,
        [this, colId](wxCommandEvent&) { onDeleteCategory_(colId); },
        wxID_HIGHEST + 21);

    mainFrame_->PopupMenu(&menu, pos);
}

void UIControllerImpl::onRenameCategory_(const std::string& colId) {
    if (!phraseStore_) return;
    // 查找当前名称
    std::string oldName;
    for (const auto& c : phraseStore_->getColumns()) {
        if (c.id_ == colId) { oldName = c.name_; break; }
    }

    EditDialog dlg(nullptr, "重命名分类", oldName);
    if (dlg.ShowModal() == wxID_OK && dlg.isSaved()) {
        const std::string newName = dlg.getText();
        if (phraseStore_->renameColumn(colId, newName)) {
            const auto cols = phraseStore_->getColumns();
            mainFrame_->loadCategories(cols, colId);
            refreshGrid(colId);
            spdlog::info("[UICtrl] category {} renamed to {}", colId, newName);
        } else {
            wxMessageBox(L"重命名失败（名称不能为空）",
                         L"提示", wxOK | wxICON_WARNING);
        }
    }
}

void UIControllerImpl::onDeleteCategory_(const std::string& colId) {
    if (!phraseStore_) return;
    const auto cols = phraseStore_->getColumns();
    if (cols.size() <= 3) {  // 3 = kMinColumns
        wxMessageBox(L"至少保留 3 个分类，无法删除",
                     L"提示", wxOK | wxICON_WARNING);
        return;
    }

    // 确认对话框
    const int answer = wxMessageBox(
        L"删除此分类将同时删除其中所有常用语。确定继续？",
        L"确认删除", wxYES_NO | wxICON_WARNING);

    if (answer == wxYES) {
        // 切换到相邻分类
        std::string nextColId;
        for (size_t i = 0; i < cols.size(); ++i) {
            if (cols[i].id_ == colId) {
                if (i + 1 < cols.size()) nextColId = cols[i + 1].id_;
                else if (i > 0)           nextColId = cols[i - 1].id_;
                break;
            }
        }

        phraseStore_->deleteColumn(colId);
        const auto updated = phraseStore_->getColumns();
        mainFrame_->loadCategories(updated, nextColId);
        refreshGrid(nextColId);
        spdlog::info("[UICtrl] category {} deleted", colId);
    }
}

} // namespace lp
