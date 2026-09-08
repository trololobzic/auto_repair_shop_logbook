#pragma once
#include <QString>
#include <QtGlobal>
#include <QPair>
#include <boost/hana.hpp>
#include "utils/utils.hpp"

#include "tables_base.hpp"

namespace arsl
{

struct AttachmentItem
{
    BOOST_HANA_DEFINE_STRUCT(AttachmentItem,
        (quint64,      id),
        (quint64,      fkId),
        (QString,      fileName),
        (QString,      description),
        (QByteArray,   data)
    );

    static const auto & columnsConstraints()
    {
        static const QStringList columnsConstraints
        {
            "PRIMARY KEY AUTOINCREMENT",
            "NOT NULL"
        };
        return columnsConstraints;
    }
};


struct OwnersAttachmentItem : public AttachmentItem
{
    static auto table()
    {
        return TablesBase::Tables::owners_attachments;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints
        {
            QString("FOREIGN KEY(fk_id) REFERENCES %2(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::owners))
        };
        return tableConstraints;
    }
};
using OwnerAttachments = QVector<OwnersAttachmentItem>;


struct VehicleAttachmentItem : public AttachmentItem
{
    static auto table()
    {
        return TablesBase::Tables::vehicles_attachments;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints
        {
            QString("FOREIGN KEY(fk_id) REFERENCES %2(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::vehicles))
        };
        return tableConstraints;
    }
};
using VehicleAttachments = QVector<VehicleAttachmentItem>;


struct RepairAttachmentItem : public AttachmentItem
{
    static auto table()
    {
        return TablesBase::Tables::repairs_attachments;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints
        {
            QString("FOREIGN KEY(fk_id) REFERENCES %2(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::repairs))
        };
        return tableConstraints;
    }
};
using RepairAttachments = QVector<RepairAttachmentItem>;


struct RegCardBase
{
    Q_GADGET

public:
    enum class UserInputTypes
    {
        SimpleInput,
        MultilineInput,
        ReadOnlySimpleView,
        PhotoAttachments
    };
    Q_ENUM(UserInputTypes)
};


struct OwnerRegCard : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(OwnerRegCard)

public:
    BOOST_HANA_DEFINE_STRUCT(OwnerRegCard,
        (quint64,      id),
        (QString,      name),
        (QString,      phone),
        (QString,      address),
        (QString,      description),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (OwnerAttachments,  attachments)
    );

    OwnerRegCard() :
        id(0)
    {}

    static auto table()
    {
        return TablesBase::Tables::owners;
    }

    static const auto & columnsConstraints()
    {
        static const QStringList columnsConstraints
        {
            "PRIMARY KEY AUTOINCREMENT",
            "NOT NULL"
        };
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints;
        return tableConstraints;
    }

    static auto title()
    {
        return tr("Owner's registration card");
    }

    static const auto & displayOptions()
    {
        //TODO: may be should return array by coping to make possible dynamic translate
        //using UserInputTypes = RegCardDialogImpl::UserInputTypes;
        using DisplayOption = QPair<QString, UserInputTypes>;

        static const std::array displayOptions
        {
            DisplayOption{tr("Id"),                UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Name"),              UserInputTypes::SimpleInput},
            DisplayOption{tr("Phone"),             UserInputTypes::SimpleInput},
            DisplayOption{tr("Address"),           UserInputTypes::SimpleInput},
            DisplayOption{tr("Description"),       UserInputTypes::MultilineInput},
            DisplayOption{tr("Created"),           UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Modified"),          UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Photo Attachments"), UserInputTypes::PhotoAttachments}
        };

        static_assert(displayOptions.size() == utils::getStructFiledsCount<OwnerRegCard>());
        return displayOptions;
    }
};


struct VehicleRegCard : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(VehicleRegCard)

public:
    BOOST_HANA_DEFINE_STRUCT(VehicleRegCard,
        (quint64,      id),
        (quint64,      ownerId),
        (quint64,      typeId),
        (QString,      model),
        (QString,      color),
        (QString,      regNumber),
        (QString,      vinNumber),
        (QString,      description),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (VehicleAttachments,  attachments)
    );

    VehicleRegCard() :
        id(0),
        ownerId(0),
        typeId(0)
    {}

    static auto table()
    {
        return TablesBase::Tables::vehicles;
    }

    static const auto & columnsConstraints()
    {
        static const QStringList columnsConstraints
        {
            "PRIMARY KEY AUTOINCREMENT",
            "NOT NULL"
        };
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints
        {
            QString("FOREIGN KEY(ownerId) REFERENCES %1(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::owners)),
            QString("FOREIGN KEY(typeId) REFERENCES %1(id) ON DELETE SET NULL").arg(TablesBase::tableName(TablesBase::Tables::vehicles_types))
        };
        return tableConstraints;
    }

    static auto title()
    {
        return tr("Vehicle registration card");
    }

    static const auto & displayOptions()
    {
        //TODO: may be should return array by coping to make possible dynamic translate
        //using UserInputTypes = RegCardDialogImpl::UserInputTypes;
        using DisplayOption = QPair<QString, UserInputTypes>;

        static const std::array displayOptions
        {
            DisplayOption{tr("Id"),                 UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Owner"),              UserInputTypes::SimpleInput}, //TODO
            DisplayOption{tr("Type"),               UserInputTypes::SimpleInput}, //TODO
            DisplayOption{tr("Model"),              UserInputTypes::SimpleInput},
            DisplayOption{tr("Color"),              UserInputTypes::SimpleInput},
            DisplayOption{tr("Registration number"),UserInputTypes::SimpleInput},
            DisplayOption{tr("VIN"),                UserInputTypes::SimpleInput},
            DisplayOption{tr("Description"),        UserInputTypes::MultilineInput},
            DisplayOption{tr("Created"),            UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Modified"),           UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Photo Attachments"),  UserInputTypes::PhotoAttachments}
        };

        static_assert(displayOptions.size() == utils::getStructFiledsCount<VehicleRegCard>());
        return displayOptions;
    }
};


struct RepairRegCard : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(RepairRegCard)

