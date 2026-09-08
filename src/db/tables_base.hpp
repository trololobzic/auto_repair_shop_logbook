#pragma once
#include <QObject>

namespace arsl
{

struct TablesBase
{
    Q_GADGET

public:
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

    template<typename T>
    static QString tableName(T table)
    {
        return QVariant::fromValue(table).toString();
    }
};

}