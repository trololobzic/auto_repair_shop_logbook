#pragma once

#include <QStringList>
#include <QtSql>
#include "type_traits.hpp"
#include "tables_base.hpp"
#include "utils/utils.hpp"

namespace arsl
{

class SqliteBase : public TablesBase
{
    Q_DECLARE_TR_FUNCTIONS(SqliteBase)

protected:
    constexpr static inline quint32 m_currentVersion = 2;

    QSqlDatabase m_db = QSqlDatabase::addDatabase("QSQLITE");
    QSqlQuery m_query = QSqlQuery(m_db);
    QString m_path;

    //utils::BoolWithDescription checkDbVersion();

    inline utils::BoolWithDescription checkDbVersion()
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

    utils::BoolWithDescription fillVehiclesTypes()
    {
        return true;
    }

public:
    SqliteBase(const QString & path) :
        m_path(path)
    {
    }

    virtual ~SqliteBase()
    {
        close();
    }

    void close()
    {
        if (m_db.isOpen())
        {
            m_query.exec("PRAGMA incremental_vacuum;");
            m_db.close();
        }
    }

    template<typename T>
    constexpr static auto getViewType()
    {
        if constexpr(std::is_same_v<T, OwnerView>)          { return Views::owners_view; }
        else if constexpr(std::is_same_v<T, VehicleView>)   { return Views::vehicles_view; }
        else if constexpr(std::is_same_v<T, RepairView>)    { return Views::repairs_view; }
        else                                                { utils::compileError(); }
    }