    // if (!m_query.exec(QString(R"(
    //         CREATE TABLE IF NOT EXISTS %1(
    //             id INTEGER PRIMARY KEY AUTOINCREMENT,
    //             vehicle_id INTEGER NOT NULL,
    //             mileage INTEGER,
    //             description TEXT,
    //             CONSTRAINT %1_fk FOREIGN KEY(vehicle_id) REFERENCES %2(id) ON DELETE CASCADE);
    //         )").arg(QVariant::fromValue(Tables::repairs).toString(),
    //                 QVariant::fromValue(Tables::vehicles).toString())))
    //     {
    //         return {false, m_query.lastError().text()};
    //     }

public:
    BOOST_HANA_DEFINE_STRUCT(RepairRegCard,
        (quint64,      id),
        (quint64,      vehicleId),
        (quint64,      mileage),
        (QString,      description),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (VehicleAttachments,  attachments)
    );

    RepairRegCard() :
        id(0),
        vehicleId(0),
        mileage(0)
    {}

    static auto table()
    {
        return TablesBase::Tables::vehicles;
    }

    static const auto & columnsConstraints()
    {
        static const QStringList columnsConstraints
        {
            "PRIMARY KEY AUTOINCREMENT",
            "NOT NULL"
        };
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints
        {
            QString("FOREIGN KEY(vehicleId) REFERENCES %1(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::vehicles))
        };
        return tableConstraints;
    }

    static auto title()
    {
        return tr("Repair registration card");
    }

    static const auto & displayOptions()
    {
        //TODO: may be should return array by coping to make possible dynamic translate
        //using UserInputTypes = RegCardDialogImpl::UserInputTypes;
        using DisplayOption = QPair<QString, UserInputTypes>;

        static const std::array displayOptions
        {
            DisplayOption{tr("Id"),                 UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Vehicle"),            UserInputTypes::SimpleInput}, //TODO
            DisplayOption{tr("Mileage"),            UserInputTypes::SimpleInput},
            DisplayOption{tr("Description"),        UserInputTypes::MultilineInput},
            DisplayOption{tr("Created"),            UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Modified"),           UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Photo Attachments"),  UserInputTypes::PhotoAttachments}
        };

        static_assert(displayOptions.size() == utils::getStructFiledsCount<RepairRegCard>());
        return displayOptions;
    }
};


struct VehicleType
{
    BOOST_HANA_DEFINE_STRUCT(VehicleType,
        (quint64,      id),
        (QString,      name),
        (quint16,      preset)
    );

    static auto table()
    {
        return TablesBase::Tables::vehicles_types;
    }

    static const auto & columnsConstraints()
    {
        static const QStringList columnsConstraints
        {
            "PRIMARY KEY AUTOINCREMENT",
            "NOT NULL DEFAULT 0"
        };
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        static const QStringList tableConstraints
        {
            "CHECK(preset = 0 OR preset = 1)"
        };
        return tableConstraints;
    }
};

struct OwnerView
{
    Q_DECLARE_TR_FUNCTIONS(OwnerView)

public:
    BOOST_HANA_DEFINE_STRUCT(OwnerView,
        (quint64,      id),
        (QString,      name),
        (QString,      phone),
        (QString,      address),
        (quint64,      attachmentsCount),
        (quint64,      vehiclesCount),
        (quint64,      repairsCount),
        (QString,      dtsCreated),
        (QString,      dtsUpdated)
    );

    static auto columnsNames()
    {
        static const std::array columnsNames{
            tr("Id"),
            tr("Name"),
            tr("Phone"),
            tr("Address"),
            tr("Total attachments"),
            tr("Total vehicles"),
            tr("Total repairs"),
            tr("Created"),
            tr("Modified")
        };
        static_assert(columnsNames.size() == utils::getStructFiledsCount<OwnerView>());
        return columnsNames;
    }
};


struct VehicleView
{
    Q_DECLARE_TR_FUNCTIONS(VehicleView)

public:
    BOOST_HANA_DEFINE_STRUCT(VehicleView,
        (quint64,      id),
        //TODO
        (QString,      dtsCreated),
        (QString,      dtsUpdated)
    );
};


struct RepairView
{
    Q_DECLARE_TR_FUNCTIONS(RepairView)

public:
    BOOST_HANA_DEFINE_STRUCT(RepairView,
        (quint64,      id),
        //TODO
        (QString,      dtsCreated),
        (QString,      dtsUpdated)
    );
};

}

// Declaration of custom types for using its in qt signal-slots system
Q_DECLARE_METATYPE(arsl::OwnerRegCard);
Q_DECLARE_METATYPE(arsl::VehicleRegCard);
Q_DECLARE_METATYPE(arsl::RepairRegCard);
Q_DECLARE_METATYPE(arsl::VehicleType);
Q_DECLARE_METATYPE(arsl::OwnerView);
Q_DECLARE_METATYPE(arsl::VehicleView);
Q_DECLARE_METATYPE(arsl::RepairView);
Q_DECLARE_METATYPE(arsl::AttachmentItem)
//Q_DECLARE_METATYPE(QVector<arsl::OwnersAttachmentItem>)
Q_DECLARE_METATYPE(arsl::OwnerAttachments)
