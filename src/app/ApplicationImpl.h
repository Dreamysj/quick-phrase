#pragma once

#include <memory>

#include "app/IApplication.h"

namespace lp {

class IPhraseStore;
class IStorageService;
class IHotkeyService;
class IInputService;
class IUIController;
class UIControllerImpl;
class PhraseStoreImpl;

/// IApplication 实现 —— 组装所有模块，管理应用生命周期
class ApplicationImpl : public IApplication {
public:
    ApplicationImpl();
    ~ApplicationImpl() override;

    bool initialize() override;
    int run() override;
    void shutdown() override;
    void showMainWindow() override;
    void hideMainWindow() override;

private:
    /// 创建默认 3 个分类的初始数据
    void createDefaultData_();

    /// 热键触发回调
    void onHotkeyTriggered_();

    /// 切换热键启用/暂停
    void onToggleHotkey_();

    /// 退出应用
    void onExit_();

    // ── 模块实例（按依赖顺序） ──
    std::unique_ptr<IStorageService> storage_;
    std::unique_ptr<PhraseStoreImpl> phraseStore_;
    std::unique_ptr<IHotkeyService> hotkeyService_;
    std::unique_ptr<IInputService> inputService_;
    std::unique_ptr<UIControllerImpl> uiController_;

    bool initialized_ = false;
    bool mainFrameVisible_ = false;
};

} // namespace lp
