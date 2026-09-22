#pragma once

#include <QObject>
#include <QScopeGuard>

#include "sqlite_base.hpp"
//#include <QtSql>
//#include <boost/scope_exit.hpp>
//#include <utility>
//#include <memory>
//#include <type_traits>


#include "utils/utils.hpp"
#include "db/types.hpp"

namespace arsl
{

class DatabaseWorker : public QObject, public SqliteBase
{
    Q_OBJECT

    using Base = SqliteBase;

public:
    DatabaseWorker(const QString & path) :
        Base(path)
    {}

    ~DatabaseWorker() = default;


private:



    void generateErrorReport();

    //template<Tables table>
    //OwnerAttachments getAttachments(quint64 fkId);

    // template<Tables table>
    // OwnerAttachments getAttachments(quint64 fkId);

    // template<Tables table>
    // void insertAttachment(const AttachmentItem & attachment);

    // template<Tables table>
    // void updateAttachment(const AttachmentItem & attachment);

    // template<Tables table>
    // void deleteRowFromTable(quint64 id);

    template<class T>
    void onViewContentReq(quint64 recommendedSelection = 0);


public slots:
    void onInit();
    void onSaveNewItem(UniversalRegCard regCard);
    //void onGetOwnersList();
    // void onSaveNewOwner(OwnerRegCard owner);
    // void onSaveEditedOwner(OwnerRegCard owner);
    // void onDeleteOwner(quint64 id);
    // void onGetOwner(quint64 id);

signals:
    void progressStarted(int);
    void progressValueChanged(int);
    void progressFinished();

    void initFinished(utils::BoolWithDescription result);
    void viewReadingFinished(ViewContentPtr view, quint64 recommendedSelection = 0);

    void errorOccured(QString report);


    // void dbError(QString report);

    // void ownersListReady(QVector<OwnerView> owners, quint64 recommendedSelection = 0);
    // void ownerRegCardReady(OwnerRegCard owner);

    //void onSaveNewOwnerReady(quint64);
};

}

#include "worker.inl"
