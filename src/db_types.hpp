#pragma once
#include <QString>
#include <QtGlobal>
#include <QPair>
#include <boost/hana.hpp>
#include "helpers/utils.hpp"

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
};
using Attachments = QVector<AttachmentItem>;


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
    OwnerRegCard() :
        id(0)
    {}

    BOOST_HANA_DEFINE_STRUCT(OwnerRegCard,
        (quint64,      id),
        (QString,      name),
        (QString,      phone),
        (QString,      address),
        (QString,      description),
        (QString,      dtsCreated),
        (QString,      dtsUpdated),
        (Attachments,  attachments)
    );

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
Q_DECLARE_METATYPE(arsl::OwnerView);
Q_DECLARE_METATYPE(arsl::VehicleView);
Q_DECLARE_METATYPE(arsl::RepairView);
Q_DECLARE_METATYPE(arsl::AttachmentItem)
Q_DECLARE_METATYPE(QVector<arsl::AttachmentItem>)
