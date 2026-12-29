#pragma once
#include <QString>
#include <QVector>
#include <QtGlobal>
#include <QPair>
#include <QtSql/QtSql>

#include <variant>
#include <memory>
#include <array>

#include <boost/hana.hpp>

#include "common/hana_helpers.hpp"
#include "common/utils.hpp"

#include "tables_base.hpp"

namespace arsl
{

using Size = quint64;
using Id = Size;

struct DatabaseInfo
{
    QString path;
    Size size;
    QString driverVer;
    Size userVer;
    QString journalMode;
    Size cacheSize;
};

struct ChoiceItem
{
    using Variants = QVector<QPair<Size, QString>>;

    ChoiceItem() = default;
    ChoiceItem(Size choice) :
        choice(choice)
    {}

    operator Size() const
    {
        return choice;
    }

    Size choice{};
    Variants variants;
};


struct AttachmentItemBase
{
    BOOST_HANA_DEFINE_STRUCT(AttachmentItemBase,
        (Id,           id),
        (Id,           fkId),
        (QString,      fileName),
        (QString,      description),
        (QByteArray,   data)
    );

    friend bool operator==(const AttachmentItemBase & lhs, const AttachmentItemBase & rhs)
    {
        // Avoid `boost::hana::members(lhs) == boost::hana::members(rhs)`: triggers MSVC C2446 in hana::eval_if for runtime-bool tuple elements
        return utils::compare(lhs, rhs);
    }

    friend bool operator!=(const AttachmentItemBase & lhs, const AttachmentItemBase & rhs)
    {
        return !(lhs == rhs);
    }
};

template <TablesBase::Tables TableType, TablesBase::Tables ForeignTableType>
struct AttachmentItem : public AttachmentItemBase
{
    static auto table()
    {
        return TableType;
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
        static const auto constraints = QString("FOREIGN KEY(fkId) REFERENCES %2(id) ON DELETE CASCADE").arg(TablesBase::tableName(ForeignTableType));
        return constraints;
    }
};

using OwnerAttachmentItem   = AttachmentItem<TablesBase::Tables::OwnersAttachments, TablesBase::Tables::Owners>;
using VehicleAttachmentItem = AttachmentItem<TablesBase::Tables::VehiclesAttachments, TablesBase::Tables::Vehicles>;
using RepairAttachmentItem  = AttachmentItem<TablesBase::Tables::RepairsAttachments, TablesBase::Tables::Repairs>;
using OwnerAttachments = QVector<OwnerAttachmentItem>;
using VehicleAttachments = QVector<VehicleAttachmentItem>;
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
        ReadOnlyCheckbox,
        Choice,
        PhotoAttachments
    };
    Q_ENUM(UserInputTypes)
};

struct OwnerRegCard : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(OwnerRegCard)

