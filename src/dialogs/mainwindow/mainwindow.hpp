#pragma once

#include <QMainWindow>
#include <QDebug>
#include <QApplication>
#include <QCloseEvent>
#include <QTranslator>

#include <memory>
#include <array>
#include <unordered_map>
#include <functional>
#include <boost/scope_exit.hpp>

#include "common/qt_helpers.hpp"
#include "widgets/progress_bar.hpp"
#include "widgets/modals.hpp"
#include "widgets/readonly_table_widget.hpp"
#include "search/searchdialog.hpp"
#include "filter/filterdialog.hpp"
#include "db_info/dbinfodialog.hpp"
#include "regcard/regcarddialog.hpp"
#include "db/manager.hpp"
#include "db/worker.hpp"

#include "base.hpp"

namespace arsl
{

template<class TConfig, class TProperties>
class MainWindow final:  public MainWindowBase
{
    using Database = ThreadManager<DatabaseManagerImpl, DatabaseWorker>;

public:
    MainWindow(TConfig & cfg, TProperties & details, QTranslator * uiTranslator, QTranslator * appTranslator);
    ~MainWindow() final;

private:
    void openSearchDialog() final;
    void openFilterDialog() final;
    void openNewItemDialog() final;
    void openEditItemDialog() final;
    void deleteItem() final;
    void setSystemColorTheme() final;
    void setLightColorTheme() final;
    void setDarkColorTheme() final;
    void findParentItem() final;

    void dbBackup(QString path) final;
    void dbRestore(QString path) final;
    void dbInfo() final;

    void switchLanguage(Language::Languages) final;

    template<class T>
    void openNewItemDialog();

    void openEditRegCardDialog(RegCardWrapperPtr regCardWrapper);

    template<class T>
    void makeRegCardChoiceData(T & regCard);

    void registerUiElement(QWidget * widget);
    void disableUi();
    void enableUi();

    void fillView(ViewContentPtr viewPtr, Id recommendedSelection = 0);

    template<typename T>
    auto & getGeomertyRef() &;

    void onSearchReq(const QString & str, bool forward) override;

    template <typename CurrentView, typename TargetView, typename StringC>
    void tryNavigateTo(StringC fieldName, QWidget * targetTab);

private:
    SearchDialog<TConfig, TProperties> * m_searchDialog = nullptr;
    FilterDialog<TConfig, TProperties> * m_filterDialog = nullptr;
    TConfig & m_cfg;
    TProperties & m_properties;
    std::vector<std::pair<QWidget*, bool>> m_uiRegisterElements;

    ProgressBar * m_progressBar = nullptr;
    Database * m_db = nullptr;
    QTranslator * m_uiTranslator = nullptr;
    QTranslator * m_appTranslator = nullptr;

    ColorTheme m_colorTheme;

    template<typename TView, typename TReq>
    struct TabConfig
    {
        using ViewType = TView;
        using ReqType = TReq;

        QWidget * tabWidget;
        QString title;
        QString questionText;
        QString warningText;
    };
};

}

#include "mainwindow.inl"
