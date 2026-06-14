#include "ui/ContextMenu.h"

#include <wx/msgdlg.h>

namespace lp {

ContextMenu::ViewCallback   ContextMenu::onView_;
ContextMenu::EditCallback   ContextMenu::onEdit_;
ContextMenu::DeleteCallback ContextMenu::onDelete_;

void ContextMenu::Show(wxWindow* parent, const wxPoint& pos,
                        const std::string& phraseId,
                        const std::string& phraseText) {
    wxMenu menu;

    wxMenuItem* viewItem = menu.Append(wxID_HIGHEST + 10, L"查看全部文字");
    wxMenuItem* editItem = menu.Append(wxID_HIGHEST + 11, L"编辑");
    wxMenuItem* delItem  = menu.Append(wxID_HIGHEST + 12, L"删除");
    menu.AppendSeparator();
    menu.Append(wxID_CANCEL, L"取消");

    // 触发回调的辅助 lambda
    parent->Bind(wxEVT_MENU, [phraseId, phraseText](wxCommandEvent&) {
        if (onView_) onView_(phraseId);
    }, wxID_HIGHEST + 10);

    parent->Bind(wxEVT_MENU, [phraseId](wxCommandEvent&) {
        if (onEdit_) onEdit_(phraseId);
    }, wxID_HIGHEST + 11);

    parent->Bind(wxEVT_MENU, [phraseId](wxCommandEvent&) {
        if (onDelete_) onDelete_(phraseId);
    }, wxID_HIGHEST + 12);

    parent->PopupMenu(&menu, pos);
}

} // namespace lp