public:
    BOOST_HANA_DEFINE_STRUCT(OwnerRegCard,
        (Id,           id),
        (QString,      name),
        (QString,      phone),
        (QString,      address),
        (QString,      description),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (OwnerAttachments,  _attachments)
    );

    OwnerRegCard() :
        id(0)
    {}

    static auto table()
    {
        return TablesBase::Tables::Owners;
    }

    static const auto columnsConstraints()
    {
        const QStringList columnsConstraints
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

    static const auto displayOptions()
    {
        //return the strings by copying to make possible dynamic translate changing
        using DisplayOption = QPair<QString, UserInputTypes>;
        const std::array displayOptions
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

    friend bool operator==(const OwnerRegCard & lhs, const OwnerRegCard & rhs)
    {
        // impossible compare this struct by boost::hana::members due containing boost::hana::Structs as members
        return utils::compare(lhs, rhs);
    }

    friend bool operator!=(const OwnerRegCard & lhs, const OwnerRegCard & rhs)
    {
        return !(lhs == rhs);
    }
};

struct VehicleRegCard : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(VehicleRegCard)

public:
    BOOST_HANA_DEFINE_STRUCT(VehicleRegCard,
        (Id,           id),
        (ChoiceItem,   ownerId),
        (ChoiceItem,   brandId),
        (QString,      model),
        (QString,      color),
        (QString,      regNumber),
        (QString,      vinNumber),
        (QString,      description),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (VehicleAttachments,  _attachments)
    );

    VehicleRegCard() :
        id(0),
        ownerId(0),
        brandId(0)
    {}

    static auto table()
    {
        return TablesBase::Tables::Vehicles;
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
            QString("FOREIGN KEY(ownerId) REFERENCES %1(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::Owners)),
            QString("FOREIGN KEY(brandId) REFERENCES %1(id) ON DELETE SET NULL").arg(TablesBase::tableName(TablesBase::Tables::VehiclesBrands))
        };
        return tableConstraints;
    }

    static auto title()
    {
        return tr("Vehicle registration card");
    }

    static const auto displayOptions()
    {
        //return the strings by copying to make possible dynamic translate changing
        using DisplayOption = QPair<QString, UserInputTypes>;
        const std::array displayOptions
        {
            DisplayOption{tr("Id"),                 UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Owner"),              UserInputTypes::Choice},
            DisplayOption{tr("Brand"),              UserInputTypes::Choice},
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

    friend bool operator==(const VehicleRegCard & lhs, const VehicleRegCard & rhs)
    {
        // impossible compare this struct by boost::hana::members due containing boost::hana::Structs as members
        return utils::compare(lhs, rhs);
    }

    friend bool operator!=(const VehicleRegCard & lhs, const VehicleRegCard & rhs)
    {
        return !(lhs == rhs);
    }
};

struct RepairRegCard : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(RepairRegCard)

public:
    BOOST_HANA_DEFINE_STRUCT(RepairRegCard,
        (Id,           id),
        (ChoiceItem,   vehicleId),
        (Size,         mileage),
        (QString,      shortDescription),
        (QString,      fullDescription),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (RepairAttachments,  _attachments)
    );

    RepairRegCard() :
        id(0),
        vehicleId(0),
        mileage(0)
    {}

    static auto table()
    {
        return TablesBase::Tables::Repairs;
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
            QString("FOREIGN KEY(vehicleId) REFERENCES %1(id) ON DELETE CASCADE").arg(TablesBase::tableName(TablesBase::Tables::Vehicles))
        };
        return tableConstraints;
    }

    static auto title()
    {
        return tr("Repair registration card");
    }

    static const auto displayOptions()
    {
        //return the strings by copying to make possible dynamic translate changing
        using DisplayOption = QPair<QString, UserInputTypes>;
        const std::array displayOptions
        {
            DisplayOption{tr("Id"),                 UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Vehicle"),            UserInputTypes::Choice},
            DisplayOption{tr("Mileage"),            UserInputTypes::SimpleInput},
            DisplayOption{tr("Short description"),  UserInputTypes::SimpleInput},
            DisplayOption{tr("Full description"),   UserInputTypes::MultilineInput},
            DisplayOption{tr("Created"),            UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Modified"),           UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Photo Attachments"),  UserInputTypes::PhotoAttachments}
        };

        static_assert(displayOptions.size() == utils::getStructFiledsCount<RepairRegCard>());
        return displayOptions;
    }

    friend bool operator==(const RepairRegCard & lhs, const RepairRegCard & rhs)
    {
        // impossible compare this struct by boost::hana::members due containing boost::hana::Structs as members
        return utils::compare(lhs, rhs);
    }

    friend bool operator!=(const RepairRegCard & lhs, const RepairRegCard & rhs)
    {
        return !(lhs == rhs);
    }
};

struct VehicleBrand : public RegCardBase
{
    Q_DECLARE_TR_FUNCTIONS(VehicleBrand)

public:
    BOOST_HANA_DEFINE_STRUCT(VehicleBrand,
        (Id,           id),
        (QString,      name),
        (bool,         userType)
    );

    VehicleBrand() :
        id(0),
        userType(false)
    {}

    static auto table()
    {
        return TablesBase::Tables::VehiclesBrands;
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
            "CHECK(userType = 0 OR userType = 1)"
        };
        return tableConstraints;
    }

    static auto title()
    {
        return tr("Vehicle brand registration card");
    }

    static const auto displayOptions()
    {
        //return the strings by copying to make possible dynamic translate changing
        using DisplayOption = QPair<QString, UserInputTypes>;
        const std::array displayOptions
        {
            DisplayOption{tr("Id"),                 UserInputTypes::ReadOnlySimpleView},
            DisplayOption{tr("Name"),               UserInputTypes::SimpleInput},
            DisplayOption{tr("User type"),          UserInputTypes::ReadOnlyCheckbox}
        };

        static_assert(displayOptions.size() == utils::getStructFiledsCount<VehicleBrand>());
        return displayOptions;
    }

    static auto columnsNames()
    {
        static const std::array columnsNames
        {
            tr("Id"),
            tr("Name"),
            tr("User type")
        };
        static_assert(columnsNames.size() == utils::getStructFiledsCount<VehicleBrand>());
        return columnsNames;
    }

    constexpr static auto servicesColumns()
    {
        return 1;
    }

    friend bool operator==(const VehicleBrand & lhs, const VehicleBrand & rhs)
    {
        // Avoid `boost::hana::members(lhs) == boost::hana::members(rhs)`: triggers MSVC C2446 in hana::eval_if for runtime-bool tuple elements
        return utils::compare(lhs, rhs);
    }

    friend bool operator!=(const VehicleBrand & lhs, const VehicleBrand & rhs)
    {
        return !(lhs == rhs);
    }
};
using VehicleBrandView = VehicleBrand;

