#pragma once
#ifdef __INTELLISENSE__
#include "mainwindow.hpp"
#endif

namespace arsl
{

template<class TConfig, class TProperties>
inline MainWindow<TConfig, TProperties>::MainWindow(TConfig & cfg, TProperties & details, QTranslator * uiTranslator, QTranslator * appTranslator) :
    m_cfg(cfg),
    m_properties(details),
    m_progressBar(new ProgressBar(this)),
    m_db(new Database(this, cfg.dbPath)),
    m_uiTranslator(uiTranslator),
    m_appTranslator(appTranslator)

{
    const QRect & geometry = m_properties.mainWindowGeometry;
    if (geometry != QRect())
    {
        setGeometry(geometry);
    }

    switch(m_cfg.colorTheme)
    {
        case ColorTheme::ColorThemes::System:
            setSystemColorTheme();
            m_ui->actionSystemTheme->setChecked(true);
            break;

        case ColorTheme::ColorThemes::Light:
            setLightColorTheme();
            m_ui->actionLightTheme->setChecked(true);
            break;

        case ColorTheme::ColorThemes::Dark:
            setDarkColorTheme();
            m_ui->actionDarkTheme->setChecked(true);
            break;
    }

    QObject::connect(m_db, &Database::progressStarted, m_progressBar, &ProgressBar::start);
    QObject::connect(m_db, &Database::progressValueChanged, m_progressBar, &ProgressBar::progress);
    QObject::connect(m_db, &Database::progressFinished, m_progressBar, &ProgressBar::finish);

    QObject::connect(m_progressBar, &ProgressBar::disableUi, this, &MainWindow::disableUi);
    QObject::connect(m_progressBar, &ProgressBar::enableUi, this, &MainWindow::enableUi);

    QObject::connect(m_db, &Database::errorOccured, [this](auto report){
        Modals::critical(tr("Database query error"), tr("An unexpected error occurred while executing the database query."), std::move(report), this);
    });

    QObject::connect(m_db, &Database::viewReadingFinished, this, &MainWindow::fillView);
    QObject::connect(m_db, &Database::regCardReadingFinished, this, &MainWindow::openEditRegCardDialog);

    QObject::connect(m_db, &Database::infoReady, this, [this](DatabaseInfo info){
        DbInfoDialog dbInfoDialog(std::move(info), this);
        dbInfoDialog.exec();
    });

    registerUiElement(m_ui->pushButtonNew);
    registerUiElement(m_ui->pushButtonOpen);
    registerUiElement(m_ui->pushButtonFind);
    registerUiElement(m_ui->pushButtonFilter);
    registerUiElement(m_ui->pushButtonParent);
    registerUiElement(m_ui->pushButtonRemove);
}

template<class TConfig, class TProperties>
inline MainWindow<TConfig, TProperties>::~MainWindow()
{
    m_properties.mainWindowGeometry = this->geometry();
}

template<class TConfig, class TProperties>
template<typename T>
inline auto & MainWindow<TConfig, TProperties>::getGeomertyRef() &
{
    if constexpr (std::is_same_v<T, OwnerRegCard>)
    {
        return m_properties.ownerRegCardGeometry;
    }
    else if constexpr (std::is_same_v<T, VehicleRegCard>)
    {
        return m_properties.vehicleRegCardGeometry;
    }
    else if constexpr (std::is_same_v<T, RepairRegCard>)
    {
        return m_properties.repairRegCardGeometry;
    }
    else
    {
        return m_properties.brandRegCardGeometry;
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openNewItemDialog()
{
    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {
        if (!m_ownersTable->rowCount() || m_ownersTable->currentRow() < 0)
        {
            openNewItemDialog<OwnerRegCard>();
            return;
        }

        const auto choice = Modals::radioMessageBox(qApp->translate("arsl::MainWindowBase", "Add new item"),
            {qApp->translate("arsl::MainWindowBase", "Adding a new owner registration card"),
            qApp->translate("arsl::MainWindowBase", "Adding a new vehicle registration card for selected owner")}, this);

        if (choice == 0)
        {
            openNewItemDialog<OwnerRegCard>();
        }
        else if (choice == 1)
        {
            openNewItemDialog<VehicleRegCard>();
        }
        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
    {
        if (!m_ownersTable->rowCount())
        {
            Modals::warning(qApp->translate("arsl::MainWindowBase", "Add new item"),
                            qApp->translate("arsl::MainWindowBase", "No owner registration cards available. Cannot add a new vehicle registration card."), this);
            return;
        }

        if (!m_vehiclesTable->rowCount() || m_vehiclesTable->currentRow() < 0)
        {
            openNewItemDialog<VehicleRegCard>();
            return;
        }

        const auto choice = Modals::radioMessageBox(qApp->translate("arsl::MainWindowBase", "Add new item"),
                                                    {qApp->translate("arsl::MainWindowBase", "Adding a new vehicle registration card"),
                                                    qApp->translate("arsl::MainWindowBase", "Adding a new repair registration card for selected vehicle")}, this);

        if (choice == 0)
        {
            openNewItemDialog<VehicleRegCard>();
        }
        else if (choice == 1)
        {
            openNewItemDialog<RepairRegCard>();
        }
        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabRepairs)
    {
        if (!m_vehiclesTable->rowCount())
        {
            Modals::warning(qApp->translate("arsl::MainWindowBase", "Add new item"),
                            qApp->translate("arsl::MainWindowBase", "No vehicle registration cards available. Cannot add a new repair registration card."), this);
            return;
        }

        openNewItemDialog<RepairRegCard>();
        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabBrands)
    {
        openNewItemDialog<VehicleBrand>();
        return;
    }
}

template<class TConfig, class TProperties>
template<class T>
inline void MainWindow<TConfig, TProperties>::openNewItemDialog()
{
    T regCard{};
    makeRegCardChoiceData(regCard);

    if constexpr (std::is_same_v<T, VehicleRegCard>)
    {
        regCard.ownerId.choice = getTablePtr<OwnerView>()->getIdInSelectedRow();
        regCard.brandId.choice = getTablePtr<VehicleBrand>()->getIdInSelectedRow();
    }
    else if constexpr (std::is_same_v<T, RepairRegCard>)
    {
        regCard.vehicleId.choice = getTablePtr<VehicleView>()->getIdInSelectedRow();
    }
    else if constexpr (std::is_same_v<T, VehicleBrand>)
    {
        regCard.userType = true;
    }

    if (RegCardDialog dialog(std::move(regCard), getGeomertyRef<T>(), this); dialog.exec() == QDialog::Accepted)
    {
        regCard = dialog.getRegCard();
        emit m_db->savingNewItemRequested(std::make_shared<RegCardWrapper>(std::move(regCard)));
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openEditItemDialog()
{
    RegCardEditReq editRequest;
    Id id{};

    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {
        id = getTablePtr<OwnerView>()->getIdInSelectedRow();
        editRequest = OwnerRegCardEditReq{id};
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
    {
        id = getTablePtr<VehicleView>()->getIdInSelectedRow();
        editRequest = VehicleRegCardEditReq{id};
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabRepairs)
    {
        id = getTablePtr<RepairView>()->getIdInSelectedRow();
        editRequest = RepairRegCardEditReq{id};
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabBrands)
    {
        //TODO: check if brand is usertype
        id = getTablePtr<VehicleBrandView>()->getIdInSelectedRow();
        editRequest = VehicleBrandEditReq{id};
    }
    else
    {
        return;
    }

    if (id)
    {
        emit m_db->editItemRequested(editRequest);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openEditRegCardDialog(RegCardWrapperPtr regCardWrapper)
{
    if (!regCardWrapper)
    {
        return;
    }

    std::visit([this, &regCardWrapper](auto & regCard)
        {
            makeRegCardChoiceData(regCard);
            using RegCardType = std::decay_t<decltype(regCard)>;
            if (RegCardDialog dialog(regCard, getGeomertyRef<RegCardType>(), this); dialog.exec() == QDialog::Accepted)
            {
                regCard = dialog.getRegCard();
                m_db->savingEditedItemRequested(std::make_shared<RegCardWrapper>(std::move(*regCardWrapper)));
            }
        }, *regCardWrapper);
}

template<class TConfig, class TProperties>
template<class T>
inline void MainWindow<TConfig, TProperties>::makeRegCardChoiceData(T & regCard)
{
    if constexpr (std::is_same_v<T, VehicleRegCard>)
    {
        regCard.ownerId.variants = getTablePtr<OwnerView>()->getColValues(utils::getFieldIdx<OwnerView>(BOOST_HANA_STRING("name")),
                                                                        utils::getFieldIdx<OwnerView>(BOOST_HANA_STRING("phone")));
        regCard.brandId.variants = getTablePtr<VehicleBrand>()->getColValues(utils::getFieldIdx<VehicleBrand>(BOOST_HANA_STRING("name")));
    }
    else if constexpr (std::is_same_v<T, RepairRegCard>)
    {
        regCard.vehicleId.variants = getTablePtr<VehicleView>()->getColValues(utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("brand")),
                                                                            utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("model")),
                                                                            utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("color")),
                                                                            utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("regNumber")));
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::deleteItem()
{
    auto tabs = std::make_tuple(
        TabConfig<OwnerView, OwnerRegCardDeleteReq>{
            m_ui->tabOwners,
            qApp->translate("arsl::MainWindowBase", "Delete owner's registration card"),
            qApp->translate("arsl::MainWindowBase", "Are you sure you want to delete this owner's registration card? All associated vehicle cards will also be deleted."),
            qApp->translate("arsl::MainWindowBase", "No selected owner registration card found")
        },
        TabConfig<VehicleView, VehicleRegCardDeleteReq>{
            m_ui->tabVehicles,
            qApp->translate("arsl::MainWindowBase", "Delete vehicle registration card"),
            qApp->translate("arsl::MainWindowBase", "Are you sure you want to delete this vehicle registration card? All associated repair cards will also be deleted."),
            qApp->translate("arsl::MainWindowBase", "No selected vehicle registration card found")
        },
        TabConfig<RepairView, RepairRegCardDeleteReq>{
            m_ui->tabRepairs,
            qApp->translate("arsl::MainWindowBase", "Delete repair registration card"),
            qApp->translate("arsl::MainWindowBase", "Are you sure you want to delete this repair registration card?"),
            qApp->translate("arsl::MainWindowBase", "No selected repair registration card found")
        },
        TabConfig<VehicleBrandView, VehicleBrandDeleteReq>{
            m_ui->tabBrands,
            qApp->translate("arsl::MainWindowBase", "Delete vehicle brand registration card"),
            qApp->translate("arsl::MainWindowBase", "Are you sure you want to delete this vehicle brand registration card?"),
            qApp->translate("arsl::MainWindowBase", "No selected vehicle brand registration card found")
        }
    );

    const auto * currentTab = m_ui->tabWidget->currentWidget();
    std::apply([&](const auto &... item){
        auto tryProcess = [&](const auto & tab){
            if (currentTab != tab.tabWidget)
            {
                return false;
            }
            using ConfigType = std::decay_t<decltype(tab)>;
            using ViewType = typename ConfigType::ViewType;
            using ReqType = typename ConfigType::ReqType;

            if (const auto id = this->template getTablePtr<ViewType>()->getIdInSelectedRow(); id)
            {
                if (auto answer = Modals::question<Modals::AnswerOptions::No, Modals::AnswerOptions::Yes>(tab.title, tab.questionText, this);
                    answer == Modals::AnswerOptions::Yes)
                {
                    emit m_db->deleteItemRequested(ReqType{id});
                }
            }
            else
            {
                Modals::warning(tab.title, tab.warningText, this);
            }

            return true;
        };

        (tryProcess(item) || ...);
    }, tabs);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openSearchDialog()
{
    if (DialogCaller::openDialogOnce(this, m_searchDialog, m_cfg, m_properties))
    {
        connect(m_searchDialog, &SearchDialogBase::searchRequested, this, &MainWindow::onSearchReq);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openFilterDialog()
{
    QString filterString;
    Id serviceId{};

    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {
        if (auto currentRow = m_ownersTable->currentRow(); currentRow >= 0)
        {
            serviceId = m_ownersTable->getIdInSelectedRow();
            filterString = m_ownersTable->getColValuesInRow(currentRow, utils::getFieldIdx<OwnerView>(BOOST_HANA_STRING("name")),
                                                                        utils::getFieldIdx<OwnerView>(BOOST_HANA_STRING("phone")));
        }
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
    {
        if (auto currentRow = m_vehiclesTable->currentRow(); currentRow >= 0)
        {
            serviceId = m_vehiclesTable->getIdInSelectedRow();
            filterString = m_vehiclesTable->getColValuesInRow(currentRow, utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("brand")),
                                                                          utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("model")),
                                                                          utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("color")),
                                                                          utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("regNumber")));
        }
    }
    else
    {
        return;
    }

    if (DialogCaller::openDialogOnce(this, m_filterDialog, filterString, m_cfg, m_properties))
    {
        m_vehiclesTable->removeFilter();
        m_repairsTable->removeFilter();

        if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
        {
            m_ui->tabWidget->setCurrentWidget(m_ui->tabVehicles);
            m_vehiclesTable->setFilter(serviceId, utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("ownerId")));
            m_repairsTable->setFilter(serviceId, utils::getFieldIdx<RepairView>(BOOST_HANA_STRING("ownerId")));
        }
        else if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
        {
            m_ui->tabWidget->setCurrentWidget(m_ui->tabRepairs);
            m_repairsTable->setFilter(serviceId, utils::getFieldIdx<RepairView>(BOOST_HANA_STRING("vehicleId")));
        }
        connect(m_filterDialog, &FilterDialogBase::finished, this, [this]{ m_vehiclesTable->removeFilter(); m_repairsTable->removeFilter(); });
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setSystemColorTheme()
{
    m_cfg.colorTheme = ColorTheme::ColorThemes::System;
    m_colorTheme.set(m_cfg.colorTheme);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setLightColorTheme()
{
    m_cfg.colorTheme = ColorTheme::ColorThemes::Light;
    m_colorTheme.set(m_cfg.colorTheme);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setDarkColorTheme()
{
    m_cfg.colorTheme = ColorTheme::ColorThemes::Dark;
    m_colorTheme.set(m_cfg.colorTheme);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::registerUiElement(QWidget * widget)
{
    m_uiRegisterElements.push_back(std::make_pair(widget, widget->isEnabled()));
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::disableUi()
{
    for(auto & [element, lastState] : m_uiRegisterElements)
    {
        lastState = element->isEnabled();
        element->setDisabled(true);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::enableUi()
{
    for(auto & [element, lastState] : m_uiRegisterElements)
    {
        element->setEnabled(lastState);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::fillView(ViewContentPtr viewPtr, Id recommendedSelection)
{
    if (!viewPtr) return;

    auto handler = [this, recommendedSelection](const auto & data)
    {
        using ViewType = typename std::decay_t<decltype(data)>::value_type;
        if (decltype(auto) tablePtr = getTablePtr<ViewType>(); tablePtr)
        {
            tablePtr->fill(data, recommendedSelection);
        }
    };

    std::visit(handler, *viewPtr);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::onSearchReq(const QString & str, bool forward)
{
    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {
        getTablePtr<OwnerView>()->search(str, forward);
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
    {
        getTablePtr<VehicleView>()->search(str, forward);
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabRepairs)
    {
        getTablePtr<RepairView>()->search(str, forward);
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabBrands)
    {
        getTablePtr<VehicleBrandView>()->search(str, forward);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::findParentItem()
{
    const auto * currentTab = m_ui->tabWidget->currentWidget();

    if (currentTab == m_ui->tabRepairs)
    {
        tryNavigateTo<RepairView, VehicleView>(BOOST_HANA_STRING("vehicleId"), m_ui->tabVehicles);
    }
    else if (currentTab == m_ui->tabVehicles)
    {
        tryNavigateTo<VehicleView, OwnerView>(BOOST_HANA_STRING("ownerId"), m_ui->tabOwners);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::dbBackup(QString path)
{
    emit m_db->backupRequested(std::move(path));
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::dbRestore(QString path)
{
    emit m_db->restoreRequested(std::move(path));
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::dbInfo()
{
    emit m_db->getInfo();
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::switchLanguage(Language::Languages lang)
{
    m_cfg.lang = lang;
    arsl::Language::switchLanguage(m_uiTranslator, m_appTranslator, lang);
}

template<class TConfig, class TProperties>
template <typename CurrentView, typename TargetView, typename StringC>
inline void MainWindow<TConfig, TProperties>::tryNavigateTo(StringC fieldName, QWidget * targetTab)
{
    auto * currentView = getTablePtr<CurrentView>();
    constexpr auto col = utils::getFieldIdx<CurrentView>(fieldName);

    if (auto * itemPtr = currentView->item(currentView->currentRow(), col); itemPtr)
    {
        const auto relatedId = itemPtr->data(Qt::DisplayRole).toULongLong();
        getTablePtr<TargetView>()->selectRowById(relatedId);
        m_ui->tabWidget->setCurrentWidget(targetTab);
    }
    else
    {
        currentView->flash();
    }
}

}
