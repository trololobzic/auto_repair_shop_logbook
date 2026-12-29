#pragma once

#include <QMainWindow>
#include <QVector>
#include <QPair>

#include "db/sqlite_base.hpp"
#include "db/types.hpp"

#include "db/old_types.hpp"

namespace Ui
{
class DbUpdaterDialog;
}

namespace arsl_db_updater_1_2
{

class DbUpdaterDialog : public QMainWindow
{
    Q_OBJECT

public:
    DbUpdaterDialog(QWidget * parent = nullptr);
    ~DbUpdaterDialog();

private slots:
    void on_toolButtonInput_clicked();
    void on_toolButtonOutput_clicked();
    void on_pushButtonStart_clicked();

private:
    void log(const QString & text);
    void updateDb();
    bool skipOwnerIds(arsl::Id id1, arsl::Id id2);
    bool readOldTypes();
    bool fillNewTypes();
    bool mergeSimilarOwners();
    bool writeNewTypes();
    QString normalizePhone(const QString & input);
    bool compareStringsNormalized(const QString & str1, const QString & str2);
    arsl::Size parseMileage(const QString & text);
    void tryToMergeOwners(arsl::Id to, arsl::Id from);
    void manualMergeOwners(arsl::Id to, arsl::Id from);
    void clearMergedOwners();

    Ui::DbUpdaterDialog * m_ui;

    QVector<old_types::CarData>     m_oldCars;
    QVector<old_types::CarType>     m_oldCarTypes;
    QVector<old_types::Attachment>  m_oldAttachments;
    QVector<old_types::Repair>      m_oldRepairs;

    QVector<arsl::OwnerRegCard>     m_owners;
    QVector<arsl::VehicleRegCard>   m_vehicles;
    QVector<arsl::RepairRegCard>    m_repairs;
    QVector<arsl::VehicleBrand>     m_vehicleBrands;
    arsl::RepairAttachments         m_repairAttachments;

    QVector<QPair<arsl::Id, arsl::Id>>  m_skipOwnerIds;
};

}