struct OwnerView
{
    Q_DECLARE_TR_FUNCTIONS(OwnerView)

public:
    BOOST_HANA_DEFINE_STRUCT(OwnerView,
        (Id,           id),
        (QString,      name),
        (QString,      phone),
        (QString,      address),
        (Size,         attachmentsCount),
        (Size,         vehiclesCount),
        (Size,         repairsCount),
        (QString,      dtsCreated),
        (QString,      dtsUpdated)
    );

    static auto table()
    {
        return TablesBase::Views::OwnersView;
    }

    static const auto & columnsConstraints()
    {
        static const std::array columnsConstraints
        {
            QString("o.%1").arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id")))),
            QString("o.%1").arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("name")))),
            QString("o.%1").arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("phone")))),
            QString("o.%1").arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("address")))),
            QString("(SELECT COUNT(*) FROM %1 AS oa WHERE oa.%2 = o.%3)")
                .arg(TablesBase::tableName(OwnerAttachmentItem::table()))                                       //1
                .arg(utils::toQString(utils::ensureFieldName<OwnerAttachmentItem>(BOOST_HANA_STRING("fkId"))))  //2
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id")))),          //3

            QString("(SELECT COUNT(*) FROM %1 AS v WHERE v.%2 = o.%3)")
                .arg(TablesBase::tableName(VehicleRegCard::table()))                                            //1
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("ownerId"))))    //2
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id")))),          //3

             QString("(SELECT COUNT(*) FROM %1 AS r WHERE r.%2 IN (SELECT v2.%3 FROM %4 AS v2 WHERE v2.%5 = o.%6))")
                .arg(TablesBase::tableName(RepairRegCard::table()))                                             //1
                .arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("vehicleId"))))   //2
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id"))))         //3
                .arg(TablesBase::tableName(VehicleRegCard::table()))                                            //4
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("ownerId"))))    //5
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id")))),          //6

            QString("o.%1").arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("dtsCreated")))),
            QString("o.%1").arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("dtsUpdated")))),
        };
        static_assert(columnsConstraints.size() == utils::getStructFiledsCount<OwnerView>());
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        const static auto tableConstraint = QString("%1 AS o").arg(TablesBase::tableName(OwnerRegCard::table()));
        return tableConstraint;
    }

    static auto columnsNames()
    {
        const std::array columnsNames
        {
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

    constexpr static auto servicesColumns()
    {
        return 1;
    }
};

struct VehicleView
{
    Q_DECLARE_TR_FUNCTIONS(VehicleView)

public:
    BOOST_HANA_DEFINE_STRUCT(VehicleView,
        (Id,           id),
        (Id,           ownerId),
        (QString,      brand),
        (QString,      model),
        (QString,      color),
        (QString,      regNumber),
        (QString,      ownerInfo),
        (Size,         attachmentsCount),
        (Size,         repairsCount),
        (QString,      dtsCreated),
        (QString,      dtsUpdated)
    );

    static auto table()
    {
        return TablesBase::Views::VehiclesView;
    }

    static const auto & columnsConstraints()
    {
        static const std::array columnsConstraints
        {
            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id")))),
            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("ownerId")))),
            QString("(SELECT vb.%1 FROM %2 AS vb WHERE vb.%3 = v.%4)")
                .arg(utils::toQString(utils::ensureFieldName<VehicleBrand>(BOOST_HANA_STRING("name"))))         //1
                .arg(TablesBase::tableName(VehicleBrand::table()))                                              //2
                .arg(utils::toQString(utils::ensureFieldName<VehicleBrand>(BOOST_HANA_STRING("id"))))           //3
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("brandId")))),   //4

            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("model")))),
            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("color")))),
            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("regNumber")))),
            QString("(SELECT o.%1 || ' ' || o.%2 || ' ' FROM %3 AS o WHERE o.%4 = v.%5)")
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("name"))))         //1
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("phone"))))        //2
                .arg(TablesBase::tableName(OwnerRegCard::table()))                                              //3
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id"))))           //4
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("ownerId")))),   //5

            QString("(SELECT COUNT(*) FROM %1 AS va WHERE va.%2 = v.%3)")
                .arg(TablesBase::tableName(VehicleAttachmentItem::table()))                                     //1
                .arg(utils::toQString(utils::ensureFieldName<VehicleAttachmentItem>(BOOST_HANA_STRING("fkId"))))//2
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id")))),        //3

            QString("(SELECT COUNT(*) FROM %1 AS r WHERE r.%2 = v.%3)")
                .arg(TablesBase::tableName(RepairRegCard::table()))                                             //1
                .arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("vehicleId"))))   //2
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id")))),        //3

            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("dtsCreated")))),
            QString("v.%1").arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("dtsUpdated")))),
        };
        static_assert(columnsConstraints.size() == utils::getStructFiledsCount<VehicleView>());
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        const static auto tableConstraint = QString("%1 AS v").arg(TablesBase::tableName(VehicleRegCard::table()));
        return tableConstraint;
    }

    static auto columnsNames()
    {
        const std::array columnsNames
        {
            tr("Id"),
            tr("Owner id"),
            tr("Brand"),
            tr("Model"),
            tr("Color"),
            tr("Registration number"),
            tr("Owner"),
            tr("Total attachments"),
            tr("Total repairs"),
            tr("Created"),
            tr("Modified")
        };
        static_assert(columnsNames.size() == utils::getStructFiledsCount<VehicleView>());
        return columnsNames;
    }

    constexpr static auto servicesColumns()
    {
        return 2;
    }
};

