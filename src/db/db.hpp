#pragma once

#include <QObject>
#include <QScopeGuard>
#include <QtSql>
//#include <boost/scope_exit.hpp>
//#include <utility>
//#include <memory>
//#include <type_traits>

#include "utils/utils.hpp"
#include "db/types.hpp"

namespace arsl
{

class DatabaseWorker : public QObject
{
    Q_OBJECT

    constexpr static inline quint32 m_currentVersion = 2;

    QSqlDatabase m_db = QSqlDatabase::addDatabase("QSQLITE");
    QSqlQuery m_query = QSqlQuery(m_db);
    QString m_path;

    utils::BoolWithDescription checkDbVersion();
    utils::BoolWithDescription fillVehiclesTypes();

public:
    DatabaseWorker(const QString & path);
    ~DatabaseWorker();
    void close();

    enum class Tables
    {
        owners,
        owners_attachments,
        vehicles,
        vehicles_attachments,
        repairs,
        repairs_attachments,
        vehicles_types,

        total
    };
    Q_ENUM(Tables)

    enum class Views
    {
        owners_view,
        vehicles_view,
        repairs_view,

        total
    };
    Q_ENUM(Views)

private:

    template<typename T>
    constexpr static auto getViewType()
    {
        if constexpr(std::is_same_v<T, OwnerView>)          { return Views::owners_view; }
        else if constexpr(std::is_same_v<T, VehicleView>)   { return Views::vehicles_view; }
        else if constexpr(std::is_same_v<T, RepairView>)    { return Views::repairs_view; }
        else                                                { utils::compileError(); }
    }

    void generateErrorReport();

    template<typename T>
    auto getViewContent();

    template<Tables table>
    Attachments getAttachments(quint64 fkId);

    template<Tables table>
    void insertAttachment(const AttachmentItem & attachment);

    template<Tables table>
    void updateAttachment(const AttachmentItem & attachment);

    template<Tables table>
    void deleteRowFromTable(quint64 id);



public slots:
    void onInit();
    void onGetOwnersList();
    void onSaveNewOwner(OwnerRegCard owner);
    void onSaveEditedOwner(OwnerRegCard owner);
    void onDeleteOwner(quint64 id);
    void onGetOwner(quint64 id);

signals:
    void queryStart(int);
    void queryProcess(int);
    void queryFinish();

    void dbInitReady(utils::BoolWithDescription result);
    void dbError(QString report);

    void ownersListReady(QVector<OwnerView> owners, quint64 recommendedSelection = 0);
    void ownerRegCardReady(OwnerRegCard owner);

    //void onSaveNewOwnerReady(quint64);
};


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

}

#include "db.inl"
