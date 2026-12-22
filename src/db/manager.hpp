#pragma once

#include <QObject>
#include "types.hpp"


namespace arsl
{

class DatabaseManagerImpl : public QObject
{
    Q_OBJECT

public:
    DatabaseManagerImpl(QObject * parent = nullptr) :
        QObject(parent)
    {}

    virtual ~DatabaseManagerImpl() = default;

    template<typename TWorker>
    void connectSignals(TWorker * worker)
    {
        connect(worker, &TWorker::errorOccured,             this, &DatabaseManagerImpl::errorOccured);
        connect(worker, &TWorker::progressStarted,          this, &DatabaseManagerImpl::progressStarted);
        connect(worker, &TWorker::progressValueChanged,     this, &DatabaseManagerImpl::progressValueChanged);
        connect(worker, &TWorker::progressFinished,         this, &DatabaseManagerImpl::progressFinished);
        connect(worker, &TWorker::viewReadingFinished,      this, &DatabaseManagerImpl::viewReadingFinished);
        connect(worker, &TWorker::regCardReadingFinished,   this, &DatabaseManagerImpl::regCardReadingFinished);
        connect(worker, &TWorker::initFinished,             this, &DatabaseManagerImpl::initFinished);
        connect(worker, &TWorker::infoReady,                this, &DatabaseManagerImpl::infoReady);

        connect(this, &DatabaseManagerImpl::savingNewItemRequested,     worker, &TWorker::onSaveNewItem);
        connect(this, &DatabaseManagerImpl::savingEditedItemRequested,  worker, &TWorker::onSaveEditedItem);
        connect(this, &DatabaseManagerImpl::deleteItemRequested,        worker, &TWorker::onDeleteItem);
        connect(this, &DatabaseManagerImpl::editItemRequested,          worker, &TWorker::onEditItem);
        connect(this, &DatabaseManagerImpl::backupRequested,            worker, &TWorker::onBackupRequested);
        connect(this, &DatabaseManagerImpl::restoreRequested,           worker, &TWorker::onRestoreRequested);
        connect(this, &DatabaseManagerImpl::getInfo,                    worker, &TWorker::onInfoRequested);
    }

signals:
    void progressStarted(int);
    void progressValueChanged(int);
    void progressFinished();
    void infoReady(DatabaseInfo info);

    void errorOccured(QString report);

    void initFinished(utils::BoolWithDescription result);
    void viewReadingFinished(ViewContentPtr view, Id recommendedSelection = 0);
    void regCardReadingFinished(RegCardWrapperPtr regCardPtr);
    void savingNewItemRequested(RegCardWrapperPtr regCardPtr);
    void savingEditedItemRequested(RegCardWrapperPtr regCardPtr);
    void deleteItemRequested(RegCardDeleteReq regCardPtr);
    void editItemRequested(RegCardEditReq regCardPtr);

    void backupRequested(QString path);
    void restoreRequested(QString path);
    void getInfo();
};

}