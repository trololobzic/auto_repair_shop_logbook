#pragma once

#include "worker.hpp"

namespace arsl
{

inline void DatabaseWorker::onInit()
{
    auto res = this->init([this](auto totalSteps){ emit this->queryStart(totalSteps); },
                          [this](auto step){ emit this->queryProcess(++step); });

    emit this->queryFinish();
    emit this->dbInitReady(res);


    onGetOwnersList();
}
/*
inline utils::BoolWithDescription DatabaseWorker::checkDbVersion()
{
    quint32 version{};

    {
        QFile dbFile(m_path);
        if (!dbFile.exists() || !dbFile.size())
        {
            //if database file is not exists or empty, it will be create automatically later
            return utils::BoolWithDescription(true);
        }
    }

    if (!m_query.exec("PRAGMA user_version;"))
    {
        return utils::BoolWithDescription(false, m_query.lastError().text());
    }

    if (m_query.first())
    {
        version = m_query.value(m_query.record().indexOf("user_version")).toUInt();
    }

    if (version < m_currentVersion)
    {
        return utils::BoolWithDescription(false, tr("Database version is less then expected. Please, update your database"));
    }

    if (version > m_currentVersion)
    {
        return utils::BoolWithDescription(false, tr("Database version is greater then expected. Please, update your application"));
    }

    return utils::BoolWithDescription(true);
}
*/

/*
inline utils::BoolWithDescription DatabaseWorker::fillVehiclesTypes()
{
    const static QStringList defaultVehicleTypes =
    {
        "AC", "Acura", "Adler", "Alfa Romeo", "Alpina", "Alpine", "AMC", "Ariel", "Aro", "Asia", "Aston Martin", "Audi", "Austin", "Austin Healey",
        "Aurus", "Beijing", "Bentley", "BMW", "Borgward", "Brilliance", "Bristol", "Bugatti", "Buick", "BYD", "Cadillac", "Callaway", "Carbodies",
        "Caterham", "Changan", "ChangFeng", "Changhe", "Chery", "Chevrolet", "Chrysler", "Citroen", "Cizeta", "Coggiola", "Dacia", "Dadi", "Daewoo",
        "Daihatsu", "Daimler", "Dallas", "Datsun", "DeLorean", "De Tomaso", "Dodge", "DongFeng", "DS", "Derways", "Eagle", "Efini", "Excalibur",
        "FAW", "Ferrari", "Fiat", "Fisker", "Ford", "Foton", "FSO", "Fuqi", "Geely", "Genesis", "Geo", "GMC", "Great Wall", "Groz", "Hafei", "Haima",
        "Haval", "Hawtai", "Hindustan", "Holden", "Honda", "HuangHai", "Hummer", "Hurtan", "Hyundai", "Infiniti", "Innocenti", "Invicta", "Iran Khodro",
        "Isdera", "Isuzu", "JAC", "Jaguar", "Jeep", "Jiangnan", "Jinbei", "JMC", "Kia", "Koenigsegg", "Lamborghini", "Lancia", "Land Rover", "Landwind",
        "Lexus", "Lifan", "Lincoln", "Lotus", "LTI", "Luxgen", "Mahindra", "Marcos", "Marlin", "Maruti", "Maserati", "Maybach", "Mazda", "McLaren",
        "Mega", "Mercedes-Benz", "Mercury", "Metrocab", "MG", "Minelli", "Mini", "Mitsubishi", "Mitsuoka", "Monte Carlo", "Morgan", "Marussia", "Nissan",
        "Noble", "Nysa", "Oldsmobile", "Opel", "Osca", "Packard", "Pagani", "Panoz", "Paykan", "Perodua", "Peugeot", "Plymouth", "Pontiac", "Porsche",
        "Premier", "Proton", "Puma", "Qoros", "Qvale", "RAM", "Ravon", "Reliant", "Renaissance Cars", "Renault", "Rimac", "Rolls-Royce", "Ronart",
        "Rover", "Saab", "Saleen", "Samsung", "Santana", "Saturn", "Scion", "SEAT", "Shifeng", "ShuangHuan", "Skoda", "SMA", "Smart", "Soueast",
        "Spectre", "Spyker", "SsangYong", "Subaru", "Suzuki", "Talbot", "Tata", "Tatra", "Tesla", "Tianma", "Tianye", "Tofas", "Toyota", "Trabant",
        "Trumpchi", "TVR", "Vauxhall", "Vector", "Venturi", "Volkswagen", "Volvo", "Vortex", "Wartburg", "Westfield", "Wiesmann", "Willys", "Wuling",
        "Xin Kai", "Zastava", "Zibar", "Zotye", "ZX", "ВАЗ (Lada)", "ГАЗ", "Донинвест", "ЗАЗ", "ЗИЛ", "ИЖ", "КамАЗ", "ЛуАЗ", "Москвич", "СМЗ", "ТагАЗ",	"УАЗ"
    };

    for (const auto & type : defaultVehicleTypes)
    {
        if (!m_query.exec(QString(R"(INSERT INTO %1(name, preset) VALUES ("%2", 1);)")
                .arg(QVariant::fromValue(Tables::vehicles_types).toString(), type)))
        {
            return utils::BoolWithDescription(false, m_query.lastError().text());
        }
    }
    return utils::BoolWithDescription(true);
}
*/
inline void DatabaseWorker::generateErrorReport()
{
    //TODO
    qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();

    QString report;

    emit dbError(std::move(report));
}



template<DatabaseWorker::Tables table>
OwnerAttachments DatabaseWorker::getAttachments(quint64 fkId)
{
    OwnerAttachments attachments;
    auto queryString = QString("SELECT * FROM %1 WHERE fk_id=:fk_id;").arg(QVariant::fromValue(table).toString());
    m_query.prepare(queryString);
    m_query.bindValue(":fk_id", fkId);

    if (!m_query.exec())
    {
        qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
        //TODO: emit error signal
        return attachments;
    }
    while (m_query.next())
    {
        OwnersAttachmentItem attachmentItem;
        attachmentItem.id = m_query.value(m_query.record().indexOf("id")).toUInt();
        attachmentItem.fkId = m_query.value(m_query.record().indexOf("fk_id")).toUInt();
        attachmentItem.fileName = m_query.value(m_query.record().indexOf("file_name")).toString();
        attachmentItem.description = m_query.value(m_query.record().indexOf("description")).toString();
        attachmentItem.data = m_query.value(m_query.record().indexOf("data")).toByteArray();
        attachments.push_back(std::move(attachmentItem));
    }
    return attachments;
}

template<DatabaseWorker::Tables table>
void DatabaseWorker::insertAttachment(const AttachmentItem & attachment)
{
    auto queryString = QString("INSERT INTO %1 (id, fk_id, file_name, description, data) VALUES (null, :fk_id, :file_name, :description, :data);")
        .arg(QVariant::fromValue(table).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":fk_id", attachment.fkId);
    m_query.bindValue(":file_name", attachment.fileName);
    m_query.bindValue(":description", attachment.description);
    m_query.bindValue(":data", attachment.data);

    if (!m_query.exec())
    {
        generateErrorReport();
    }
}

template<DatabaseWorker::Tables table>
void DatabaseWorker::updateAttachment(const AttachmentItem & attachment)
{
    auto queryString = QString("UPDATE %1 SET fk_id=:fk_id, file_name=:file_name, description=:description, data=:data WHERE id=:id;")
        .arg(QVariant::fromValue(Tables::owners_attachments).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":id", attachment.id);
    m_query.bindValue(":fk_id", attachment.fkId);
    m_query.bindValue(":file_name", attachment.fileName);
    m_query.bindValue(":description", attachment.description);
    m_query.bindValue(":data", attachment.data);

    if (!m_query.exec())
    {
        generateErrorReport();
    }
}

template<DatabaseWorker::Tables table>
void DatabaseWorker::deleteRowFromTable(quint64 id)
{
    auto queryString = QString("DELETE FROM %1 WHERE id=:id;")
        .arg(QVariant::fromValue(table).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":id", id);
    if (!m_query.exec())
    {
        generateErrorReport();
    }
}

inline void DatabaseWorker::onGetOwnersList()
{
    emit this->ownersListReady(getViewContent<OwnerView>());
}

inline void DatabaseWorker::onSaveNewOwner(arsl::OwnerRegCard owner)
{
    auto step = 0;
    emit this->queryStart(2 + owner.attachments.size());
    auto scopeGuard = qScopeGuard([this]{ emit this->queryFinish(); });

    {
        auto queryString = QString(
            R"(INSERT INTO %1(
                id,
                name,
                phone,
                address,
                description,
                dts_create,
                dts_update
            )
            VALUES
            (
                null,
                :name,
                :phone,
                :address,
                :description,
                datetime('now', 'localtime'),
                datetime('now', 'localtime')
            ); )")
            .arg(QVariant::fromValue(Tables::owners).toString());

        m_query.prepare(queryString);
        m_query.bindValue(":name", owner.name);
        m_query.bindValue(":phone", owner.phone);
        m_query.bindValue(":address", owner.address);
        m_query.bindValue(":description", owner.description);

        if (!m_query.exec())
        {
            generateErrorReport();
        }
        emit queryProcess(++step);
    }

