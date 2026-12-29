#pragma once

#include <QStringList>
#include <QtSql>
#include <type_traits>
#include <boost/range/algorithm/sort.hpp>

#include "tables_base.hpp"
#include "types.hpp"
#include "common/utils.hpp"

namespace arsl
{

class SqliteBase : public TablesBase
{
    Q_DECLARE_TR_FUNCTIONS(SqliteBase)

protected:
    constexpr static inline quint32 m_currentVersion = 2;
    constexpr static inline quint32 m_cacheSize = 16000; //in kilobytes
    const static inline QString m_journalMode = "WAL";

    QSqlDatabase m_db;
    QString m_path;

public:
    SqliteBase(const QString & path, const QString & connectionName = "arsl_connection") :
        m_path(path)
    {
        m_db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    }

    virtual ~SqliteBase()
    {
        close();
    }

    virtual void close()
    {
        if (m_db.isOpen())
        {
            {
                QSqlQuery query(m_db);
                query.exec("PRAGMA incremental_vacuum;");
            }
            m_db.close();
        }
    }

    virtual utils::BoolWithDescription open()
    {
        this->close();
        m_db.setDatabaseName(m_path);
        if (!m_db.open())
        {
            return {false, m_db.lastError().text()};
        }

        return true;
    }

    template<typename TSetTotalSteps, typename TNextStep>
    utils::BoolWithDescription init(TSetTotalSteps setTotalSteps, TNextStep nextStep, bool forceFillBrands = true)
    {
        auto step = 0;
        setTotalSteps(15);

        this->open();

        nextStep(++step);
        if (auto res = checkDbVersion(); !res)
        {
            return res;
        }

        nextStep(++step);
        const QStringList initCmds
        {
            "PRAGMA auto_vacuum = INCREMENTAL;",
            QString("PRAGMA journal_mode = %1;").arg(m_journalMode),
            "PRAGMA synchronous = NORMAL;",
            "PRAGMA foreign_keys = ON;",
            QString("PRAGMA cache_size = -%1;").arg(m_cacheSize), // "-" means that size in kilobytes
            QString("PRAGMA user_version = %1;").arg(m_currentVersion),
        };

        nextStep(++step);
        for (const auto & initCmd : initCmds)
        {
            if (auto res = execCustomQuery(initCmd); !res)
            {
                return res;
            }
        }

        nextStep(++step);
        if (auto res = createTable<OwnerRegCard>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createTable<OwnerAttachmentItem>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createTable<VehicleRegCard>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createTable<VehicleAttachmentItem>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createTable<VehicleBrand>(); !res)
        {
            return res;
        }

        nextStep(++step);
        auto vehicleTypesCount = 0;
        getRowsCount<VehicleBrand>(vehicleTypesCount);
        if (forceFillBrands && !vehicleTypesCount)
        {
            if (auto res = fillVehiclesTypes(); !res)
            {
                return res;
            }
        }

        nextStep(++step);
        if (auto res = createTable<RepairRegCard>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createTable<RepairAttachmentItem>(); !res)
        {
            return res;
        }

        nextStep(++step);
        createIndex<OwnerAttachmentItem>("OwnersAttachmentsFkIdx", BOOST_HANA_STRING("fkId"));
        createIndex<VehicleAttachmentItem>("VehicleAttachmentsFkIdx", BOOST_HANA_STRING("fkId"));
        createIndex<RepairAttachmentItem>("RepairAttachmentsFkIdx", BOOST_HANA_STRING("fkId"));
        createIndex<VehicleRegCard>("VehicleOwnersIdIdx", BOOST_HANA_STRING("ownerId"));
        createIndex<VehicleRegCard>("VehicleBrandIdIdx", BOOST_HANA_STRING("brandId"));
        createIndex<RepairRegCard>("RepairsVehicleId", BOOST_HANA_STRING("vehicleId"), BOOST_HANA_STRING("id"));

        nextStep(++step);
        if (auto res = createView<OwnerView>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createView<VehicleView>(); !res)
        {
            return res;
        }

        nextStep(++step);
        if (auto res = createView<RepairView>(); !res)
        {
            return res;
        }

        return true;
    }

