#include <QFileDialog>
#include <QDateTime>

#include "release_notes/release_notes.hpp"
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

void MainWindowBase::on_actionReleaseNotes_triggered()
{
    QFile file(":/release_notes/release_notes.html");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QString content = QString::fromUtf8(file.readAll());

        ReleaseNotesDialog dialog(content, this);
        dialog.exec();
        file.close();
    }
}

void MainWindowBase::on_actionAbout_triggered()
{
    QFile file(":/about/about.html");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QString content = QString::fromUtf8(file.readAll());
        QMessageBox::about(this, tr("About"), content);
        file.close();
    }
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