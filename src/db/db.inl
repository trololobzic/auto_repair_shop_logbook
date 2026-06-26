#pragma once

#include "db.hpp"

namespace arsl
{

inline DatabaseWorker::DatabaseWorker(const QString & path) :
    m_path(path)
{
}

inline DatabaseWorker::~DatabaseWorker()
{
    close();
}

inline void DatabaseWorker::close()
{
    if (m_db.isOpen())
    {
        m_query.exec("PRAGMA incremental_vacuum;");
        m_db.close();
    }
}

inline void DatabaseWorker::onInit()
{
    auto step = 0;
    emit this->queryStart(2); //TODO
    auto scopeGuard = qScopeGuard([this]{ emit this->queryFinish(); });

    this->close();
    m_db.setDatabaseName(m_path);
    if (!m_db.open())
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_db.lastError().text()));
        return;
    }

    if (auto res = checkDbVersion(); !res)
    {
        emit dbInitReady(std::move(res));
        return;
    }

    bool needToFillVehiclesTypes = true;
    if (m_db.tables().contains(QVariant::fromValue(Tables::vehicles_types).toString()))
    {
        if (!m_query.exec(QString("SELECT COUNT(*) from %1;").arg(QVariant::fromValue(Tables::vehicles_types).toString())))
        {
            emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
            return;
        }
        if (m_query.first())
        {
            needToFillVehiclesTypes = !m_query.value(0).toUInt();
        }
    }

    emit queryProcess(++step);
    if (!m_query.exec(QString("PRAGMA user_version = %1;").arg(m_currentVersion)))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec("PRAGMA auto_vacuum = INCREMENTAL;"))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec("PRAGMA foreign_keys = ON;"))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec(QString(R"(
        CREATE TABLE IF NOT EXISTS %1(
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            phone TEXT,
            address TEXT,
            description TEXT,
            dts_create TEXT,
            dts_update TEXT);
        )").arg(QVariant::fromValue(Tables::owners).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec(QString(R"(
        CREATE TABLE IF NOT EXISTS %1(
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            preset INTEGER NOT NULL DEFAULT 0,
            CONSTRAINT %1_chk CHECK(preset = 0 OR preset = 1)
            );
        )").arg(QVariant::fromValue(Tables::vehicles_types).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec(QString(R"(
        CREATE TABLE IF NOT EXISTS %1(
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            vehicle_type_id INTEGER,
            model TEXT,
            color TEXT,
            license_plate TEXT,
            vin TEXT,
            owner_id INTEGER NOT NULL,
            description TEXT,
            dts_create TEXT,
            dts_update TEXT,
            CONSTRAINT %1_ofk FOREIGN KEY(owner_id) REFERENCES %2(id) ON DELETE CASCADE,
            CONSTRAINT %1_tfk FOREIGN KEY(vehicle_type_id) REFERENCES %3(id) ON DELETE SET NULL);
        )").arg(QVariant::fromValue(Tables::vehicles).toString(),
                QVariant::fromValue(Tables::owners).toString(),
                QVariant::fromValue(Tables::vehicles_types).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    if (!m_query.exec(QString(R"(
        CREATE TABLE IF NOT EXISTS %1(
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            vehicle_id INTEGER NOT NULL,
            mileage INTEGER,
            description TEXT,
            CONSTRAINT %1_fk FOREIGN KEY(vehicle_id) REFERENCES %2(id) ON DELETE CASCADE);
        )").arg(QVariant::fromValue(Tables::repairs).toString(),
                QVariant::fromValue(Tables::vehicles).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    const auto sqlTemplCreateAttachments = QString(R"(
        CREATE TABLE IF NOT EXISTS %1(
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            fk_id INTEGER NOT NULL,
            file_name TEXT,
            description TEXT,
            data BLOB,
            CONSTRAINT %1_fk FOREIGN KEY(fk_id) REFERENCES %2(id) ON DELETE CASCADE);
        )"
    );

    emit queryProcess(++step);
    if (!m_query.exec(sqlTemplCreateAttachments.arg(QVariant::fromValue(Tables::owners_attachments).toString(),
                                                    QVariant::fromValue(Tables::owners).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec(sqlTemplCreateAttachments.arg(QVariant::fromValue(Tables::vehicles_attachments).toString(),
                                                    QVariant::fromValue(Tables::vehicles).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (!m_query.exec(sqlTemplCreateAttachments.arg(QVariant::fromValue(Tables::repairs_attachments).toString(),
                                                    QVariant::fromValue(Tables::repairs).toString())))
    {
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    static_assert(utils::getStructFiledsCount<OwnerView>() == 9, "Unexpected struct 'OwnerView' size");
    if (!m_query.exec(QString(R"(
        CREATE VIEW IF NOT EXISTS %1 AS
        SELECT
            o.id AS %2,
            o.name AS %3,
            o.phone AS %4,
            o.address AS %5,
            COALESCE(COUNT(DISTINCT oa.id), 0) AS %6,
            COALESCE(COUNT(DISTINCT v.id), 0) AS %7,
            COALESCE(COUNT(DISTINCT r.id), 0) AS %8,
            o.dts_create AS %9,
            o.dts_update AS %10
        FROM
            %11 AS o
        LEFT JOIN
            %12 AS oa ON o.id = oa.fk_id
        LEFT JOIN
            %13 AS v ON o.id = v.owner_id
        LEFT JOIN
            %14 AS r ON v.id = r.vehicle_id
        GROUP BY
            o.id, o.name, o.phone, o.address, o.dts_create, o.dts_update;
    )").arg(QVariant::fromValue(Views::owners_view).toString())
        .arg(utils::getStructFieldName<arsl::OwnerView, 0>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 1>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 2>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 3>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 4>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 5>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 6>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 7>())
        .arg(utils::getStructFieldName<arsl::OwnerView, 8>())
        .arg(QVariant::fromValue(Tables::owners).toString())
        .arg(QVariant::fromValue(Tables::owners_attachments).toString())
        .arg(QVariant::fromValue(Tables::vehicles).toString())
        .arg(QVariant::fromValue(Tables::repairs).toString())
    ))
    {
        qDebug() << m_query.lastError().text();
        emit dbInitReady(utils::BoolWithDescription(false, m_query.lastError().text()));
        return;
    }

    emit queryProcess(++step);
    if (needToFillVehiclesTypes)
    {
        if ( auto res = fillVehiclesTypes(); !res)
        {
            emit dbInitReady(res);
            return;
        }
    }

    onGetOwnersList();
}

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

template<typename T>
inline auto DatabaseWorker::getViewContent()
{
    constexpr Views view = getViewType<T>();
    QVector<T> content;
    if (m_query.exec(QString("SELECT * from %1;").arg(QVariant::fromValue(view).toString())))
    {
        while(m_query.next())
        {
            T item;
            boost::hana::for_each(boost::hana::accessors<decltype(item)>(),
                                    [&](auto acessor){
                                        constexpr auto fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
                                        const auto queryResponse = m_query.value(m_query.record().indexOf(fieldName));
                                        auto & fieldRef = boost::hana::second(acessor)(item);
                                        fieldRef =  queryResponse.template value<std::decay_t<decltype(fieldRef)>>();
                                    });

            content.push_back(std::move(item));
        }
    }
    else
    {
        qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
    }
    return content;
}

template<DatabaseWorker::Tables table>
Attachments DatabaseWorker::getAttachments(quint64 fkId)
{
    Attachments attachments;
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
        AttachmentItem attachmentItem;
        attachmentItem.id = m_query.value(m_query.record().indexOf("id")).toUInt();
        attachmentItem.fkId = m_query.value(m_query.record().indexOf("fk_id")).toUInt();
        attachmentItem.fileName = m_query.value(m_query.record().indexOf("file_name")).toString();
        attachmentItem.description = m_query.value(m_query.record().indexOf("description")).toString();
        attachmentItem.data = m_query.value(m_query.record().indexOf("data")).toByteArray();
        attachments.push_back(std::move(attachmentItem));
    }
    return attachments;
}

inline void DatabaseWorker::onGetOwnersList()
{/*
    emit this->queryStart(0);
    BOOST_SCOPE_EXIT(this_)
    {
        emit this_->queryFinish();
    }
    BOOST_SCOPE_EXIT_END
*/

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
            qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
            //TODO: emit error signal
            //emit this->onSaveNewOwnerReady(owner.id);
        }
        emit queryProcess(++step);
    }

    {
        if (!m_query.exec(QString(R"(select last_insert_rowid();)")))
        {
            qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
            //TODO: emit error signal
            //emit this->onSaveNewOwnerReady(owner.id);
        }
        while (m_query.next())
        {
            owner.id = m_query.value(m_query.record().indexOf("last_insert_rowid()")).toUInt() ;
        }
        emit queryProcess(++step);
    }

    {
        for (const auto & attachment : owner.attachments)
        {
            auto queryString = QString("INSERT INTO %1 (id, fk_id, file_name, description, data) VALUES (null, :fk_id, :file_name, :description, :data);")
                .arg(QVariant::fromValue(Tables::owners_attachments).toString());

            m_query.prepare(queryString);
            m_query.bindValue(":fk_id", owner.id);
            m_query.bindValue(":file_name", attachment.fileName);
            m_query.bindValue(":description", attachment.description);
            m_query.bindValue(":data", attachment.data);

            if (!m_query.exec())
            {
                qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
                //TODO: emit error signal
                //emit this->onSaveNewOwnerReady(owner.id);
            }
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
            qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
            //TODO: emit error signal
            //emit this->onSaveNewOwnerReady(owner.id);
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

        for (const auto & attachment : comparator.toInsert())
        {
            auto queryString = QString("INSERT INTO %1 (id, fk_id, file_name, description, data) VALUES (null, :fk_id, :file_name, :description, :data);")
                .arg(QVariant::fromValue(Tables::owners_attachments).toString());

            m_query.prepare(queryString);
            m_query.bindValue(":fk_id", owner.id);
            m_query.bindValue(":file_name", attachment.fileName);
            m_query.bindValue(":description", attachment.description);
            m_query.bindValue(":data", attachment.data);

            if (!m_query.exec())
            {
                qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
                //TODO: emit error signal
                //emit this->onSaveNewOwnerReady(owner.id);
            }
        }
        emit queryProcess(++step);

        for (const auto & attachment : comparator.toUpdate())
        {
            auto queryString = QString("UPDATE %1 SET fk_id=:fk_id, file_name=:file_name, description=:description, data=:data WHERE id=:id;")
                .arg(QVariant::fromValue(Tables::owners_attachments).toString());

            m_query.prepare(queryString);
            m_query.bindValue(":id", attachment.id);
            m_query.bindValue(":fk_id", owner.id);
            m_query.bindValue(":file_name", attachment.fileName);
            m_query.bindValue(":description", attachment.description);
            m_query.bindValue(":data", attachment.data);

            if (!m_query.exec())
            {
                qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
                //TODO: emit error signal
                //emit this->onSaveNewOwnerReady(owner.id);
            }
        }
        emit queryProcess(++step);

        for (const auto & id : comparator.toDeleteIds())
        {
            auto queryString = QString("DELETE FROM %1 WHERE id=:id;")
                .arg(QVariant::fromValue(Tables::owners_attachments).toString());

            m_query.prepare(queryString);
            m_query.bindValue(":id", id);
            if (!m_query.exec())
            {
                qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
                //TODO: emit error signal
                //emit this->onSaveNewOwnerReady(owner.id);
            }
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
        qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
        //TODO: emit error signal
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

    auto queryString = QString(R"(DELETE FROM %1 WHERE id=:id;)")
        .arg(QVariant::fromValue(Tables::owners).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":id", id);

    if (!m_query.exec())
    {
        qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
        //TODO: emit error signal
        //emit this->onSaveNewOwnerReady(owner.id);
        return;
    }
    emit queryProcess(++step);

    emit this->ownersListReady(getViewContent<OwnerView>());
}

inline DatabaseManagerBase::DatabaseManagerBase(const QString & dbPath)
{
    m_worker = std::make_unique<DatabaseWorker>(dbPath); //m_worker has no parent, so it should be removed manually
    m_thread = new QThread(this);

    QObject::connect(m_worker.get(), &DatabaseWorker::queryStart, this, &DatabaseManagerBase::dbQueryStart);
    QObject::connect(m_worker.get(), &DatabaseWorker::queryProcess, this, &DatabaseManagerBase::dbQueryProcess);
    QObject::connect(m_worker.get(), &DatabaseWorker::queryFinish, this, &DatabaseManagerBase::dbQueryFinish);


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