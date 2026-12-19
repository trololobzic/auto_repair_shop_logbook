#pragma once
#ifdef __INTELLISENSE__
#include "mainwindow.hpp"
#endif

namespace arsl
{

inline MainWindowBase::MainWindowBase(QWidget *parent)
    : QMainWindow(parent)
    , m_ui(new Ui::MainWindow)
{
    m_ui->setupUi(this);

    // TODO: should make tabs movable?
    //m_ui->tabWidget->setMovable(true);

    //need for left, right, up, down buttons handlers
    this->installEventFilter(this);
    m_ui->tabWidget->installEventFilter(this);
    m_ui->tabWidget->tabBar()->installEventFilter(this);

    putTableOnTab<OwnerView>(m_ui->tabOwners);
    putTableOnTab<VehicleView>(m_ui->tabVehicles);
    putTableOnTab<RepairView>(m_ui->tabRepairs);
    putTableOnTab<VehicleBrandView>(m_ui->tabBrands);

    connect(m_ui->pushButtonNew,    &QPushButton::clicked,          this, &MainWindowBase::openNewItemDialog);
    connect(m_ui->pushButtonOpen,   &QPushButton::clicked,          this, &MainWindowBase::openEditItemDialog);
    connect(m_ui->pushButtonRemove, &QPushButton::clicked,          this, &MainWindowBase::deleteItem);
    connect(m_ui->pushButtonFind,   &QPushButton::clicked,          this, &MainWindowBase::openSearchDialog);
    connect(m_ui->pushButtonFilter, &QPushButton::clicked,          this, &MainWindowBase::openFilterDialog);
    connect(m_ui->pushButtonParent, &QPushButton::clicked,          this, &MainWindowBase::findParentItem);

    connect(m_ownersTable,          &QTableWidget::doubleClicked,   this, &MainWindowBase::openEditItemDialog);
    connect(m_vehiclesTable,        &QTableWidget::doubleClicked,   this, &MainWindowBase::openEditItemDialog);
    connect(m_repairsTable,         &QTableWidget::doubleClicked,   this, &MainWindowBase::openEditItemDialog);
    connect(m_brandsTable,          &QTableWidget::doubleClicked,   this, &MainWindowBase::openEditItemDialog);

    connect(m_ownersTable,    &ReadOnlyTableWidget::putOnTopRequested, this, [this]{ this->m_ui->tabWidget->setCurrentWidget(this->m_ui->tabOwners); });
    connect(m_vehiclesTable,  &ReadOnlyTableWidget::putOnTopRequested, this, [this]{ this->m_ui->tabWidget->setCurrentWidget(this->m_ui->tabVehicles); });
    connect(m_repairsTable,   &ReadOnlyTableWidget::putOnTopRequested, this, [this]{ this->m_ui->tabWidget->setCurrentWidget(this->m_ui->tabRepairs); });
    connect(m_brandsTable,    &ReadOnlyTableWidget::putOnTopRequested, this, [this]{ this->m_ui->tabWidget->setCurrentWidget(this->m_ui->tabBrands); });

    connect(m_ownersTable,    &ReadOnlyTableWidget::redrawUiRequested,  this, [this]{ QMetaObject::invokeMethod(this, &MainWindowBase::updateButtonsState, Qt::QueuedConnection); });
    connect(m_vehiclesTable,  &ReadOnlyTableWidget::redrawUiRequested,  this, [this]{ QMetaObject::invokeMethod(this, &MainWindowBase::updateButtonsState, Qt::QueuedConnection); });
    connect(m_repairsTable,   &ReadOnlyTableWidget::redrawUiRequested,  this, [this]{ QMetaObject::invokeMethod(this, &MainWindowBase::updateButtonsState, Qt::QueuedConnection); });
    connect(m_brandsTable,    &ReadOnlyTableWidget::redrawUiRequested,  this, [this]{ QMetaObject::invokeMethod(this, &MainWindowBase::updateButtonsState, Qt::QueuedConnection); });
    connect(m_ui->tabWidget,  &QTabWidget::currentChanged,          this, [this]{ QMetaObject::invokeMethod(this, &MainWindowBase::updateButtonsState, Qt::QueuedConnection); });

    updateButtonsState();
    m_ui->tabWidget->setFocus();
}

inline MainWindowBase::~MainWindowBase()
{
    delete m_ui;
}

inline void MainWindowBase::closeEvent(QCloseEvent * event)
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

inline void MainWindowBase::changeEvent(QEvent * event)
{
    if (event->type() == QEvent::LanguageChange)
    {
        if (m_ui)
        {
            m_ui->retranslateUi(this);
        }

        for (const auto & updateTable : m_tableUpdaters)
        {
            updateTable();
        }
    }
    QMainWindow::changeEvent(event);
}

inline void MainWindowBase::on_actionRussian_triggered()
{
    switchLanguage(Language::Languages::ru);
}

inline void MainWindowBase::on_actionEnglish_triggered()
{
    switchLanguage(Language::Languages::en);
}

inline void MainWindowBase::on_actionSystemTheme_triggered(bool)
{
    m_ui->actionLightTheme->setChecked(false);
    m_ui->actionDarkTheme->setChecked(false);
    setSystemColorTheme();
}

inline void MainWindowBase::on_actionLightTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(false);
    m_ui->actionDarkTheme->setChecked(false);
    setLightColorTheme();
}