struct RepairView
{
    Q_DECLARE_TR_FUNCTIONS(RepairView)

public:
    BOOST_HANA_DEFINE_STRUCT(RepairView,
        (Id,           id),
        (Id,           vehicleId),
        (Id,           ownerId),
        (QString,      vehicleInfo),
        (QString,      ownerInfo),
        (QString,      mileage),
        (QString,      shortDescription),
        (Size,         attachmentsCount),
        (QString,      dtsCreated),
        (QString,      dtsUpdated)
    );

    static auto table()
    {
        return TablesBase::Views::RepairsView;
    }

    static const auto & columnsConstraints()
    {
        static const std::array columnsConstraints
        {
            QString("r.%1").arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("id")))),
            QString("r.%1").arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("vehicleId")))),
            QString("(SELECT o.%1 FROM %2 AS o WHERE o.%3 = (SELECT v2.%4 FROM %5 AS v2 WHERE v2.%6 = r.%7))")
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id"))))           //1
                .arg(TablesBase::tableName(OwnerRegCard::table()))                                              //2
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id"))))           //3
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("ownerId"))))    //4
                .arg(TablesBase::tableName(VehicleRegCard::table()))                                            //5
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id"))))         //6
                .arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("vehicleId")))),  //7

            QString("(SELECT (SELECT vb.%1 FROM %2 AS vb WHERE vb.id = v.%3) || ' ' || v.%4 || ' ' || v.%5 || ' ' || v.%6 FROM %7 AS v WHERE v.%8 = r.%9)")
                .arg(utils::toQString(utils::ensureFieldName<VehicleBrand>(BOOST_HANA_STRING("name"))))         //1
                .arg(TablesBase::tableName(VehicleBrand::table()))                                              //2
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("brandId"))))    //3
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("model"))))      //4
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("color"))))      //5
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("regNumber"))))  //6
                .arg(TablesBase::tableName(VehicleRegCard::table()))                                            //7
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id"))))         //8
                .arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("vehicleId")))),  //9

            QString("(SELECT o.%1 || ' ' || o.%2 || ' ' FROM %3 AS o WHERE o.%4 = (SELECT v2.%5 FROM %6 AS v2 WHERE v2.%7 = r.%8))")
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("name"))))         //1
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("phone"))))        //2
                .arg(TablesBase::tableName(OwnerRegCard::table()))                                              //3
                .arg(utils::toQString(utils::ensureFieldName<OwnerRegCard>(BOOST_HANA_STRING("id"))))           //4
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("ownerId"))))    //5
                .arg(TablesBase::tableName(VehicleRegCard::table()))                                            //6
                .arg(utils::toQString(utils::ensureFieldName<VehicleRegCard>(BOOST_HANA_STRING("id"))))         //7
                .arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("vehicleId")))),  //8

            QString("r.%1").arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("mileage")))),
            QString("r.%1").arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("shortDescription")))),
            QString("(SELECT COUNT(*) FROM %1 AS ra WHERE ra.%2 = r.%3)")
                .arg(TablesBase::tableName(RepairAttachmentItem::table()))                                      //1
                .arg(utils::toQString(utils::ensureFieldName<RepairAttachmentItem>(BOOST_HANA_STRING("fkId")))) //2
                .arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("id")))),         //3

            QString("r.%1").arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("dtsCreated")))),
            QString("r.%1").arg(utils::toQString(utils::ensureFieldName<RepairRegCard>(BOOST_HANA_STRING("dtsUpdated")))),
        };
        static_assert(columnsConstraints.size() == utils::getStructFiledsCount<RepairView>());
        return columnsConstraints;
    }

    static const auto & tableConstraints()
    {
        const static auto tableConstraint = QString("%1 AS r").arg(TablesBase::tableName(RepairRegCard::table()));
        return tableConstraint;
    }

    static auto columnsNames()
    {
        const std::array columnsNames
        {
            tr("Id"),
            tr("Vehicle id"),
            tr("Owner id"),
            tr("Vehicle"),
            tr("Owner"),
            tr("Mileage"),
            tr("Description"),
            tr("Total attachments"),
            tr("Created"),
            tr("Modified")
        };
        static_assert(columnsNames.size() == utils::getStructFiledsCount<RepairView>());
        return columnsNames;
    }

    constexpr static auto servicesColumns()
    {
        return 3;
    }
};

