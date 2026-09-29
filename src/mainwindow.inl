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


    connect(m_ui->tabWidget,        &QTabWidget::currentChanged,    this, &MainWindowImpl::onTabChanged );
    connect(m_ui->pushButtonNew,    &QPushButton::clicked,          this, &MainWindowImpl::openNewItemDialog);
    connect(m_ui->pushButtonOpen,   &QPushButton::clicked,          this, &MainWindowImpl::openEditItemDialog);
    connect(m_ui->pushButtonRemove, &QPushButton::clicked,          this, &MainWindowImpl::deleteItem);
    connect(m_ui->pushButtonFind,   &QPushButton::clicked,          this, &MainWindowImpl::openSearchDialog);
    connect(m_ui->pushButtonParent, &QPushButton::clicked,          [this]{ /*TODO*/});

    connect(this->m_ownersTable,    &QTableWidget::doubleClicked,   this, &MainWindowImpl::openEditItemDialog);
    connect(this->m_vehiclesTable,  &QTableWidget::doubleClicked,   this, &MainWindowImpl::openEditItemDialog);
    connect(this->m_repairsTable,   &QTableWidget::doubleClicked,   this, &MainWindowImpl::openEditItemDialog);
    connect(this->m_brandsTable,    &QTableWidget::doubleClicked,   this, &MainWindowImpl::openEditItemDialog);
}

inline MainWindowImpl::~MainWindowImpl()
{
    delete m_ui;
}

inline void MainWindowImpl::closeEvent(QCloseEvent * event)
{
    if (Modals::question<Modals::AnswerOptions::No, Modals::AnswerOptions::Yes>(tr("Closing logbook"), tr("Are you sure you want to close the application?"), this) ==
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
    m_cfg(cfg),
    m_properties(details),
    m_progressBar(this),
    m_db(cfg.dbPath)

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

    //ProgressBar::init(this);
    QObject::connect(&m_db, &DatabaseManager::progressStarted, &m_progressBar, &ProgressBar::start);
    QObject::connect(&m_db, &DatabaseManager::progressValueChanged, &m_progressBar, &ProgressBar::progress);
    QObject::connect(&m_db, &DatabaseManager::progressFinished, &m_progressBar, &ProgressBar::finish);

    QObject::connect(&m_progressBar, &ProgressBar::disableUi, this,  &MainWindow::disableUi);
    QObject::connect(&m_progressBar, &ProgressBar::enableUi, this, &MainWindow::enableUi);

    QObject::connect(&m_db, &DatabaseManager::errorOccured, [this](auto report)
                                                                {
                                                                    //TODO
                                                                    Modals::critical(QWidget::tr("Database query error"), report, this);
                                                                });

    // QObject::connect(this, &DatabaseManager::initFinished, [this](auto res)
    //                                                             {
    //                                                                 //TODO: set init flag and close logo
    //                                                                 if (!res)
    //                                                                 {
    //                                                                     Modals::critical(QWidget::tr("Database init"), res.description(), this);
    //                                                                     QCoreApplication::quit();
    //                                                                 }
    //                                                             });

    // QObject::connect(this, &DatabaseManager::ownersListReady, [this](auto ownersList, auto recommendedSelection){ this->m_ownersTable->fill(std::move(ownersList), recommendedSelection); });

    // QObject::connect(this, &DatabaseManager::ownerRegCardReady,[this](auto ownerRegCard){
    //                                                                     RegCardDialog dialog(std::move(ownerRegCard), m_properties.ownerRegCardGeometry, this);
    //                                                                     if (dialog.exec() == QDialog::Accepted)
    //                                                                     {
    //                                                                         auto owner = dialog.getRegCard();
    //                                                                         emit this->saveEditedOwner(owner);
    //                                                                     } });

    //QObject::connect(&m_db, &DatabaseManager::viewReadingFinished, [this](auto viewPtr, auto recommendedSelection){ this->fillView(viewPtr, recommendedSelection); });
    QObject::connect(&m_db, &DatabaseManager::viewReadingFinished, this, &MainWindow::fillView);
    QObject::connect(&m_db, &DatabaseManager::regCardReadingFinished, this, &MainWindow::openEditRegCardDialog);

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
        if (!m_ownersTable->rowCount())
        {
            Modals::warning(QObject::tr("Add new item"), QObject::tr("No owner registration cards available. Cannot add a new vehicle registration card."), this);
            return;
        }

        if (!m_vehiclesTable->rowCount() || m_vehiclesTable->currentRow() < 0)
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
        if (!m_vehiclesTable->rowCount())
        {
            Modals::warning(QObject::tr("Add new item"), QObject::tr("No vehicle registration cards available. Cannot add a new repair registration card."), this);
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
    fillRegCardServiceData(regCard);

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
        emit m_db.savingNewItemRequested(std::make_shared<RegCardWrapper>(std::move(regCard)));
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
        emit m_db.editItemRequested(editRequest);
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
            fillRegCardServiceData(regCard);
            using RegCardType = std::decay_t<decltype(regCard)>;
            if (RegCardDialog dialog(regCard, getGeomertyRef<RegCardType>(), this); dialog.exec() == QDialog::Accepted)
            {
                regCard = dialog.getRegCard();
                m_db.savingEditedItemRequested(std::make_shared<RegCardWrapper>(std::move(*regCardWrapper)));
            }
        }, *regCardWrapper);
}