inline void MainWindowBase::on_actionDarkTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(false);
    m_ui->actionLightTheme->setChecked(false);
    setDarkColorTheme();
}

inline void MainWindowBase::on_actionAbout_triggered()
{
    const auto aboutText = tr(R"(<h2>Auto repair shop logbook</h2>
<p>The application is designed to automate auto repair shop workflows:</p>
<ul>
  <li>Quick search and management of the <b>client</b> database</li>
  <li>Tracking of <b>vehicles</b> (ownership history, VIN, mileage)</li>
  <li>Control of <b>repairs</b> and job stages</li>
</ul>
<hr>
<p>This software is an Open Source project
distributed under the terms of the permissive <b>MIT License</b>.</p>
<table border='0' cellpadding='4'>
<tr><td><b>Repository:</b></td><td><a href='https://github.com/trololobzic/auto_repair_shop_logbook'>https://github.com/...</a></td></tr>
<tr><td><b>Feedback:</b></td><td><a href='https://github.com/trololobzic/auto_repair_shop_logbook/issues/new'>report a bug / suggest an idea</a></td></tr>
</table>
<hr>
<p>Credits and Third-Party Components:
<ul>
  <li>Developed using the <b>Qt 5</b> framework (<a href='https://doc.qt.io/archives/qt-5.15/lgpl.html'>GNU LGPL v3 license</a>)</li>
  <li>Utilizes <b>Boost C++ Libraries</b> (<a href='https://www.boost.org/LICENSE_1_0.txt'>Boost Software License v1.0</a>)</li>
  <li>Powered by the <b>SQLite</b> database engine (<a href='https://www.sqlite.org/copyright.html'>Public Domain</a>)</li>
  <li>Graphical icons provided by <a href='https://flaticon.com'>Flaticon</a></li></p>
<ul>
<hr>
<p align='right'><small>© 2026 | Trololobzic | Nizhny Novgorod, Russia</small></p>)");

    QMessageBox::about(this, tr("About"), aboutText);
    return;
}

template<typename ViewType>
ReadOnlyTableWidget *& MainWindowBase::getTablePtr() &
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
    else
    {
        utils::compileError();
    }
}

template<typename ViewType>
inline void MainWindowBase::putTableOnTab(QWidget *& tab)
{
    decltype(auto) table = getTablePtr<ViewType>();
    auto * hLayout = new QGridLayout(tab);
    table = new std::remove_pointer_t<std::decay_t<decltype(table)>>(ViewType::columnsNames(), tab);
    hLayout->addWidget(table);

    m_tablesMap[tab] = table;
    table->installEventFilter(this);

    //dynamic translation hint
    m_tableUpdaters.push_back([table]{
        if (table) {
            table->setHorizontalHeaderLabels(utils::toQStringList(ViewType::columnsNames()));
        }
    });
}

inline void MainWindowBase::updateButtonsState()
{
    if (m_ui->tabWidget->currentWidget() == m_ui->tabOwners)
    {
        const auto selectedItems = getTablePtr<OwnerView>()->selectedItems();
        m_ui->pushButtonNew->setEnabled(true);
        m_ui->pushButtonOpen->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonFind->setEnabled(true);
        m_ui->pushButtonParent->setEnabled(false);
        m_ui->pushButtonFilter->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonRemove->setEnabled(!selectedItems.isEmpty());
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabVehicles)
    {
        const auto selectedItems = getTablePtr<VehicleView>()->selectedItems();
        m_ui->pushButtonNew->setEnabled(true);
        m_ui->pushButtonOpen->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonFind->setEnabled(true);
        m_ui->pushButtonParent->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonFilter->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonRemove->setEnabled(!selectedItems.isEmpty());
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabRepairs)
    {
        const auto selectedItems =  getTablePtr<RepairView>()->selectedItems();
        m_ui->pushButtonNew->setEnabled(true);
        m_ui->pushButtonOpen->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonFind->setEnabled(true);
        m_ui->pushButtonParent->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonFilter->setEnabled(false);
        m_ui->pushButtonRemove->setEnabled(!selectedItems.isEmpty());
    }
    else if (m_ui->tabWidget->currentWidget() == m_ui->tabBrands)
    {
        const auto selectedItems = getTablePtr<VehicleBrandView>()->selectedItems();
        m_ui->pushButtonNew->setEnabled(true);
        m_ui->pushButtonOpen->setEnabled(!selectedItems.isEmpty());
        m_ui->pushButtonFind->setEnabled(true);
        m_ui->pushButtonParent->setEnabled(false);
        m_ui->pushButtonFilter->setEnabled(false); //TODO: ?
        m_ui->pushButtonRemove->setEnabled(!selectedItems.isEmpty());
    }
}

