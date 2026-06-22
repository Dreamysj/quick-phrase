#pragma once

#include <functional>
#include <memory>

#include <wx/gdicmn.h>  // wxPoint

#include "ui/IUIController.h"
#include "phrase/Models.h"

namespace lp {

class MainFrame;
class TrayManager;
class IPhraseStore;
class IInputService;
class IHotkeyService;
class IStorageService;

/// IUIController 实现
/// 持有 MainFrame、TrayManager，协调 UI 与各服务
class UIControllerImpl : public IUIController {
public:
    UIControllerImpl();
    ~UIControllerImpl() override;

    /// 依赖注入：设置 phrase store
    void setPhraseStore(IPhraseStore* store) { phraseStore_ = store; }

    /// 依赖注入：设置 input service
    void setInputService(IInputService* service) { inputService_ = service; }
    /// 依赖注入：设置 hotkey service（供设置对话框使用）
    void setHotkeyService(IHotkeyService* service) { hotkeyService_ = service; }
    /// 依赖注入：设置 storage service（供设置对话框使用）
    void setStorageService(IStorageService* service) { storageService_ = service; }

    // ── IUIController 接口 ──
    void showPopup() override;
    void hidePopup() override;
    void refreshGrid(const std::string& columnId) override;
    void showTrayIcon() override;
    void updateTrayStatus(bool enabled) override;

    /// 设置"显示浮窗"回调（由 app 层调用，对接热键触发）
    void setOnShowPopup(std::function<void()> callback) { onShowPopup_ = callback; }

    /// 设置"退出应用"回调
    void setOnExitApp(std::function<void()> callback) { onExitApp_ = callback; }

    /// 设置"切换热键启用"回调
    void setOnToggleHotkey(std::function<void()> callback) {
        onToggleHotkey_ = callback;
    }

private:
    void onCategorySelected_(const std::string& columnId);
    void onAddCategory_();
    void onPhraseClicked_(const std::string& phraseId);
    void onPhraseRightClicked_(const std::string& phraseId, const wxPoint& pos);
    void onViewPhrase_(const std::string& phraseId);
    void onEditPhrase_(const std::string& phraseId);
    void onDeletePhrase_(const std::string& phraseId);
    void onAddPhraseToCurrentCategory_();
    void onSettings_();
    void onCategoryRightClicked_(const std::string& colId, const wxPoint& pos);
    void onRenameCategory_(const std::string& colId);
    void onDeleteCategory_(const std::string& colId);

    MainFrame* mainFrame_ = nullptr;
    TrayManager* trayManager_ = nullptr;

    IPhraseStore* phraseStore_ = nullptr;
    IInputService* inputService_ = nullptr;
    IHotkeyService* hotkeyService_ = nullptr;
    IStorageService* storageService_ = nullptr;

    std::function<void()> onShowPopup_;
    std::function<void()> onExitApp_;
    std::function<void()> onToggleHotkey_;
};

} // namespace lp
