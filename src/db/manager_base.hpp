#pragma once

#include <QObject>
#include "types.hpp"
#include "worker.hpp"

namespace arsl
{

class DatabaseManagerBase: public QObject
{
    Q_OBJECT

private:
    QThread * m_thread = nullptr;
    std::unique_ptr<DatabaseWorker> m_worker;

    template <typename TWorker, typename TManagerRequest, typename TWorkerRequest, typename TManagerResponse, typename TWorkerResponse>
    void connectRequestResponse(TWorker*, TManagerRequest, TWorkerRequest, TManagerResponse, TWorkerResponse);

public:
    DatabaseManagerBase(const QString & dbPath);
    ~DatabaseManagerBase();

signals:
    void progressStarted(int);
    void progressValueChanged(int);
    void progressFinished();

    void errorOccured(QString report);

    void initFinished(utils::BoolWithDescription result);
    void viewReadingFinished(ViewContentPtr view, Id recommendedSelection = 0);
    void savingNewItemRequested(UniversalRegCard regCardPtr);
    void deleteItemRequested(RegCardDeleteReq regCardPtr);
    void editItemRequested(RegCardEditReq regCardPtr);
};

inline DatabaseManagerBase::DatabaseManagerBase(const QString & dbPath)
{
    m_worker = std::make_unique<DatabaseWorker>(dbPath); //m_worker has no parent, so it should be removed manually
    m_thread = new QThread(this);

    QObject::connect(m_worker.get(), &DatabaseWorker::progressStarted, this, &DatabaseManagerBase::progressStarted);
    QObject::connect(m_worker.get(), &DatabaseWorker::progressValueChanged, this, &DatabaseManagerBase::progressValueChanged);
    QObject::connect(m_worker.get(), &DatabaseWorker::progressFinished, this, &DatabaseManagerBase::progressFinished);

    QObject::connect(m_worker.get(), &DatabaseWorker::errorOccured, this, &DatabaseManagerBase::errorOccured);

    QObject::connect(m_thread, &QThread::started, m_worker.get(), &DatabaseWorker::onInit);
    QObject::connect(m_worker.get(), &DatabaseWorker::initFinished, this, &DatabaseManagerBase::initFinished);

    QObject::connect(m_worker.get(), &DatabaseWorker::viewReadingFinished, this, &DatabaseManagerBase::viewReadingFinished);

    QObject::connect(this, &DatabaseManagerBase::savingNewItemRequested, m_worker.get(), &DatabaseWorker::onSaveNewItem);
    QObject::connect(this, &DatabaseManagerBase::deleteItemRequested, m_worker.get(), &DatabaseWorker::onDeleteItem);
    QObject::connect(this, &DatabaseManagerBase::editItemRequested, m_worker.get(), &DatabaseWorker::onEditItem);

    //owners
    // {
    //     QObject::connect(this, &DatabaseManagerBase::getOwnersList, m_worker.get(), &DatabaseWorker::onGetOwnersList);
    //     QObject::connect(m_worker.get(), &DatabaseWorker::ownersListReady, this, &DatabaseManagerBase::ownersListReady);

    //     QObject::connect(this, &DatabaseManagerBase::saveNewOwner, m_worker.get(), &DatabaseWorker::onSaveNewOwner);

    //     QObject::connect(this, &DatabaseManagerBase::saveEditedOwner, m_worker.get(), &DatabaseWorker::onSaveEditedOwner);

    //     QObject::connect(this, &DatabaseManagerBase::deleteOwner, m_worker.get(), &DatabaseWorker::onDeleteOwner);

    //     QObject::connect(this, &DatabaseManagerBase::getOwnerRegCard, m_worker.get(), &DatabaseWorker::onGetOwner);
    //     QObject::connect(m_worker.get(), &DatabaseWorker::ownerRegCardReady, this, &DatabaseManagerBase::ownerRegCardReady);
    // }



    m_worker->moveToThread(m_thread);
    m_thread->start();

    //QTimer::singleShot(0, [=]{ m_thread->start(); });

}

inline DatabaseManagerBase::~DatabaseManagerBase()
{
    //QMetaObject::invokeMethod(m_worker, "deleteLater", Qt::QueuedConnection);
    m_thread->quit();
    m_thread->wait();
}

template <typename TWorker, typename TManagerRequest, typename TWorkerRequest, typename TManagerResponse, typename TWorkerResponse>
inline void DatabaseManagerBase::connectRequestResponse(TWorker* worker, TManagerRequest mRequest, TWorkerRequest wRequest,
                                                                         TManagerResponse mResponse, TWorkerResponse wResponse)
{
    QObject::connect(this, mRequest, worker, wRequest);
    QObject::connect(worker, wResponse, this, mResponse);
}

}