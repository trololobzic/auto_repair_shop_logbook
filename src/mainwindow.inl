#pragma once
#include "mainwindow.hpp"

namespace arsl
{

inline MainWindowImpl::MainWindowImpl(QWidget *parent)
    : QMainWindow(parent)
    , m_ui(new Ui::MainWindow)
{
    m_ui->setupUi(this);

    putTableOnTab<OwnerView>(m_ui->tabOwners);
    putTableOnTab<VehicleView>(m_ui->tabVehicles);
    putTableOnTab<RepairView>(m_ui->tabRepairs);
    putTableOnTab<VehicleBrandView>(m_ui->tabBrands);


    connect(m_ui->tabWidget, &QTabWidget::currentChanged, this, &MainWindowImpl::onTabChanged );
    //connect(m_ui->pushButtonNew, &QPushButton::clicked, [this]{ this->openNewItemDialog(); });
    connect(m_ui->pushButtonNew, &QPushButton::clicked, this, &MainWindowImpl::openNewItemDialog);
    connect(m_ui->pushButtonOpen, &QPushButton::clicked, [this]{ this->openEditItemDialog(); });
    connect(m_ui->pushButtonRemove, &QPushButton::clicked, [this]{ this->deleteItem(); });
    connect(m_ui->pushButtonFind, &QPushButton::clicked, [this]{ this->openSearchDialog(); });
    connect(m_ui->pushButtonParent, &QPushButton::clicked, [this]{ /*TODO*/});


    connect(m_ownersTable, &QTableWidget::doubleClicked, [this]{ this->openEditItemDialog(); });

    //m_newItemMenu = new QMenu(m_ui->pushButtonNew);
    //m_ui->pushButtonNew->setMenu(m_newItemMenu);
}

inline MainWindowImpl::~MainWindowImpl()
{
    delete m_ui;
}

inline void MainWindowImpl::closeEvent(QCloseEvent *event)
{
    if (Modals::question<Modals::AnswerOptions::Yes, Modals::AnswerOptions::No>(tr("Closing logbook"), tr("Are you sure you want to close the application?"), this) ==
            Modals::AnswerOptions::Yes)
    {
        event->accept();
    }
    else
    {
    	event->ignore();
    }
}

inline void MainWindowImpl::on_actionRussian_triggered()
{
    QTranslator t;
    //t.load(":/repairs_accounting_ru_RU.qm");

    //qApp->installTranslator(&t);
}

inline void MainWindowImpl::on_actionSystemTheme_triggered(bool)
{
    //m_ui->actionSystemTheme->setChecked(false);
    m_ui->actionLightTheme->setChecked(false);
    m_ui->actionDarkTheme->setChecked(false);
    setSystemColorTheme();
}

inline void MainWindowImpl::on_actionLightTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(false);
    //m_ui->actionLightTheme->setChecked(false);
    m_ui->actionDarkTheme->setChecked(false);
    setLightColorTheme();
}

inline void MainWindowImpl::on_actionDarkTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(false);
    m_ui->actionLightTheme->setChecked(false);
    //m_ui->actionDarkTheme->setChecked(false);
    setDarkColorTheme();
}

template<typename ViewType>
ReadOnlyTableWidget *& MainWindowImpl::getTablePtr() &
{
    if constexpr (std::is_same_v<ViewType, OwnerView>)
    {
        return this->m_ownersTable;
    }
    else if constexpr (std::is_same_v<ViewType, VehicleView>)
    {
        return this->m_vehiclesTable;
    }
    else if constexpr (std::is_same_v<ViewType, RepairView>)
    {
        return this->m_repairsTable;
    }
    else if constexpr (std::is_same_v<ViewType, VehicleBrandView>)
    {
        return this->m_brandsTable;
    }
}

template<typename ViewType>
inline void MainWindowImpl::putTableOnTab(QWidget *& tab)
{
    decltype(auto) table = getTablePtr<ViewType>();
    auto * hLayout = new QGridLayout(tab);
    table = new std::remove_pointer_t<std::decay_t<decltype(table)>>(ViewType::columnsNames(), tab);
    hLayout->addWidget(table);
}

