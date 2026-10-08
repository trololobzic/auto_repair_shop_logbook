#pragma once
#include <QDialog>
#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>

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

static inline void switchLanguage(QTranslator * uiTranslator, QTranslator * appTranslator, const QString & locale)
{
    if (!uiTranslator || !appTranslator)
    {
        return;
    }

    qApp->removeTranslator(uiTranslator);
    uiTranslator->load(nullptr, QString());
    if (uiTranslator->load(":/lang/arsl_" + locale))
    {
        qApp->installTranslator(uiTranslator);
    }

    qApp->removeTranslator(appTranslator);
    appTranslator->load(nullptr, QString());

    if (appTranslator->load("qt_" + locale, QLibraryInfo::location(QLibraryInfo::TranslationsPath)))
    //if (appTranslator->load(":/lang/qt_" + locale))
    //if (appTranslator->load("qt_" + locale, ":/lang"))
    {
        qApp->installTranslator(appTranslator);
    }
}

}