template<typename TRegCard>
struct RegCardEditReqBase
{
    using RegCard = TRegCard;
    Id id;
};
using OwnerRegCardEditReq = RegCardEditReqBase<OwnerRegCard>;
using VehicleRegCardEditReq = RegCardEditReqBase<VehicleRegCard>;
using RepairRegCardEditReq = RegCardEditReqBase<RepairRegCard>;
using VehicleBrandEditReq = RegCardEditReqBase<VehicleBrand>;

template<typename TRegCard>
struct RegCardDeleteReqBase
{
    using RegCard = TRegCard;
    Id id;
};
using OwnerRegCardDeleteReq = RegCardDeleteReqBase<OwnerRegCard>;
using VehicleRegCardDeleteReq = RegCardDeleteReqBase<VehicleRegCard>;
using RepairRegCardDeleteReq = RegCardDeleteReqBase<RepairRegCard>;
using VehicleBrandDeleteReq = RegCardDeleteReqBase<VehicleBrand>;


using RegCardWrapper = std::variant<OwnerRegCard, VehicleRegCard, RepairRegCard, VehicleBrand>;
using RegCardWrapperPtr = std::shared_ptr<RegCardWrapper>;
using RegCardEditReq = std::variant<OwnerRegCardEditReq, VehicleRegCardEditReq, RepairRegCardEditReq, VehicleBrandEditReq>;
using RegCardDeleteReq = std::variant<OwnerRegCardDeleteReq, VehicleRegCardDeleteReq, RepairRegCardDeleteReq, VehicleBrandDeleteReq>;
using ViewContent = std::variant<QVector<OwnerView>, QVector<VehicleView>, QVector<RepairView>, QVector<VehicleBrandView>>;
using ViewContentPtr = std::shared_ptr<const ViewContent>;

}

// Declaration of custom types for using its in qt signal-slots system
Q_DECLARE_METATYPE(arsl::ChoiceItem)
Q_DECLARE_METATYPE(arsl::RegCardWrapperPtr)
Q_DECLARE_METATYPE(arsl::RegCardEditReq)
Q_DECLARE_METATYPE(arsl::RegCardDeleteReq)
Q_DECLARE_METATYPE(arsl::OwnerAttachments)
Q_DECLARE_METATYPE(arsl::VehicleAttachments)
Q_DECLARE_METATYPE(arsl::RepairAttachments)
Q_DECLARE_METATYPE(arsl::ViewContentPtr)