    {
        if (!m_query.exec(QString(R"(select last_insert_rowid();)")))
        {
            generateErrorReport();
        }
        while (m_query.next())
        {
            owner.id = m_query.value(m_query.record().indexOf("last_insert_rowid()")).toUInt() ;
        }
        emit queryProcess(++step);
    }

    {
        for (auto & attachment : owner.attachments)
        {
            attachment.fkId = owner.id;
            insertAttachment<Tables::owners_attachments>(attachment);
            emit queryProcess(++step);
        }
    }

    emit this->ownersListReady(getViewContent<OwnerView>(), owner.id);
}

inline void DatabaseWorker::onSaveEditedOwner(arsl::OwnerRegCard owner)
{
    auto step = 0;
    emit this->queryStart(5);
    auto scopeGuard = qScopeGuard([this]{ emit this->queryFinish(); });

    {
        auto queryString = QString(
            R"(
                UPDATE %1 SET
                    name=:name,
                    phone=:phone,
                    address=:address,
                    description=:description,
                    dts_update=datetime('now', 'localtime')
                WHERE id=:id; )")
            .arg(QVariant::fromValue(Tables::owners).toString());

        m_query.prepare(queryString);
        m_query.bindValue(":id", owner.id);
        m_query.bindValue(":name", owner.name);
        m_query.bindValue(":phone", owner.phone);
        m_query.bindValue(":address", owner.address);
        m_query.bindValue(":description", owner.description);

        if (!m_query.exec())
        {
            generateErrorReport();
        }
        emit queryProcess(++step);
    }

    {
        auto oldAttachments = getAttachments<Tables::owners_attachments>(owner.id);
        emit queryProcess(++step);

        utils::ContainerComparator comparator(oldAttachments,
            owner.attachments,
            [](const auto & a) { return a.id; },
            [](const auto & a1, const auto & a2) { return utils::compareExceptId(a1, a2); });

        for (auto & attachment : comparator.toInsert())
        {
            attachment.fkId = owner.id;
            insertAttachment<Tables::owners_attachments>(attachment);
        }
        emit queryProcess(++step);

        for (auto & attachment : comparator.toUpdate())
        {
            attachment.fkId = owner.id;
            updateAttachment<Tables::owners_attachments>(attachment);
        }
        emit queryProcess(++step);

        for (const auto & id : comparator.toDeleteIds())
        {
            deleteRowFromTable<Tables::owners_attachments>(id);
        }
        emit queryProcess(++step);
    }

    emit this->ownersListReady(getViewContent<OwnerView>(), owner.id);
}

