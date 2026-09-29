#pragma once

#include <QObject>
#include "types.hpp"
#include "worker.hpp"

namespace arsl
{

class DatabaseManager: public QObject
{
    Q_OBJECT

private:
    QThread * m_thread = nullptr;
    std::unique_ptr<DatabaseWorker> m_worker;

    template <typename TWorker, typename TManagerRequest, typename TWorkerRequest, typename TManagerResponse, typename TWorkerResponse>
    void connectRequestResponse(TWorker*, TManagerRequest, TWorkerRequest, TManagerResponse, TWorkerResponse);

public:
    DatabaseManager(const QString & dbPath);
    ~DatabaseManager();

signals:
    void progressStarted(int);
    void progressValueChanged(int);
    void progressFinished();

    void errorOccured(QString report);

    void initFinished(utils::BoolWithDescription result);
    void viewReadingFinished(ViewContentPtr view, Id recommendedSelection = 0);
    void regCardReadingFinished(RegCardWrapperPtr regCardPtr);
    void savingNewItemRequested(RegCardWrapperPtr regCardPtr);
    void savingEditedItemRequested(RegCardWrapperPtr regCardPtr);
    void deleteItemRequested(RegCardDeleteReq regCardPtr);
    void editItemRequested(RegCardEditReq regCardPtr);
};

inline DatabaseManager::DatabaseManager(const QString & dbPath)
{
    m_worker = std::make_unique<DatabaseWorker>(dbPath); //m_worker has no parent, so it should be removed manually
    m_thread = new QThread(this);

    QObject::connect(m_worker.get(), &DatabaseWorker::progressStarted, this, &DatabaseManager::progressStarted);
    QObject::connect(m_worker.get(), &DatabaseWorker::progressValueChanged, this, &DatabaseManager::progressValueChanged);
    QObject::connect(m_worker.get(), &DatabaseWorker::progressFinished, this, &DatabaseManager::progressFinished);

    QObject::connect(m_worker.get(), &DatabaseWorker::errorOccured, this, &DatabaseManager::errorOccured);

    QObject::connect(m_thread, &QThread::started, m_worker.get(), &DatabaseWorker::onInit);
    QObject::connect(m_worker.get(), &DatabaseWorker::initFinished, this, &DatabaseManager::initFinished);

    QObject::connect(m_worker.get(), &DatabaseWorker::viewReadingFinished, this, &DatabaseManager::viewReadingFinished);
    QObject::connect(m_worker.get(), &DatabaseWorker::regCardReadingFinished, this, &DatabaseManager::regCardReadingFinished);

    QObject::connect(this, &DatabaseManager::savingNewItemRequested, m_worker.get(), &DatabaseWorker::onSaveNewItem);
    QObject::connect(this, &DatabaseManager::savingEditedItemRequested, m_worker.get(), &DatabaseWorker::onSaveEditedItem);
    QObject::connect(this, &DatabaseManager::deleteItemRequested, m_worker.get(), &DatabaseWorker::onDeleteItem);
    QObject::connect(this, &DatabaseManager::editItemRequested, m_worker.get(), &DatabaseWorker::onEditItem);

    //owners
    // {
    //     QObject::connect(this, &DatabaseManager::getOwnersList, m_worker.get(), &DatabaseWorker::onGetOwnersList);
    //     QObject::connect(m_worker.get(), &DatabaseWorker::ownersListReady, this, &DatabaseManager::ownersListReady);

    //     QObject::connect(this, &DatabaseManager::saveNewOwner, m_worker.get(), &DatabaseWorker::onSaveNewOwner);

    //     QObject::connect(this, &DatabaseManager::saveEditedOwner, m_worker.get(), &DatabaseWorker::onSaveEditedOwner);

    //     QObject::connect(this, &DatabaseManager::deleteOwner, m_worker.get(), &DatabaseWorker::onDeleteOwner);

    //     QObject::connect(this, &DatabaseManager::getOwnerRegCard, m_worker.get(), &DatabaseWorker::onGetOwner);
    //     QObject::connect(m_worker.get(), &DatabaseWorker::ownerRegCardReady, this, &DatabaseManager::ownerRegCardReady);
    // }



    m_worker->moveToThread(m_thread);
    m_thread->start();

    //QTimer::singleShot(0, [=]{ m_thread->start(); });

}

inline DatabaseManager::~DatabaseManager()
{
    //QMetaObject::invokeMethod(m_worker, "deleteLater", Qt::QueuedConnection);
    m_thread->quit();
    m_thread->wait();
}

template <typename TWorker, typename TManagerRequest, typename TWorkerRequest, typename TManagerResponse, typename TWorkerResponse>
inline void DatabaseManager::connectRequestResponse(TWorker* worker, TManagerRequest mRequest, TWorkerRequest wRequest,
                                                                         TManagerResponse mResponse, TWorkerResponse wResponse)
{
    QObject::connect(this, mRequest, worker, wRequest);
    QObject::connect(worker, wResponse, this, mResponse);
}

}