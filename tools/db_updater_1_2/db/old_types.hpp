#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <boost/hana.hpp>

/// \file old_types.hpp
/// \attention Do not try to to refactor types! All of them are equals types from the first version of db

namespace arsl_db_updater_1_2::old_types
{

struct OldTables
{
    Q_GADGET

public:
    enum class TablesNames
    {
        car_datas,
        car_types,
        photoes,
        repairs,

        total
    };
    Q_ENUM(TablesNames)
};

struct CarData
{
    static auto table()
    {
        return OldTables::TablesNames::car_datas;
    }

    CarData() :
        id(0),
        type(0)
    {}

    BOOST_HANA_DEFINE_STRUCT(CarData,
        (size_t,       id),
        (size_t,       type),
        (QString,      model),
        (QString,      color),
        (QString,      govnumber),
        (QString,      vin),
        (QString,      owner_name),
        (QString,      owner_phone),
        (QString,      desc),
        (QString,      dts_create),
        (QString,      dts_update)
    );
};

struct CarType
{
    static auto table()
    {
        return OldTables::TablesNames::car_types;
    }

    CarType() :
        id(0),
        editable(false)
    {}

    BOOST_HANA_DEFINE_STRUCT(CarType,
        (size_t,       id),
        (QString,      name),
        (bool,         editable)
    );
};

struct Attachment
{
    static auto table()
    {
        return OldTables::TablesNames::photoes;
    }

    Attachment() :
        id(0),
        repairId(0)
    {}

    BOOST_HANA_DEFINE_STRUCT(Attachment,
        (size_t,       id),
        (size_t,       repairId),
        (QString,      desc),
        (QByteArray,   data)
    );
};

struct Repair
{
    static auto table()
    {
        return OldTables::TablesNames::repairs;
    }

    Repair() :
        id(0),
        carId(0)
    {}

    BOOST_HANA_DEFINE_STRUCT(Repair,
        (size_t,       id),
        (size_t,       carId),
        (QString,      header),
        (QString,      desc),
        (QString,      dts_create),
        (QString,      dts_update)
    );
};

}