inline void MainWindowImpl::onTabChanged(int tab)
{
    //TODO
    qDebug() << "Tab changed to " << tab;
}
/*
inline void MainWindowImpl::on_pushButtonFind_clicked()
{
    openSearchDialog();
}

inline void MainWindowImpl::on_pushButtonFilter_clicked()
{
    //TODO
}
*/

template<class TConfig, class TProperties>
inline MainWindow<TConfig, TProperties>::MainWindow(TConfig & cfg, TProperties & details) :
    DatabaseManagerBase(cfg.dbPath),
    m_cfg(cfg),
    m_properties(details)
{
    const QRect & geometry = m_properties.mainWindowGeometry;
    if (geometry != QRect())
    {
        setGeometry(geometry);
    }

    switch(m_cfg.colorTheme)
    {
        case TConfig::ColorTheme::System:
            setSystemColorTheme();
            m_ui->actionSystemTheme->setChecked(true);
            break;

        case TConfig::ColorTheme::Light:
            setLightColorTheme();
            m_ui->actionLightTheme->setChecked(true);
            break;

        case TConfig::ColorTheme::Dark:
            setDarkColorTheme();
            m_ui->actionDarkTheme->setChecked(true);
            break;
    }

    ProgressBar::init(this);
    QObject::connect(this, &DatabaseManagerBase::progressStarted, [this](int totalSteps){ ProgressBarBase::start(totalSteps); });
    QObject::connect(this, &DatabaseManagerBase::progressValueChanged, [this](int currentStep){ ProgressBarBase::progress(currentStep); });
    QObject::connect(this, &DatabaseManagerBase::progressFinished, [this]{ ProgressBarBase::finish(); });

    // QObject::connect(this, &DatabaseManagerBase::dbError, [this](auto report)
    //                                                             {
    //                                                                 Modals::critical(QWidget::tr("Database query error"), report, this);
    //                                                             });

    // QObject::connect(this, &DatabaseManagerBase::initFinished, [this](auto res)
    //                                                             {
    //                                                                 //TODO: set init flag and close logo
    //                                                                 if (!res)
    //                                                                 {
    //                                                                     Modals::critical(QWidget::tr("Database init"), res.description(), this);
    //                                                                     QCoreApplication::quit();
    //                                                                 }
    //                                                             });

    // QObject::connect(this, &DatabaseManagerBase::ownersListReady, [this](auto ownersList, auto recommendedSelection){ this->m_ownersTable->fill(std::move(ownersList), recommendedSelection); });

    // QObject::connect(this, &DatabaseManagerBase::ownerRegCardReady,[this](auto ownerRegCard){
    //                                                                     RegCardDialog dialog(std::move(ownerRegCard), m_properties.ownerRegCardGeometry, this);
    //                                                                     if (dialog.exec() == QDialog::Accepted)
    //                                                                     {
    //                                                                         auto owner = dialog.getRegCard();
    //                                                                         emit this->saveEditedOwner(owner);
    //                                                                     } });

    QObject::connect(this, &DatabaseManagerBase::viewReadingFinished, [this](auto viewPtr, auto recommendedSelection){ this->fillView(viewPtr, recommendedSelection); });

    registerUiElement(m_ui->pushButtonNew);
    registerUiElement(m_ui->pushButtonOpen);
    registerUiElement(m_ui->pushButtonFind);
    registerUiElement(m_ui->pushButtonFilter);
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
    //auto ownersServiceList = getTablePtr<VehicleView>()->getColValues(utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("ownerInfo")));
    //qDebug() << ownersServiceList;

    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {
        //TODO: check if owners list is empty
        if (m_ownersTable->currentRow() < 0)
        {
            openNewItemDialog<OwnerRegCard>();
            return;
        }

        const auto choice = Modals::radioMessageBox(QObject::tr("Adding a new item"),
            {QObject::tr("Adding a new owner registration card"), QObject::tr("Adding a new vehicle registration card for selected owner")}, this);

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
        //TODO: check if vehicles list is empty
        if (m_vehiclesTable->currentRow() < 0)
        {
            openNewItemDialog<VehicleRegCard>();
            return;
        }

        const auto choice = Modals::radioMessageBox(QObject::tr("Adding a new item"),
            {QObject::tr("Adding a new vehicle registration card"), QObject::tr("Adding a new repair registration card for selected vehicle")}, this);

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
        openNewItemDialog<RepairRegCard>();
        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabBrands)
    {
        openNewItemDialog<VehicleBrand>();
        return;
    }






    //TODO
    // OwnerRegCard ownerRegCard;
    // RegCardDialog dialog(ownerRegCard, m_properties.ownerRegCardGeometry, this);
    // if (dialog.exec() == QDialog::Accepted)
    // {
    //     auto owner = dialog.getRegCard();
    //     //emit this->saveNewOwner(owner);
    //     //TODO
    // }
}
/*
template<class TConfig, class TProperties>
template<class TRegCard>
inline void MainWindow<TConfig, TProperties>::openRegCardDialog()
{

}
*/