    inline utils::BoolWithDescription checkDbVersion(quint32 expectedVersion = m_currentVersion)
    {
        QSqlQuery query(m_db);
        quint32 version{};

        {
            QFile dbFile(m_path);
            if (!dbFile.exists() || !dbFile.size())
            {
                //if database file is not exists or empty, it will be create automatically later
                return utils::BoolWithDescription(true);
            }
        }

        if (!query.exec("PRAGMA user_version;"))
        {
            return utils::BoolWithDescription(false, query.lastError().text());
        }

        if (query.first())
        {
            version = query.value(query.record().indexOf("user_version")).toUInt();
        }

        if (version < expectedVersion)
        {
            return utils::BoolWithDescription(false, tr("Database version is less then expected. Please, update your database"));
        }

        if (version > expectedVersion)
        {
            return utils::BoolWithDescription(false, tr("Database version is greater then expected. Please, update your application"));
        }

        return utils::BoolWithDescription(true);
    }

    utils::BoolWithDescription execCustomQuery(const QString & customQuery)
    {
        QSqlQuery query(m_db);
        if (!query.exec(customQuery))
        {
            return generateQueryErrorReport(query);
        }
        return true;
    }

    template<typename T>
    utils::BoolWithDescription getViewContent(QVector<T> & content)
    {
        content.clear();
        const auto tableName = TablesBase::tableName(T::table());
        auto queryString = QString("SELECT * from %1;").arg(tableName);

        auto query = QSqlQuery{m_db};
        query.prepare(queryString);
        query.setForwardOnly(true);
        if (!query.exec())
        {
            return generateQueryErrorReport(query);;
        }

        while(query.next())
        {
            const auto record = query.record();
            T item;
            boost::hana::for_each(boost::hana::accessors<decltype(item)>(),
                                    [&](auto accessor){
                                        constexpr auto fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
                                        const auto queryResponse = query.value(record.indexOf(fieldName));
                                        auto & fieldRef = boost::hana::second(accessor)(item);
                                        fieldRef =  queryResponse.template value<std::decay_t<decltype(fieldRef)>>();
                                    });

            content.push_back(std::move(item));
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription createTable()
    {
        QSqlQuery query(m_db);
        QStringList columnDefinitions;

        auto fieldIdx = 0;
        auto columnGenerator = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            if constexpr (!utils::startsWith(fieldName, '_'))
            {
                using FieldType = std::decay_t<decltype(boost::hana::second(accessor)(std::declval<T>()))>;

                auto columnDefinition = QString("\"%1\" %2").arg(utils::toQString(fieldName), utils::toQString(getSqlType<FieldType>()));
                const auto & columnsConstraints = T::columnsConstraints();
                const auto columnsConstraintsSize = columnsConstraints.size();
                if (fieldIdx < columnsConstraintsSize)
                {
                    columnDefinition += " " + columnsConstraints.at(fieldIdx++);
                }
                columnDefinitions.append(columnDefinition);
            }
        };
        boost::hana::for_each(boost::hana::accessors<T>(), columnGenerator);

        columnDefinitions.append(T::tableConstraints());


        const auto tableName = QVariant::fromValue(T::table()).toString();
        QString queryString = QString("CREATE TABLE IF NOT EXISTS \"%1\" (%2);")
                          .arg(tableName, columnDefinitions.join(", "));

        if (!query.exec(queryString))
        {
            return generateQueryErrorReport(query);
        }

        return true;
    }

    template<typename T, typename... TFieldNameStr>
    utils::BoolWithDescription createIndex(const QString & indexName, TFieldNameStr... fields)
    {
        QSqlQuery query(m_db);
        QStringList fieldList
        {
            QString::fromUtf8(utils::ensureFieldName<T>(fields).data(), static_cast<int>(utils::ensureFieldName<T>(fields).size()))...
        };

        const auto tableName = QVariant::fromValue(T::table()).toString();
        QString queryString = QString("CREATE INDEX IF NOT EXISTS %1 ON %2 (%3);").arg(indexName, tableName, fieldList.join(", "));
        if (!query.exec(queryString))
        {
            return generateQueryErrorReport(query);
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription createView()
    {
        QSqlQuery query(m_db);
        QStringList columnDefinitions;

        quint64 fieldIdx{};
        const auto & columnsConstraints = T::columnsConstraints();
        auto columnGenerator = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            auto columnDefinition = QString("%1 AS %2").arg(columnsConstraints.at(fieldIdx++), utils::toQString(fieldName));
            columnDefinitions.append(columnDefinition);
        };
        boost::hana::for_each(boost::hana::accessors<T>(), columnGenerator);
        //columnDefinitions.append(T::tableConstraints());

        const auto tableName = QVariant::fromValue(T::table()).toString();
        QString queryString = QString("CREATE VIEW IF NOT EXISTS \"%1\" AS SELECT %2 FROM %3;")
                          .arg(tableName, columnDefinitions.join(", "), T::tableConstraints());

        if (!query.exec(queryString))
        {
            return generateQueryErrorReport(query);
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription insertNewRow(T & row)
    {
        QSqlQuery query(m_db);
        QStringList fieldNames, fieldPlaceholders, boundPlaceholderNames;

        auto placeholderGenerator = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            const auto fieldNameStr = utils::toQString(fieldName);

            if constexpr (fieldName == "id")                        { fieldNames.append("\"" + fieldNameStr + "\""); fieldPlaceholders.append("null"); }
            else if constexpr (utils::startsWith(fieldName, '_'))   { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")           { fieldNames.append("\"" + fieldNameStr + "\""); fieldPlaceholders.append("datetime('now', 'localtime')"); }
            else if constexpr (fieldName == "dtsUpdated")           { fieldNames.append("\"" + fieldNameStr + "\""); fieldPlaceholders.append("datetime('now', 'localtime')"); }
            else                                                    { fieldNames.append("\"" + fieldNameStr + "\""); fieldPlaceholders.append(":" + fieldNameStr); }
        };

        auto placeholderFiller = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            const auto & fieldRef = boost::hana::second(accessor)(row);
            const auto fieldNameStr = utils::toQString(fieldName);

            if constexpr (fieldName == "id")                        { /*do nothing*/ }
            else if constexpr (utils::startsWith(fieldName, '_'))   { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")           { /*do nothing*/ }
            else if constexpr (fieldName == "dtsUpdated")           { /*do nothing*/ }
            else
            {
                boundPlaceholderNames.append(":" + fieldNameStr);
                query.bindValue(boundPlaceholderNames.last(), makeQVariant(fieldRef));
            }
        };

        // Example
        // INSERT INTO %1 (id, name, phone, address, description, dts_create, dts_update) VALUES (null, :name, :phone, :address, :description, datetime('now', 'localtime'), datetime('now', 'localtime'));
        boost::hana::for_each(boost::hana::accessors<T>(), placeholderGenerator);
        QString queryString = "INSERT INTO " + QVariant::fromValue(T::table()).toString() + " (" + fieldNames.join(", ") + ") VALUES (" + fieldPlaceholders.join(", ") + ");";

        query.prepare(queryString);
        boost::hana::for_each(boost::hana::accessors<T>(), placeholderFiller);

        //qDebug() << query.boundValues();
        if (!query.exec())
        {
            return generateQueryErrorReport(query);
        }

        row.id = query.lastInsertId().toULongLong();

        return true;
    }

    template<typename T>
    utils::BoolWithDescription insertNewRowAsIs(T & row)
    {
        QSqlQuery query(m_db);
        QStringList fieldNames, fieldPlaceholders, boundPlaceholderNames;

        auto placeholderGenerator = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            const auto fieldNameStr = utils::toQString(fieldName);

            if constexpr (utils::startsWith(fieldName, '_'))
            {
                /*do nothing*/
            }
            else
            {
                fieldNames.append("\"" + fieldNameStr + "\""); fieldPlaceholders.append(":" + fieldNameStr);
            }
        };

        auto placeholderFiller = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            const auto & fieldRef = boost::hana::second(accessor)(row);
            const auto fieldNameStr = utils::toQString(fieldName);

            if constexpr (utils::startsWith(fieldName, '_'))
            {
                /*do nothing*/
            }
            else
            {
                boundPlaceholderNames.append(":" + fieldNameStr);
                query.bindValue(boundPlaceholderNames.last(), makeQVariant(fieldRef));
            }
        };

        // Example
        // INSERT INTO %1 (id, name, phone, address, description, dts_create, dts_update) VALUES (:id, :name, :phone, :address, :description, :dts_create, :dts_update);
        boost::hana::for_each(boost::hana::accessors<T>(), placeholderGenerator);
        QString queryString = "INSERT INTO " + QVariant::fromValue(T::table()).toString() + " (" + fieldNames.join(", ") + ") VALUES (" + fieldPlaceholders.join(", ") + ");";

        query.prepare(queryString);
        boost::hana::for_each(boost::hana::accessors<T>(), placeholderFiller);

        //qDebug() << query.boundValues();
        if (!query.exec())
        {
            return generateQueryErrorReport(query);
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription updateRow(const T & row)
    {
        QSqlQuery query(m_db);
        QStringList fieldNames, boundPlaceholderNames;

        auto placeholderGenerator = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            const auto fieldNameStr = utils::toQString(fieldName);

            if constexpr (fieldName == "id")                        { /*do nothing*/ }
            else if constexpr (utils::startsWith(fieldName, '_'))   { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")           { /*do nothing*/ }
            else if constexpr (fieldName == "dtsUpdated")           { fieldNames.append(QString("\"%1\"=datetime('now', 'localtime')").arg(fieldNameStr)); }
            else                                                    { fieldNames.append(QString("\"%1\"=:%1").arg(fieldNameStr)); }
        };

        auto placeholderFiller = [&](auto accessor)
        {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            const auto & fieldRef = boost::hana::second(accessor)(row);
            const auto fieldNameStr = utils::toQString(fieldName);

            boundPlaceholderNames.append(":" + fieldNameStr);
            const auto & placeholderRef = boundPlaceholderNames.last();

            if constexpr (utils::startsWith(fieldName, '_'))        { /*do nothing*/ }
            else if constexpr (fieldName == "dtsCreated")           { /*do nothing*/ }
            else if constexpr (fieldName == "dtsUpdated")           { /*do nothing*/ }
            else                                                    { query.bindValue(placeholderRef, makeQVariant(fieldRef)); }
        };
        // Example
        // UPDATE %1 SET name=:name, phone=:phone, address=:address, description=:description, dts_update=datetime('now', 'localtime') WHERE id=:id;

        boost::hana::for_each(boost::hana::accessors<std::decay_t<decltype(row)>>(), placeholderGenerator);
        QString queryString = "UPDATE " + QVariant::fromValue(T::table()).toString() + " SET " + fieldNames.join(", ") + " WHERE \"id\"=:id;";

        query.prepare(queryString);
        boost::hana::for_each(boost::hana::accessors<std::decay_t<decltype(row)>>(), placeholderFiller);

        if (!query.exec())
        {
            return generateQueryErrorReport(query);
        }

        return true;
    }

    template<typename T>
    utils::BoolWithDescription getRowById(T & row)
    {
        QSqlQuery query(m_db);
        const auto tableName = QVariant::fromValue(T::table()).toString();
        auto queryString = QString("SELECT * FROM %1 WHERE \"id\"=:id LIMIT 1;").arg(tableName);

        query.prepare(queryString);
        query.bindValue(":id", row.id);
        query.setForwardOnly(true);

        if (!query.exec())
        {
            return generateQueryErrorReport(query);
        }

        if (query.next())
        {
            const auto record = query.record();

            boost::hana::for_each(boost::hana::accessors<T>(), [&](auto accessor){
                constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
                auto & fieldRef = boost::hana::second(accessor)(row);
                const auto nameIdx = record.indexOf(utils::toQString(fieldName));
                if (nameIdx >= 0)
                {
                    using FieldType = std::decay_t<decltype(fieldRef)>;
                    fieldRef = fromQVariant<FieldType>(query.value(nameIdx));
                }
            });

            return true;
        }

        return {false, tr("Record not found")};
    }

    template<typename T>
    utils::BoolWithDescription getRowsByFkId(Id fkId, QVector<T> & rows)
    {
        QSqlQuery query(m_db);
        rows.clear();
        const auto tableName = QVariant::fromValue(T::table()).toString();
        auto queryString = QString("SELECT * FROM %1 WHERE \"fkId\" = :fkId;").arg(tableName);

        query.prepare(queryString);
        query.bindValue(":fkId", fkId);
        query.setForwardOnly(true);

        if (!query.exec())
        {
            return generateQueryErrorReport(query);
        }

        if (!query.next())
        {
            //there are no such rows. Just return true
            return true;
        }

        const auto record = query.record(); //get record only after first successful next()
        do
        {
            T row;
            boost::hana::for_each(boost::hana::accessors<decltype(row)>(), [&](auto accessor){
                constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
                auto & fieldRef = boost::hana::second(accessor)(row);
                const auto nameIdx = record.indexOf(utils::toQString(fieldName));
                if (nameIdx >= 0)
                {
                    using FieldType = std::decay_t<decltype(fieldRef)>;
                    fieldRef = fromQVariant<FieldType>(query.value(nameIdx));
                }
            });

            rows.push_back(std::move(row));
        }
        while (query.next());

        return true;
    }

    template<typename T>
    utils::BoolWithDescription deleteRow(Id id)
    {
        QSqlQuery query(m_db);
        const auto tableName = QVariant::fromValue(T::table()).toString();
        auto queryString = QString("DELETE FROM %1 WHERE \"id\"=:id;").arg(tableName);

        query.prepare(queryString);
        query.bindValue(":id", id);
        if (!query.exec())
        {
            return generateQueryErrorReport(query);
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
        QSqlQuery query(m_db);
        const auto tableName = QVariant::fromValue(TRow::table()).toString();
        if (!m_db.tables().contains(tableName))
        {
            return {false, "There is no table " + tableName};
        }

        auto queryString = QString("SELECT COUNT(*) from %1;").arg(tableName);
        query.prepare(queryString);

        if (!query.exec())
        {
            return generateQueryErrorReport(query);
        }

        if (query.first())
        {
            count = query.value(0).toUInt();
            return true;
        }

        return {false, "There is no valid response"};
    }

private:
    static utils::BoolWithDescription generateQueryErrorReport(const QSqlQuery & query)
    {
        const auto report = "Query: \"" + getLastExecutedQuery(query) + "\"\nError: \"" + query.lastError().text() + "\"\n";
        qDebug() << report;
        return utils::BoolWithDescription(false, std::move(report));
    }

    static QString getLastExecutedQuery(const QSqlQuery & query)
    {
        auto lastRequest = query.executedQuery();
        const auto * driver = query.driver();
        if (!driver)
        {
            return lastRequest;
        }

        const QVariantList bindValues = query.boundValues().values();

        // if request uses named placeholders (:name, :id)
        if (lastRequest.contains(QLatin1Char(':')))
        {
            const QVariantMap bindingMap = query.boundValues();
            QStringList keys = bindingMap.keys();

            // sort keys by length because key ":id_long" can brake key ":id"
            boost::sort(keys, [](const auto& a, const auto& b) { return a.length() > b.length(); });
            for (const auto & key : keys)
            {
                QVariant var = bindingMap.value(key);
                QSqlField field(QLatin1String(""), var.type());
                if (var.isNull())
                {
                    field.clear();
                }
                else
                {
                    field.setValue(var);
                }

                lastRequest.replace(key, driver->formatValue(field));
            }
        }
        // if request uses position placeholders (?)
        else if (lastRequest.contains(QLatin1Char('?')))
        {
            for (const auto & var : bindValues)
            {
                const auto placeholderPos = lastRequest.indexOf(QLatin1Char('?'));
                if (placeholderPos == -1)
                {
                    break;
                }

                QSqlField field(QLatin1String(""), var.type());
                if (var.isNull())
                {
                    field.clear();
                }
                else
                {
                    field.setValue(var);
                }

                lastRequest.replace(placeholderPos, 1, driver->formatValue(field));
            }
        }

        return lastRequest;
    }

    utils::BoolWithDescription fillVehiclesTypes()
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
            "Xin Kai", "Zastava", "Zibar", "Zotye", "ZX", "ВАЗ (Lada)", "ГАЗ", "Донинвест", "ЗАЗ", "ЗИЛ", "ИЖ", "КамАЗ", "ЛуАЗ", "Москвич", "СМЗ", "ТагАЗ", "УАЗ"
        };

        bool useTransaction = m_db.transaction();

        for (const auto & typeName : defaultVehicleTypes)
        {
            VehicleBrand type{};
            type.name = typeName;
            auto res = insertNewRow(type);
            if (!res)
            {
                if (useTransaction)
                {
                    m_db.rollback();
                }
                return res;
            }
        }

        if (useTransaction)
        {
            if (!m_db.commit())
            {
                return {false, m_db.lastError().text()};
            }
        }

        return true;
    }

    template<typename T>
    constexpr static std::string_view getSqlType()
    {
        if constexpr (std::is_same_v<T, QByteArray>)
        {
            return "BLOB";
        }
        else if constexpr (std::is_floating_point_v<T>)
        {
            return "REAL";
        }
        else if constexpr (std::is_same_v<T, QString> || std::is_same_v<T, std::string>)
        {
            return "TEXT";
        }
        else if constexpr (std::is_integral_v<T> || std::is_same_v<T, bool> || std::is_convertible_v<T, quint64>)
        {
            return "INTEGER";
        }
        else
        {
            utils::compileError();
            return "";
        }
    }

    template<typename T>
    static auto makeQVariant(const T & value)
    {
        if constexpr (!std::is_arithmetic_v<T> && std::is_convertible_v<T, quint64>)
        {
            return QVariant::fromValue(static_cast<quint64>(value));
        }
        else
        {
            return QVariant::fromValue(value);
        }
    }

    template<typename T>
    static T fromQVariant(const QVariant & value)
    {
        if constexpr (!std::is_arithmetic_v<T> && std::is_convertible_v<T, quint64>)
        {
            return value.template value<quint64>();
        }
        else
        {
            return value.template value<T>();
        }
    }

};

}