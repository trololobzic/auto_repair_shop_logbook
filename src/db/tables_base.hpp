#pragma once
#include <QObject>
#include <QVariant>

namespace arsl
{

struct TablesBase
{
    Q_GADGET

public:
    enum class Tables
    {
        Owners,
        OwnersAttachments,
        Vehicles,
        VehiclesAttachments,
        Repairs,
        RepairsAttachments,
        VehiclesBrands,

        total
    };
    Q_ENUM(Tables)

    enum class Views
    {
        OwnersView,
        VehiclesView,
        RepairsView,

        total
    };
    Q_ENUM(Views)

    template<typename T>
    static QString tableName(T table)
    {
        return QVariant::fromValue(table).toString();
    }
};

}