inline void DatabaseWorker::onGetOwner(quint64 id)
{
    auto step = 0;
    emit this->queryStart(2);
    auto scopeGuard = qScopeGuard([this]{ emit this->queryFinish(); });

    OwnerRegCard ownerRegCard;

    auto queryString = QString("SELECT * FROM %1 WHERE id=:id;").arg(QVariant::fromValue(Tables::owners).toString());
    m_query.prepare(queryString);
    m_query.bindValue(":id", id);

    if (!m_query.exec())
    {
        generateErrorReport();
        return;
    }
    while (m_query.next())
    {
        ownerRegCard.id = id;
        ownerRegCard.name = m_query.value(m_query.record().indexOf("name")).toString();
        ownerRegCard.phone = m_query.value(m_query.record().indexOf("phone")).toString();
        ownerRegCard.address = m_query.value(m_query.record().indexOf("address")).toString();
        ownerRegCard.description = m_query.value(m_query.record().indexOf("description")).toString();
        ownerRegCard.dtsCreated = m_query.value(m_query.record().indexOf("dts_create")).toString();
        ownerRegCard.dtsUpdated = m_query.value(m_query.record().indexOf("dts_update")).toString();
    }
    emit queryProcess(++step);

    ownerRegCard.attachments = getAttachments<Tables::owners_attachments>(id);
    emit queryProcess(++step);
    emit ownerRegCardReady(std::move(ownerRegCard));
}

inline void DatabaseWorker::onDeleteOwner(quint64 id)
{
    auto step = 0;
    emit this->queryStart(1);
    auto scopeGuard = qScopeGuard([this]{ emit this->queryFinish(); });

    deleteRowFromTable<Tables::owners>(id);
    emit queryProcess(++step);

    emit this->ownersListReady(getViewContent<OwnerView>());
}



}