inline bool MainWindowBase::eventFilter(QObject * obj, QEvent * event)
{
    if (event->type() == QEvent::KeyPress)
    {
        QKeyEvent * keyEvent = static_cast<QKeyEvent*>(event);
        int key = keyEvent->key();

        if (key == Qt::Key_Left || key == Qt::Key_Right)
        {
            int count = m_ui->tabWidget->count();
            if (count > 0)
            {
                int current = m_ui->tabWidget->currentIndex();
                int next = (key == Qt::Key_Right) ? (current + 1) % count : (current - 1 + count) % count;

                m_ui->tabWidget->setCurrentIndex(next);

                if (auto * tablePtr = m_tablesMap[m_ui->tabWidget->currentWidget()]; tablePtr)
                {
                    tablePtr->setFocus();
                }
            }

            //event was handled. Do not push it
            return true;
        }

        if (key == Qt::Key_Up || key == Qt::Key_Down)
        {
            if (auto * tablePtr = m_tablesMap[m_ui->tabWidget->currentWidget()]; tablePtr)
            {
                if (!tablePtr->hasFocus())
                {
                    tablePtr->setFocus();
                    QApplication::sendEvent(tablePtr, keyEvent);
                    //event was handled. Do not push it
                    return true;
                }
                return false;
            }
        }

        if (key == Qt::Key_Enter || key == Qt::Key_Return)
        {
            openEditItemDialog();

            //event was handled. Do not push it
            return true;
        }
    }


    return QMainWindow::eventFilter(obj, event);
}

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

        const auto choice = Modals::radioMessageBox(qApp->translate("MainWindowBase", "Add new item"),
            {qApp->translate("MainWindowBase", "Adding a new owner registration card"),
            qApp->translate("MainWindowBase", "Adding a new vehicle registration card for selected owner")}, this);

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
            Modals::warning(qApp->translate("MainWindowBase", "Add new item"),
                            qApp->translate("MainWindowBase", "No owner registration cards available. Cannot add a new vehicle registration card."), this);
            return;
        }

        if (!m_vehiclesTable->rowCount() || m_vehiclesTable->currentRow() < 0)
        {
            openNewItemDialog<VehicleRegCard>();
            return;
        }

        const auto choice = Modals::radioMessageBox(qApp->translate("MainWindowBase", "Add new item"),
                                                    {qApp->translate("MainWindowBase", "Adding a new vehicle registration card"),
                                                    qApp->translate("MainWindowBase", "Adding a new repair registration card for selected vehicle")}, this);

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
            Modals::warning(qApp->translate("MainWindowBase", "Add new item"),
                            qApp->translate("MainWindowBase", "No vehicle registration cards available. Cannot add a new repair registration card."), this);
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
            qApp->translate("MainWindowBase", "Delete owner's registration card"),
            qApp->translate("MainWindowBase", "Are you sure you want to delete this owner's registration card? All associated vehicle cards will also be deleted."),
            qApp->translate("MainWindowBase", "No selected owner registration card found")
        },
        TabConfig<VehicleView, VehicleRegCardDeleteReq>{
            m_ui->tabVehicles,
            qApp->translate("MainWindowBase", "Delete vehicle registration card"),
            qApp->translate("MainWindowBase", "Are you sure you want to delete this vehicle registration card? All associated repair cards will also be deleted."),
            qApp->translate("MainWindowBase", "No selected vehicle registration card found")
        },
        TabConfig<RepairView, RepairRegCardDeleteReq>{
            m_ui->tabRepairs,
            qApp->translate("MainWindowBase", "Delete repair registration card"),
            qApp->translate("MainWindowBase", "Are you sure you want to delete this repair registration card?"),
            qApp->translate("MainWindowBase", "No selected repair registration card found")
        },
        TabConfig<VehicleBrandView, VehicleBrandDeleteReq>{
            m_ui->tabBrands,
            qApp->translate("MainWindowBase", "Delete vehicle brand registration card"),
            qApp->translate("MainWindowBase", "Are you sure you want to delete this vehicle brand registration card?"),
            qApp->translate("MainWindowBase", "No selected vehicle brand registration card found")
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
        connect(m_searchDialog, &SearchDialogImpl::searchRequested, this, &MainWindow::onSearchReq);
    }
}

template<class TConfig, class TProperties>
inline void MainWindow<TConfig, TProperties>::openFilterDialog()
{
    QString filterString;
    Id serviceId;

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
        connect(m_filterDialog, &FilterDialogImpl::finished, this, [this]{ m_vehiclesTable->removeFilter(); m_repairsTable->removeFilter(); });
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
    //this->updateButtonsState();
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