    template<typename TSetTotalSteps, typename TNextStep>
    utils::BoolWithDescription init(TSetTotalSteps setTotalSteps, TNextStep nextStep)
    {
        auto step = 0;

        setTotalSteps(2); //TODO
        //auto scopeGuard = qScopeGuard([this]{ emit this->queryFinish(); });

        this->close();
        m_db.setDatabaseName(m_path);
        if (!m_db.open())
        {
            return {false, m_db.lastError().text()};
        }

        if (auto res = checkDbVersion(); !res)
        {
            return res;
        }

        bool needToFillVehiclesTypes = true;
        if (m_db.tables().contains(QVariant::fromValue(Tables::vehicles_types).toString()))
        {
            if (!m_query.exec(QString("SELECT COUNT(*) from %1;").arg(QVariant::fromValue(Tables::vehicles_types).toString())))
            {
                return {false, m_query.lastError().text()};
            }
            if (m_query.first())
            {
                needToFillVehiclesTypes = !m_query.value(0).toUInt();
            }
        }

        nextStep(++step);
        if (!m_query.exec(QString("PRAGMA user_version = %1;").arg(m_currentVersion)))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        if (!m_query.exec("PRAGMA auto_vacuum = INCREMENTAL;"))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        if (!m_query.exec("PRAGMA foreign_keys = ON;"))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        const auto req = QString(R"(
            CREATE TABLE IF NOT EXISTS %1(
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                phone TEXT,
                address TEXT,
                description TEXT,
                dts_create TEXT,
                dts_update TEXT);
            )").arg(QVariant::fromValue(Tables::owners).toString());

        if (!m_query.exec(req))
        {
            qDebug() << req << "\n" << m_query.lastError().text();
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        if (!m_query.exec(QString(R"(
            CREATE TABLE IF NOT EXISTS %1(
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                preset INTEGER NOT NULL DEFAULT 0,
                CONSTRAINT %1_chk CHECK(preset = 0 OR preset = 1)
                );
            )").arg(QVariant::fromValue(Tables::vehicles_types).toString())))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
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
            return {false, m_query.lastError().text()};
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
            return {false, m_query.lastError().text()};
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

        nextStep(++step);
        if (!m_query.exec(sqlTemplCreateAttachments.arg(QVariant::fromValue(Tables::owners_attachments).toString(),
                                                        QVariant::fromValue(Tables::owners).toString())))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        if (!m_query.exec(sqlTemplCreateAttachments.arg(QVariant::fromValue(Tables::vehicles_attachments).toString(),
                                                        QVariant::fromValue(Tables::vehicles).toString())))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        if (!m_query.exec(sqlTemplCreateAttachments.arg(QVariant::fromValue(Tables::repairs_attachments).toString(),
                                                        QVariant::fromValue(Tables::repairs).toString())))
        {
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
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
            return {false, m_query.lastError().text()};
        }

        nextStep(++step);
        if (needToFillVehiclesTypes)
        {
            return fillVehiclesTypes();
        }

        return {true, ""};
        //onGetOwnersList();
    }


protected:

    utils::BoolWithDescription execCustomQuery(const QString & customQuery)
    {
        if (!m_query.exec(customQuery))
        {
            return {false, m_query.lastError().text()};
        }
        return true;
    }

    //TODO : refactoring
    template<typename T>
    auto getViewContent()
    {
        constexpr Views view = getViewType<T>();
        QVector<T> content;
        if (m_query.exec(QString("SELECT * from %1;").arg(QVariant::fromValue(view).toString())))
        {
            while(m_query.next())
            {
                const auto record = m_query.record();
                T item;
                boost::hana::for_each(boost::hana::accessors<decltype(item)>(),
                                        [&](auto acessor){
                                            constexpr auto fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
                                            const auto queryResponse = m_query.value(record.indexOf(fieldName));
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

    template<typename T>
    utils::BoolWithDescription createTable()
    {
        QStringList columnDefinitions;

        size_t fieldIdx{};
        auto columnGenerator = [&](auto acessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
            if constexpr (fieldName == "attachments")
            {
                return;
            }

            using FieldType = std::decay_t<decltype(boost::hana::second(acessor)(std::declval<T>()))>;
            constexpr auto sqliteType = SqliteTypeTraits<FieldType>::type_name;

            auto columnDefinition = QString("\"%1\" %2")
                .arg(QString::fromUtf8(fieldName.data(), fieldName.size()))
                .arg(QString::fromUtf8(sqliteType.data(), sqliteType.size()));

            const auto & columnsConstraints = T::columnsConstraints();
            if (fieldIdx < columnsConstraints.size())
            {
                columnDefinition += " " + columnsConstraints.at(fieldIdx);
            }
        };
        boost::hana::for_each(boost::hana::accessors<T>(), columnGenerator);

        columnDefinitions.append(T::tableConstraints());


        const auto tableName = QVariant::fromValue(T::table()).toString();
        QString queryString = QString("CREATE TABLE IF NOT EXISTS \"%1\" (%2);")
                          .arg(tableName, columnDefinitions.join(", "));

        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription insertNewRow(T & row)
    {
        QStringList fieldNames, fieldPlaceholders;

        auto placeholderGenerator = [&](auto acessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
            const auto fieldNameQString = QString::fromUtf8(fieldName.data(), fieldName.size());

            if constexpr (fieldName == "id")               { fieldNames.append("\"" + fieldNameQString + "\""); fieldPlaceholders.append("null"); }
            else if constexpr (fieldName == "attachments") { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")  { fieldNames.append("\"" + fieldNameQString + "\""); fieldPlaceholders.append("datetime('now', 'localtime')"); }
            else if constexpr (fieldName == "dtsUpdated")  { fieldNames.append("\"" + fieldNameQString + "\""); fieldPlaceholders.append("datetime('now', 'localtime')"); }
            else                                           { fieldNames.append("\"" + fieldNameQString + "\""); fieldPlaceholders.append(":" + fieldNameQString); }
        };

        auto placeholderFiller = [&](auto acessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
            const auto & fieldRef = boost::hana::second(acessor)(row);
            const auto fieldNameQString = QString::fromUtf8(fieldName.data(), fieldName.size());

            if constexpr (fieldName == "id")               { /*do nothing*/ }
            else if constexpr (fieldName == "attachments") { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")  { /*do nothing*/ }
            else if constexpr (fieldName == "dtsUpdated")  { /*do nothing*/ }
            else                                           { m_query.bindValue(":" + fieldNameQString, fieldRef); }
        };

        // Example
        // INSERT INTO %1 (id, name, phone, address, description, dts_create, dts_update) VALUES (null, :name, :phone, :address, :description, datetime('now', 'localtime'), datetime('now', 'localtime'));
        boost::hana::for_each(boost::hana::accessors<decltype(row)>(), placeholderGenerator);
        QString queryString = "INSERT INTO " + QVariant::fromValue(T::table()).toString() + " (" + fieldNames.join(", ") + ") VALUES (" + fieldPlaceholders.join(", ") + ");";

        m_query.prepare(queryString);
        boost::hana::for_each(boost::hana::accessors<decltype(row)>(), placeholderFiller);

        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        return getLastInsertedRowId(row.id);
    }

    template<typename T>
    utils::BoolWithDescription updateRow(const T & row)
    {
        QStringList fieldNames;

        auto placeholderGenerator = [&](auto acessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
            const auto fieldNameQString = QString::fromUtf8(fieldName.data(), fieldName.size());

            if constexpr (fieldName == "id")               { /*do nothing*/ }
            else if constexpr (fieldName == "attachments") { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")  { /*do nothing*/ }
            else if constexpr (fieldName == "dtsUpdated")  { fieldNames.append(QString("\"%1\"=datetime('now', 'localtime')").arg(fieldNameQString)); }
            else                                           { fieldNames.append(QString("\"%1\"=:%1").arg(fieldNameQString)); }
        };

        auto placeholderFiller = [&](auto acessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
            const auto & fieldRef = boost::hana::second(acessor)(row);
            const auto fieldNameQString = QString::fromUtf8(fieldName.data(), fieldName.size());

            if constexpr (fieldName == "id")               { m_query.bindValue(":" + fieldNameQString, fieldRef); }
            else if constexpr (fieldName == "attachments") { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")  { /*do nothing*/ }
            else if constexpr (fieldName == "dtsUpdated")  { /*do nothing*/ }
            else                                           { m_query.bindValue(":" + fieldNameQString, fieldRef); }
        };
        // Example
        // UPDATE %1 SET name=:name, phone=:phone, address=:address, description=:description, dts_update=datetime('now', 'localtime') WHERE id=:id;

        boost::hana::for_each(boost::hana::accessors<decltype(row)>(), placeholderGenerator);
        QString queryString = "UPDATE " + QVariant::fromValue(T::table()).toString() + " SET " + fieldNames.join(", ") + " WHERE \"id\"=:id;";

        m_query.prepare(queryString);
        boost::hana::for_each(boost::hana::accessors<decltype(row)>(), placeholderFiller);

        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription getRowById(T & row)
    {
        const auto tableName = QVariant::fromValue(T::table()).toString();
        auto queryString = QString("SELECT * FROM %1 WHERE \"id\"=:id LIMIT 1;").arg(tableName);

        m_query.prepare(queryString);
        m_query.bindValue(":id", row.id);
        m_query.setForwardOnly(true);

        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        if (m_query.next())
        {
            const auto record = m_query.record();

            boost::hana::for_each(boost::hana::accessors<decltype(row)>(), [&](auto acessor)
                {
                    constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
                    auto & fieldRef = boost::hana::second(acessor)(row);
                    const auto nameIdx = record.indexOf(QString::fromUtf8(fieldName.data(), fieldName.size()));
                    if (nameIdx >= 0)
                    {
                        using FieldType = std::decay_t<decltype(fieldRef)>;
                        fieldRef = m_query.value(nameIdx).template value<FieldType>();
                    }
                });

            return true;
        }

        return {false, "Record not found"};
    }

    template<typename T>
    utils::BoolWithDescription getRowsByFkId(quint64 fkId, QVector<T> & rows)
    {
        rows.clear();
        const auto tableName = QVariant::fromValue(T::table()).toString();
        auto queryString = QString("SELECT * FROM %1 WHERE \"fkId\" = :fkId;").arg(tableName);

        m_query.prepare(queryString);
        m_query.bindValue(":fkId", fkId);
        m_query.setForwardOnly(true);

        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        if (!m_query.next())
        {
            // there is no such rows. Just return true
            return true;
        }

        const auto record = m_query.record(); //get record only after first successful next()
        do
        {
            T row;
            boost::hana::for_each(boost::hana::accessors<decltype(row)>(), [&](auto acessor)
                {
                    constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(acessor));
                    auto & fieldRef = boost::hana::second(acessor)(row);
                    const auto nameIdx = record.indexOf(QString::fromUtf8(fieldName.data(), fieldName.size()));
                    if (nameIdx >= 0)
                    {
                        using FieldType = std::decay_t<decltype(fieldRef)>;
                        fieldRef = m_query.value(nameIdx).template value<FieldType>();
                    }
                });

            rows.push_back(std::move(row));
        }
        while (m_query.next());

        return true;
    }

    template<typename T>
    utils::BoolWithDescription deleteRow(quint64 id)
    {
        const auto tableName = QVariant::fromValue(T::table()).toString();
        auto queryString = QString("DELETE FROM %1 WHERE \"id\"=:id;").arg(tableName);

        m_query.prepare(queryString);
        m_query.bindValue(":id", id);
        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription deleteRow(const T & row)
    {
        return deleteRow<T>(row.id);
    }

    template<typename TRow, typename TCount>
    utils::BoolWithDescription getRowsCount(TCount & count)
    {
        const auto tableName = QVariant::fromValue(TRow::table()).toString();
        if (!m_db.tables().contains(tableName))
        {
            return {false, "There is no table " + tableName};
        }

        auto queryString = QString("SELECT COUNT(*) from %1;").arg(tableName);
        m_query.prepare(queryString);

        if (!m_query.exec())
        {
            return {false, m_query.lastError().text()};
        }

        if (m_query.first())
        {
            count = m_query.value(0).toUInt();
            return true;
        }

        return {false, "There is no valid response"};
    }

    template<typename TCount>
    utils::BoolWithDescription getLastInsertedRowId(TCount & count)
    {
        if (!m_query.exec(QString(R"(select last_insert_rowid();)")))
        {
            return {false, m_query.lastError().text()};
        }
        while (m_query.next())
        {
            count = m_query.value(m_query.record().indexOf("last_insert_rowid()")).toUInt() ;
        }
        return true;
    }


};

}