template<class TConfig, class TProperties>
template<class T>
inline void MainWindow<TConfig, TProperties>::openNewItemDialog()
{
    T regCard{};

    if constexpr (std::is_same_v<T, VehicleRegCard>)
    {
        regCard.ownerId.variants = getTablePtr<OwnerView>()->getColValues(utils::getFieldIdx<OwnerView>(BOOST_HANA_STRING("name")),
                                                                          utils::getFieldIdx<OwnerView>(BOOST_HANA_STRING("phone")));
        regCard.ownerId.choice = getTablePtr<OwnerView>()->getIdInSelectedRow();

        regCard.brandId.variants = getTablePtr<VehicleBrand>()->getColValues(utils::getFieldIdx<VehicleBrand>(BOOST_HANA_STRING("name")));
        regCard.brandId.choice = getTablePtr<VehicleBrand>()->getIdInSelectedRow();
    }
    else if constexpr (std::is_same_v<T, RepairRegCard>)
    {
        regCard.vehicleId.variants = getTablePtr<VehicleView>()->getColValues(utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("brand")),
                                                                              utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("model")),
                                                                              utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("color")),
                                                                              utils::getFieldIdx<VehicleView>(BOOST_HANA_STRING("regNumber")));
        regCard.vehicleId.choice = getTablePtr<VehicleView>()->getIdInSelectedRow();
    }
    else if constexpr (std::is_same_v<T, VehicleBrand>)
    {
        regCard.userType = true;
    }

    //if (RegCardDialog dialog(std::move(regCard), m_properties.ownerRegCardGeometry, this); dialog.exec() == QDialog::Accepted)
    if (RegCardDialog dialog(std::move(regCard), getGeomertyRef<T>(), this); dialog.exec() == QDialog::Accepted)
    {
        regCard = dialog.getRegCard();
        emit this->savingNewItemRequested(std::move(regCard));
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openEditItemDialog()
{
    //TODO
    if (const auto id = m_ownersTable->getIdInSelectedRow(); id)
    {
        //emit this->getOwnerRegCard(id);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::deleteItem()
{
    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {

        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
    {
        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabRepairs)
    {

        return;
    }

    if (m_ui->tabWidget->currentWidget() == m_ui->tabBrands)
    {

        return;
    }
    //TODO
    // if (const auto id = m_ownersTable->getIdInSelectedRow(); id)
    // {
    //     if (Modals::question<Modals::AnswerOptions::No, Modals::AnswerOptions::Yes>(
    //             QWidget::tr("Delete item"), QWidget::tr("Are you sure you want to delete the owner's registration card and all cards of his vehicles?"), this) == Modals::AnswerOptions::Yes)
    //     {
    //         //emit this->deleteOwner(id);
    //     }
    // }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openSearchDialog()
{
    //Modals::progress("AAAA", "BBBB", []{ std::this_thread::sleep_for(std::chrono::milliseconds(5000)); }, this);
    //ProgressBar::run([]{ std::this_thread::sleep_for(std::chrono::milliseconds(5000)); });

    //ProgressBar::run([]{ qDebug() << "1"; std::this_thread::sleep_for(std::chrono::milliseconds(1000));},
    //                            []{qDebug() << "2"; std::this_thread::sleep_for(std::chrono::milliseconds(1000));},
    //                           []{qDebug() << "3"; std::this_thread::sleep_for(std::chrono::milliseconds(1000));});

    //ProgressBar::run<int>([]{ std::this_thread::sleep_for(std::chrono::milliseconds(1000)); return 10; },
    //                    [](int & res){ qDebug() << res; });


    this->openDialogOnce(m_ui->tabWidget, m_searchDialog, m_cfg, m_properties);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setSystemColorTheme()
{
    ColorTheme::setSystem();
    m_cfg.colorTheme = TConfig::ColorTheme::System;
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setLightColorTheme()
{
    ColorTheme::setLight();
    m_cfg.colorTheme = TConfig::ColorTheme::Light;
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setDarkColorTheme()
{
    ColorTheme::setDark();
    m_cfg.colorTheme = TConfig::ColorTheme::Dark;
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
inline void MainWindow<TConfig, TProperties>::fillView(ViewContentPtr viewPtr, quint64 recommendedSelection)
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

/*
template<class TConfig, class TProperties>
template<class TTabWidget, class TDialog>
inline void MainWindow<TConfig, TProperties>::openDialogOnce(const TTabWidget & tabWidget, TDialog* & dialogPtr)
{
    if (!dialogPtr)
    {
        dialogPtr = new TDialog(m_cfg, m_properties, tabWidget);
        //connect(dialogPtr, &QDialog::finished, this, [&]{ dialogPtr = nullptr; QObject::disconnect(tabWidget, &QTabWidget::currentChanged, dialogPtr, 0); });
        connect(dialogPtr, &QDialog::finished, this, [&]{ dialogPtr->close(); dialogPtr = nullptr; });
        //connect(tabWidget, &QTabWidget::currentChanged, [&]{ if (dialogPtr){ dialogPtr->close(); } });
        dialogPtr->setAttribute(Qt::WA_DeleteOnClose);
        dialogPtr->show();
    }
    else
    {
        dialogPtr->raise();
        dialogPtr->activateWindow();
    }
}
*/

#if 0
template<class TConfig, class TProperties>
template<typename TOwnersList>
inline void MainWindow<TConfig, TProperties>::refreshOwnersTable(TOwnersList ownersList)
{
    m_ownersTable->fill(ownersList);
    #if 0
    auto table = m_ownersTable;

    table->clearContents();
    table->setSortingEnabled(false); //disable sorting due incorrect filling
    BOOST_SCOPE_EXIT_TPL(table)
    {
        table->setSortingEnabled(true);
    }
    BOOST_SCOPE_EXIT_END

    auto row = 0;
    for (const auto & owner : qAsConst(ownersList))
	{
        auto col = 0;
        table->insertRow(row);
        table->setItem(row, col++, owner.id);
        table->setItem(row, col++, owner.name);
        table->setItem(row, col++, owner.phone);
        table->setItem(row, col++, owner.address);
        table->setItem(row, col++, owner.attachmentsCount/*, QColor(Qt::GlobalColor::red)*/);
        table->setItem(row, col++, owner.vehiclesCount);
        table->setItem(row, col++, owner.repairsCount);
        table->setItem(row, col++, owner.dtsCreated);
        table->setItem(row, col++, owner.dtsUpdated);
        row++;
    }

    table->resizeColumnsToContents();

    #endif
}
#endif
}
