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

    template<class T>
    void onViewContentReq(Id recommendedSelection = 0);

    template<class T>
    void onRegCardUpdated(const T & regCard);

public slots:
    void onInit();
    void onSaveNewItem(RegCardWrapperPtr regCardWrapper);
    void onSaveEditedItem(RegCardWrapperPtr regCardWrapper);
    void onEditItem(RegCardEditReq editReq);
    void onDeleteItem(RegCardDeleteReq deleteReq);

signals:
    void progressStarted(int);
    void progressValueChanged(int);
    void progressFinished();

    void initFinished(utils::BoolWithDescription result);

    void viewReadingFinished(ViewContentPtr view, Id recommendedSelection = 0);
    void regCardReadingFinished(RegCardWrapperPtr regCardWrapper);

    void errorOccured(QString report);
};

}

#include "worker.inl"
