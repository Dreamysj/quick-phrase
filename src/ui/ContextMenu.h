#pragma once

#include <wx/menu.h>
#include <functional>
#include <string>

namespace lp {

/// 常用语右键上下文菜单
/// [查看全部文字] [编辑] [删除] [取消]
class ContextMenu {
public:
    /// 弹出菜单
    /// @param parent 父窗口
    /// @param pos 屏幕坐标
    /// @param phraseId 条目 ID
    /// @param phraseText 条目完整文本
    static void Show(wxWindow* parent, const wxPoint& pos,
                     const std::string& phraseId,
                     const std::string& phraseText);

    // ── 回调设置（静态方法，全局唯一） ──
    using ViewCallback = std::function<void(const std::string&)>;
    using EditCallback = std::function<void(const std::string&)>;
    using DeleteCallback = std::function<void(const std::string&)>;

    static void setOnView(ViewCallback cb) { onView_ = std::move(cb); }
    static void setOnEdit(EditCallback cb) { onEdit_ = std::move(cb); }
    static void setOnDelete(DeleteCallback cb) { onDelete_ = std::move(cb); }

private:
    static ViewCallback onView_;
    static EditCallback onEdit_;
    static DeleteCallback onDelete_;
};

} // namespace lp
