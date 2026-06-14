#include "ui/UIControllerImpl.h"
#include "ui/MainFrame.h"
#include "ui/TrayManager.h"
#include "ui/ContextMenu.h"
#include "ui/EditDialog.h"
#include "phrase/IPhraseStore.h"
#include "input/IInputService.h"

#include <wx/msgdlg.h>
#include <wx/textdlg.h>
#include <spdlog/spdlog.h>

namespace lp {

UIControllerImpl::UIControllerImpl() {
    mainFrame_ = new MainFrame();
    trayManager_ = new TrayManager();

    // 设置 ContextMenu 全局回调
    ContextMenu::setOnView([this](const std::string& id) { onViewPhrase_(id); });
    ContextMenu::setOnEdit([this](const std::string& id) { onEditPhrase_(id); });
    ContextMenu::setOnDelete([this](const std::string& id) { onDeletePhrase_(id); });

    spdlog::info("UIControllerImpl created");
}

UIControllerImpl::~UIControllerImpl() {
    delete trayManager_;
    spdlog::info("UIControllerImpl destroyed");
}

// ═══════════════════════════════════════════
// IUIController 接口
// ═══════════════════════════════════════════

void UIControllerImpl::showPopup() {
    if (!phraseStore_) {
        spdlog::error("showPopup: phraseStore not set");
        return;
    }

    const auto columns = phraseStore_->getColumns();
    const auto& colId = mainFrame_->selectedColumnId();
    const std::string targetColId = (!colId.empty()) ? colId :
        (!columns.empty() ? columns[0].id_ : "");

    mainFrame_->loadCategories(columns, targetColId);

    // 回调绑定（每次 showPopup 重新绑定，避免悬空引用）
    mainFrame_->setOnCategorySelected(
        [this](const std::string& id) { onCategorySelected_(id); });
    mainFrame_->setOnAddCategory([this]() { onAddCategory_(); });
    mainFrame_->setOnPhraseClick(
        [this](const std::string& id) { onPhraseClicked_(id); });
    mainFrame_->setOnPhraseRightClick(
        [this](const std::string& id, const wxPoint& pos) {
            onPhraseRightClicked_(id, pos);
        });

    refreshGrid(targetColId);
    mainFrame_->showAtCenter();
}

void UIControllerImpl::hidePopup() {
    mainFrame_->Hide();
}

void UIControllerImpl::refreshGrid(const std::string& columnId) {
    if (!phraseStore_) return;
    const auto phrases = phraseStore_->getPhrases(columnId);
    mainFrame_->loadPhrases(phrases);
}

void UIControllerImpl::showTrayIcon() {
    trayManager_->updateIcon(true);
    trayManager_->updateHotkeyMenuItem(true);
    trayManager_->setOnShowCallback([this]() { showPopup(); });
    trayManager_->setOnExitCallback([this]() {
        if (onExitApp_) onExitApp_();
    });
    trayManager_->setOnToggleHotkeyCallback([this]() {
        if (onToggleHotkey_) onToggleHotkey_();
    });
}

void UIControllerImpl::updateTrayStatus(bool enabled) {
    trayManager_->updateIcon(enabled);
    trayManager_->updateHotkeyMenuItem(enabled);
}

// ═══════════════════════════════════════════
// 分类交互
// ═══════════════════════════════════════════

void UIControllerImpl::onCategorySelected_(const std::string& columnId) {
    refreshGrid(columnId);
}

void UIControllerImpl::onAddCategory_() {
    if (!phraseStore_) return;

    wxTextEntryDialog dlg(mainFrame_, L"请输入新分类名称（最多 20 字符）：",
                          L"新增分类");
    if (dlg.ShowModal() != wxID_OK) return;

    const std::string name = dlg.GetValue().Trim().ToStdString();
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
        return;
    }

    // 刷新浮窗显示
    const auto columns = phraseStore_->getColumns();
    mainFrame_->loadCategories(columns, col.id_);
    refreshGrid(col.id_);
    spdlog::info("Added category: {}", name);
}

// ═══════════════════════════════════════════
// 常用语左键点击
// ═══════════════════════════════════════════

void UIControllerImpl::onPhraseClicked_(const std::string& phraseId) {
    if (!phraseStore_ || !inputService_) return;

    const auto columns = phraseStore_->getColumns();
    for (const auto& col : columns) {
        for (const auto& p : col.phrases_) {
            if (p.id_ == phraseId) {
                inputService_->sendText(p.text_);
                hidePopup();
                return;
            }
        }
    }
    spdlog::warn("Phrase not found: {}", phraseId);
}

// ═══════════════════════════════════════════
// 常用语右键菜单
// ═══════════════════════════════════════════

void UIControllerImpl::onPhraseRightClicked_(const std::string& phraseId,
                                               const wxPoint& pos) {
    // 查找短语文本用于查看/编辑
    std::string phraseText;
    if (phraseStore_) {
        const auto columns = phraseStore_->getColumns();
        for (const auto& col : columns) {
            for (const auto& p : col.phrases_) {
                if (p.id_ == phraseId) {
                    phraseText = p.text_;
                    break;
                }
            }
            if (!phraseText.empty()) break;
        }
    }

    ContextMenu::Show(mainFrame_, pos, phraseId, phraseText);
}

void UIControllerImpl::onViewPhrase_(const std::string& phraseId) {
    // 查找并显示完整文本
    std::string text;
    if (phraseStore_) {
        const auto columns = phraseStore_->getColumns();
        for (const auto& col : columns) {
            for (const auto& p : col.phrases_) {
                if (p.id_ == phraseId) {
                    text = p.text_;
                    break;
                }
            }
        }
    }
    wxMessageBox(text, L"查看全部文字", wxOK | wxCENTRE, mainFrame_);
}

void UIControllerImpl::onEditPhrase_(const std::string& phraseId) {
    if (!phraseStore_) return;

    // 查找原文
    std::string originalText;
    const auto columns = phraseStore_->getColumns();
    for (const auto& col : columns) {
        for (const auto& p : col.phrases_) {
            if (p.id_ == phraseId) {
                originalText = p.text_;
                break;
            }
        }
    }

    EditDialog dlg(mainFrame_, "Edit Phrase", originalText);
    if (dlg.ShowModal() == wxID_OK && dlg.isSaved()) {
        phraseStore_->updatePhrase(phraseId, dlg.getText());
        refreshGrid(mainFrame_->selectedColumnId());
        spdlog::info("Phrase {} edited", phraseId);
    }
}

void UIControllerImpl::onDeletePhrase_(const std::string& phraseId) {
    if (!phraseStore_) return;

    const int answer = wxMessageBox(
        L"确定要删除这条常用语吗？此操作不可撤销。",
        L"确认删除", wxYES_NO | wxICON_WARNING, mainFrame_);

    if (answer == wxYES) {
        phraseStore_->deletePhrase(phraseId);
        refreshGrid(mainFrame_->selectedColumnId());
        spdlog::info("Phrase {} deleted", phraseId);
    }
}

} // namespace lp
