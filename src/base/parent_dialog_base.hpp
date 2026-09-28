#pragma once
#include <QDialog>

namespace arsl
{

class ParentDialogBase
{
protected:

    template<typename TTabWidget, typename TInheritedDialog, typename... TParams>
    bool openDialogOnce(const TTabWidget & parentWidget, TInheritedDialog *& inheritedDialog, TParams &... params)
    {
        if (inheritedDialog)
        {
            inheritedDialog->raise();
            inheritedDialog->activateWindow();
            return false;
        }

        inheritedDialog = new TInheritedDialog(parentWidget, params... );
        QObject::connect(inheritedDialog, &QDialog::finished, [&]{ inheritedDialog->close(); inheritedDialog = nullptr; });

        //connect(tabWidget, &QTabWidget::currentChanged, [&]{ if (dialogPtr){ dialogPtr->close(); } });
        inheritedDialog->setAttribute(Qt::WA_DeleteOnClose);
        inheritedDialog->show();
        return true;
    }
};

}