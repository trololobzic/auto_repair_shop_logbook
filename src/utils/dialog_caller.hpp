#pragma once
#include <QDialog>

namespace arsl
{

class DialogCaller
{
public:
    template<typename TTabWidget, typename TInheritedDialog, typename... TParams>
    static bool openDialogOnce(const TTabWidget & parentWidget, TInheritedDialog *& inheritedDialog, TParams &&... params)
    {
        if (inheritedDialog)
        {
            inheritedDialog->raise();
            inheritedDialog->activateWindow();
            return false;
        }

        inheritedDialog = new TInheritedDialog(parentWidget, std::forward<TParams>(params)...);
        inheritedDialog->setAttribute(Qt::WA_DeleteOnClose);

        TInheritedDialog ** pDialogRef = &inheritedDialog;
        QObject::connect(inheritedDialog, &QDialog::finished, [pDialogRef]{ *pDialogRef = nullptr; });

        inheritedDialog->show();
        return true;
    }
};

}