#include <QFileDialog>
#include <QDateTime>

#include "base.hpp"

namespace arsl
{

MainWindowBase::MainWindowBase(QWidget *parent)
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

MainWindowBase::~MainWindowBase()
{
    delete m_ui;
}

void MainWindowBase::closeEvent(QCloseEvent * event)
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

void MainWindowBase::changeEvent(QEvent * event)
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

void MainWindowBase::on_actionDbInfo_triggered()
{
    dbInfo();
}

void MainWindowBase::on_actionDbBackup_triggered()
{
    auto timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    auto fileName = QString("db_%1.bak").arg(timestamp);

    const auto filePath = QFileDialog::getSaveFileName(this, tr("Save"), QDir::currentPath() + "/" + fileName, tr("Backups (*.bak);;All files (*)"));
    if (!filePath.isEmpty())
    {
        dbBackup(std::move(filePath));
    }
}

void MainWindowBase::on_actionDbRestore_triggered()
{
    auto filePath = QFileDialog::getOpenFileName(this, tr("Open"), QDir::currentPath(), tr("Backups (*.bak);;All files (*)"));
    if (!filePath.isEmpty())
    {
        dbRestore(std::move(filePath));
    }
}

void MainWindowBase::on_actionRussian_triggered()
{
    switchLanguage(Language::Languages::ru);
}

void MainWindowBase::on_actionEnglish_triggered()
{
    switchLanguage(Language::Languages::en);
}

void MainWindowBase::on_actionSystemTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(true);
    m_ui->actionLightTheme->setChecked(false);
    m_ui->actionDarkTheme->setChecked(false);
    setSystemColorTheme();
}

void MainWindowBase::on_actionLightTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(false);
    m_ui->actionLightTheme->setChecked(true);
    m_ui->actionDarkTheme->setChecked(false);
    setLightColorTheme();
}

void MainWindowBase::on_actionDarkTheme_triggered(bool)
{
    m_ui->actionSystemTheme->setChecked(false);
    m_ui->actionLightTheme->setChecked(false);
    m_ui->actionDarkTheme->setChecked(true);
    setDarkColorTheme();
}

void MainWindowBase::on_actionAbout_triggered()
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
</ul>
<hr>
<p align='right'><small>© 2026 | Trololobzic | Nizhny Novgorod, Russia</small></p>)");

    QMessageBox::about(this, tr("About"), aboutText);
    return;
}

void MainWindowBase::updateButtonsState()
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

bool MainWindowBase::eventFilter(QObject * obj, QEvent * event)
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

}