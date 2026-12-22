#pragma once

#include <QObject>


#include "sqlite_base.hpp"
#include "common/utils.hpp"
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
    template<class T>
    void onViewContentReq(Id recommendedSelection = 0);

    template<class TRegCard>
    void onRegCardUpdated(const TRegCard & regCard);

public slots:
    void onStart();
    void onSaveNewItem(RegCardWrapperPtr regCardWrapper);
    void onSaveEditedItem(RegCardWrapperPtr regCardWrapper);
    void onEditItem(RegCardEditReq editReq);
    void onDeleteItem(RegCardDeleteReq deleteReq);

    void onBackupRequested(QString path);
    void onRestoreRequested(QString path);
    void onInfoRequested();

signals:
    void progressStarted(int);
    void progressValueChanged(int);
    void progressFinished();

    void initFinished(utils::BoolWithDescription result);
    void infoReady(DatabaseInfo info);

    void viewReadingFinished(ViewContentPtr view, Id recommendedSelection = 0);
    void regCardReadingFinished(RegCardWrapperPtr regCardWrapper);

    void errorOccured(QString report);
};

template<class T>
inline void DatabaseWorker::onViewContentReq(Id recommendedSelection)
{
    QVector<T> viewContent;
    if (auto res = getViewContent(viewContent); !res)
    {
        emit this->errorOccured(std::move(res.description()));
    }
    emit viewReadingFinished(std::make_shared<const ViewContent>(std::move(viewContent)), recommendedSelection);
}

template<class TRegCard>
void DatabaseWorker::onRegCardUpdated(const TRegCard & regCard)
{
    // redraw only the modified table and its parent tables
    if constexpr (std::is_same_v<TRegCard, VehicleBrand>)
    {
        onViewContentReq<VehicleView>();
        onViewContentReq<RepairView>();
        onViewContentReq<VehicleBrand>(regCard.id);
    }
    else if constexpr (std::is_same_v<TRegCard, OwnerRegCard>)
    {
        onViewContentReq<OwnerView>(regCard.id);
        onViewContentReq<VehicleView>();
        onViewContentReq<RepairView>();
    }
    else if constexpr (std::is_same_v<TRegCard, VehicleRegCard>)
    {
        onViewContentReq<OwnerView>();
        onViewContentReq<VehicleView>(regCard.id);
        onViewContentReq<RepairView>();
    }
    else if constexpr (std::is_same_v<TRegCard, RepairRegCard>)
    {
        onViewContentReq<OwnerView>();
        onViewContentReq<VehicleView>();
        onViewContentReq<RepairView>(regCard.id);
    }
}

}