template<class TConfig, class TProperties>
template<class T>
inline void MainWindow<TConfig, TProperties>::fillRegCardServiceData(T & regCard)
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
            QObject::tr("Delete owner's registration card"),
            QObject::tr("Are you sure you want to delete this owner's registration card? All associated vehicle cards will also be deleted."),
            QObject::tr("No selected owner registration card found")
        },
        TabConfig<VehicleView, VehicleRegCardDeleteReq>{
            m_ui->tabVehicles,
            QObject::tr("Delete vehicle registration card"),
            QObject::tr("Are you sure you want to delete this vehicle registration card? All associated repair cards will also be deleted."),
            QObject::tr("No selected vehicle registration card found")
        },
        TabConfig<RepairView, RepairRegCardDeleteReq>{
            m_ui->tabRepairs,
            QObject::tr("Delete repair registration card"),
            QObject::tr("Are you sure you want to delete this repair registration card?"),
            QObject::tr("No selected repair registration card found")
        },
        TabConfig<VehicleBrandView, VehicleBrandDeleteReq>{
            m_ui->tabBrands,
            QObject::tr("Delete vehicle brand registration card"),
            QObject::tr("Are you sure you want to delete this vehicle brand registration card?"),
            QObject::tr("No selected vehicle brand registration card found")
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
                    emit m_db.deleteItemRequested(ReqType{id});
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
    //Modals::progress("AAAA", "BBBB", []{ std::this_thread::sleep_for(std::chrono::milliseconds(5000)); }, this);
    //ProgressBar::run([]{ std::this_thread::sleep_for(std::chrono::milliseconds(5000)); });

    //ProgressBar::run([]{ qDebug() << "1"; std::this_thread::sleep_for(std::chrono::milliseconds(1000));},
    //                            []{qDebug() << "2"; std::this_thread::sleep_for(std::chrono::milliseconds(1000));},
    //                           []{qDebug() << "3"; std::this_thread::sleep_for(std::chrono::milliseconds(1000));});

    //ProgressBar::run<int>([]{ std::this_thread::sleep_for(std::chrono::milliseconds(1000)); return 10; },
    //                    [](int & res){ qDebug() << res; });


    DialogCaller::openDialogOnce(m_ui->tabWidget, m_searchDialog, m_cfg, m_properties);
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setSystemColorTheme()
{
    m_color.setSystem();
    m_cfg.colorTheme = TConfig::ColorTheme::System;
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setLightColorTheme()
{
    m_color.setLight();
    m_cfg.colorTheme = TConfig::ColorTheme::Light;
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::setDarkColorTheme()
{
    m_color.setDark();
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

}
