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
    void dbQueryStart(int);
    void dbQueryProcess(int);
    void dbQueryFinish();

    void dbError(QString report);

    void dbInitReady(utils::BoolWithDescription result);

    void getOwnersList();
    void ownersListReady(QVector<OwnerView> owners, qint64 recommendedSelection = 0);

    void saveNewOwner(OwnerRegCard owner);
    void saveEditedOwner(OwnerRegCard owner);
    void deleteOwner(quint64 id);
    void getOwnerRegCard(quint64 id);
    void ownerRegCardReady(OwnerRegCard owner);

};

inline DatabaseManagerBase::DatabaseManagerBase(const QString & dbPath)
{
    m_worker = std::make_unique<DatabaseWorker>(dbPath); //m_worker has no parent, so it should be removed manually
    m_thread = new QThread(this);

    QObject::connect(m_worker.get(), &DatabaseWorker::queryStart, this, &DatabaseManagerBase::dbQueryStart);
    QObject::connect(m_worker.get(), &DatabaseWorker::queryProcess, this, &DatabaseManagerBase::dbQueryProcess);
    QObject::connect(m_worker.get(), &DatabaseWorker::queryFinish, this, &DatabaseManagerBase::dbQueryFinish);

    QObject::connect(m_worker.get(), &DatabaseWorker::dbError, this, &DatabaseManagerBase::dbError);

    QObject::connect(m_thread, &QThread::started, m_worker.get(), &DatabaseWorker::onInit);
    QObject::connect(m_worker.get(), &DatabaseWorker::dbInitReady, this, &DatabaseManagerBase::dbInitReady);

    //owners
    {
        QObject::connect(this, &DatabaseManagerBase::getOwnersList, m_worker.get(), &DatabaseWorker::onGetOwnersList);
        QObject::connect(m_worker.get(), &DatabaseWorker::ownersListReady, this, &DatabaseManagerBase::ownersListReady);

        QObject::connect(this, &DatabaseManagerBase::saveNewOwner, m_worker.get(), &DatabaseWorker::onSaveNewOwner);

        QObject::connect(this, &DatabaseManagerBase::saveEditedOwner, m_worker.get(), &DatabaseWorker::onSaveEditedOwner);

        QObject::connect(this, &DatabaseManagerBase::deleteOwner, m_worker.get(), &DatabaseWorker::onDeleteOwner);

        QObject::connect(this, &DatabaseManagerBase::getOwnerRegCard, m_worker.get(), &DatabaseWorker::onGetOwner);
        QObject::connect(m_worker.get(), &DatabaseWorker::ownerRegCardReady, this, &DatabaseManagerBase::ownerRegCardReady);
    }





    //connectRequestResponse(m_worker.get(), &DatabaseManagerBase::getOwnersList, &DatabaseWorker::onGetOwnersList,
    //                                        &DatabaseManagerBase::ownersListReady, &DatabaseWorker::ownersListReady);

    //connectRequestResponse(m_worker.get(), &DatabaseManagerBase::saveNewOwner, &DatabaseWorker::saveNewOwner,
    //                                        &DatabaseManagerBase::onSaveNewOwnerReady, &DatabaseWorker::onSaveNewOwnerReady);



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