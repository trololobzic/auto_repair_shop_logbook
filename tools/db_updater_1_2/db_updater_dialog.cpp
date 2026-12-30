#include <QtDebug>
#include <QFileDialog>
#include <QFile>
#include <QScopeGuard>
#include <QRegularExpression>

#include <boost/range/irange.hpp>

#include "db_updater_dialog.hpp"
#include "merge_dialog.hpp"
#include "ui_db_updater_dialog.h"
#include "widgets/modals.hpp"

namespace arsl_db_updater_1_2
{

DbUpdaterDialog::DbUpdaterDialog(QWidget * parent)
    : QMainWindow(parent)
    , m_ui(new Ui::DbUpdaterDialog)
{
    m_ui->setupUi(this);

    m_ui->pushButtonStart->setEnabled(false);

    auto checkInputs = [this]()
    {
        bool isFirstFilled = !m_ui->lineEditInput->text().trimmed().isEmpty();
        bool isSecondFilled = !m_ui->lineEditOutput->text().trimmed().isEmpty();

        m_ui->pushButtonStart->setEnabled(isFirstFilled && isSecondFilled);
    };

    connect(m_ui->lineEditInput, &QLineEdit::textChanged, this, checkInputs);
    connect(m_ui->lineEditOutput, &QLineEdit::textChanged, this, checkInputs);
}

DbUpdaterDialog::~DbUpdaterDialog()
{
    delete m_ui;
}

void DbUpdaterDialog::on_toolButtonInput_clicked()
{
    auto filePath = QFileDialog::getOpenFileName(this, tr("Open db file"), QDir::currentPath(), tr("All Files (*)"));
    if (!filePath.isEmpty())
    {
        m_ui->lineEditInput->setText(filePath);
    }
}

void DbUpdaterDialog::on_toolButtonOutput_clicked()
{
    auto filePath = QFileDialog::getSaveFileName(this, tr("Save db file"), QDir::currentPath() + "/arsl.db", tr("All Files (*)"));
    if (!filePath.isEmpty())
    {
        m_ui->lineEditOutput->setText(filePath);
    }
}

void DbUpdaterDialog::on_pushButtonStart_clicked()
{
    m_ui->pushButtonStart->setEnabled(false);
    m_ui->lineEditInput->setEnabled(false);
    m_ui->lineEditOutput->setEnabled(false);
    m_ui->toolButtonInput->setEnabled(false);
    m_ui->toolButtonOutput->setEnabled(false);
    m_ui->plainTextEdit->setEnabled(false);

    auto scopeGuard = qScopeGuard([this]{
        m_ui->pushButtonStart->setEnabled(true);
        m_ui->lineEditInput->setEnabled(true);
        m_ui->lineEditOutput->setEnabled(true);
        m_ui->toolButtonInput->setEnabled(true);
        m_ui->toolButtonOutput->setEnabled(true);
        m_ui->plainTextEdit->setEnabled(true);
     });

    updateDb();
}

void DbUpdaterDialog::log(const QString & text)
{
    m_ui->plainTextEdit->insertPlainText(text + "\n");
    QCoreApplication::processEvents();
}

void DbUpdaterDialog::updateDb()
{
    QFile input(m_ui->lineEditInput->text());
    QFile output(m_ui->lineEditOutput->text());

    if (!input.exists() || !input.size())
    {
        arsl::Modals::critical("Error", "Input file does not exist", this);
        return;
    }

    if (output.exists())
    {
        arsl::Modals::critical("Error", "Output file already exists", this);
        return;
    }

    if (bool res = readOldTypes() && fillNewTypes() && mergeSimilarOwners() && writeNewTypes(); res)
    {
        log("Done");
    }
}

bool DbUpdaterDialog::readOldTypes()
{
    m_oldCars.clear();
    m_oldCarTypes.clear();
    m_oldAttachments.clear();
    m_oldRepairs.clear();

    log("Open input db");

    arsl::SqliteBase oldDb(m_ui->lineEditInput->text(), "Old db");
    if (auto res = oldDb.open(); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }

    log("Check db version");

    if (auto res = oldDb.checkDbVersion(0); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }

    if (auto res = oldDb.getViewContent(m_oldCars); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }
    log(QString("Found %1 cars").arg(m_oldCars.size()));

    if (auto res = oldDb.getViewContent(m_oldCarTypes); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }
    log(QString("Found %1 cars types").arg(m_oldCarTypes.size()));

    if (auto res = oldDb.getViewContent(m_oldRepairs); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }
    log(QString("Found %1 repairs").arg(m_oldRepairs.size()));

    if (auto res = oldDb.getViewContent(m_oldAttachments); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }
    log(QString("Found %1 photoes").arg(m_oldAttachments.size()));

    return true;
}

bool DbUpdaterDialog::fillNewTypes()
{
    m_owners.clear();
    m_vehicles.clear();
    m_repairs.clear();
    m_vehicleBrands.clear();
    m_repairAttachments.clear();

    log("Fill owners and vehicles");
    arsl::Id ownerId = 1;
    for (const auto & oldCar : m_oldCars)
    {
        arsl::OwnerRegCard owner;
        owner.id = ownerId++;
        owner.name = std::move(oldCar.owner_name);
        owner.phone = normalizePhone(oldCar.owner_phone);
        owner.dtsCreated = oldCar.dts_create;
        owner.dtsUpdated = oldCar.dts_update;

        arsl::VehicleRegCard vehicle;
        vehicle.id = oldCar.id;
        vehicle.ownerId = owner.id;
        vehicle.brandId = oldCar.type;
        vehicle.model = std::move(oldCar.model);
        vehicle.color = std::move(oldCar.color);
        vehicle.regNumber = std::move(oldCar.govnumber);
        vehicle.vinNumber = std::move(oldCar.vin);
        vehicle.description = std::move(oldCar.desc);
        vehicle.dtsCreated = std::move(oldCar.dts_create);
        vehicle.dtsUpdated = std::move(oldCar.dts_update);

        m_owners.push_back(std::move(owner));
        m_vehicles.push_back(std::move(vehicle));
    }
    m_oldCars.clear();

    log("Fill repairs");
    for (const auto & oldRepair : m_oldRepairs)
    {
        arsl::RepairRegCard repair;
        repair.id = oldRepair.id;
        repair.vehicleId = oldRepair.carId;
        repair.mileage = parseMileage(oldRepair.desc);
        repair.shortDescription = std::move(oldRepair.header);
        repair.fullDescription = std::move(oldRepair.desc);
        repair.dtsCreated = std::move(oldRepair.dts_create);
        repair.dtsUpdated = std::move(oldRepair.dts_update);
        m_repairs.push_back(std::move(repair));
    }
    m_oldRepairs.clear();

    log("Fill vehicles brands");
    for (const auto & oldType : m_oldCarTypes)
    {
        arsl::VehicleBrand brand;
        brand.id = oldType.id;
        brand.name = std::move(oldType.name);
        brand.userType = oldType.editable;
        m_vehicleBrands.push_back(std::move(brand));
    }
    m_oldCars.clear();

    log("Fill owner attachments");
    for (const auto & oldAttachment : m_oldAttachments)
    {
        arsl::RepairAttachmentItem attachmentItem;
        attachmentItem.id = oldAttachment.id;
        attachmentItem.fkId = oldAttachment.repairId;
        attachmentItem.fileName = "";
        attachmentItem.description = std::move(oldAttachment.desc);
        attachmentItem.data = std::move(oldAttachment.data);
        m_repairAttachments.push_back(std::move(attachmentItem));
    }
    m_oldAttachments.clear();

    return true;
}

bool DbUpdaterDialog::mergeSimilarOwners()
{
    m_skipOwnerIds.clear();

    log("Search similar owners");

    for (const auto i : boost::irange(0, m_owners.size()))
    {
        if (m_owners[i].phone.isEmpty())
        {
            continue;
        }

        for (const auto j : boost::irange(0, m_owners.size()))
        {
            if (i == j || skipOwnerIds(m_owners[i].id, m_owners[j].id))
            {
                continue;
            }

            if (m_owners[j].phone.isEmpty())
            {
                continue;
            }

            if (m_owners[i].phone.contains(m_owners[j].phone) || m_owners[j].phone.contains(m_owners[i].phone))
            {
                tryToMergeOwners(m_owners[i].id, m_owners[j].id);
                //qDebug() << "Owner " << m_owners[i].name << " (" << m_owners[i].phone << ") looks similar to owner " << m_owners[j].name << " (" << m_owners[j].phone << ")";
            }
        }
    }

    clearMergedOwners();

    for (const auto i : boost::irange(0, m_owners.size()))
    {
        if (m_owners[i].phone.isEmpty())
        {
            continue;
        }

        for (const auto j : boost::irange(0, m_owners.size()))
        {
            if (i == j || skipOwnerIds(m_owners[i].id, m_owners[j].id))
            {
                continue;
            }

            if (m_owners[j].phone.isEmpty())
            {
                continue;
            }

            if (m_owners[i].phone.contains(m_owners[j].phone) || m_owners[j].phone.contains(m_owners[i].phone))
            {
                manualMergeOwners(m_owners[i].id, m_owners[j].id);
            }
        }
    }

    clearMergedOwners();
    return true;
}

bool DbUpdaterDialog::writeNewTypes()
{
    arsl::SqliteBase newDb(m_ui->lineEditOutput->text(), "New db");
    if (auto res = newDb.init([](int){}, [](int){}, false); !res)
    {
        arsl::Modals::critical("Error", res.description(), this);
        return false;
    }

    log(QString("Write vehicle brands: %1").arg(m_vehicleBrands.size()));
    for (const auto & regCard : m_vehicleBrands)
    {
        newDb.insertNewRowAsIs(regCard);
    }

    log(QString("Write owners: %1").arg(m_owners.size()));
    for (const auto & regCard : m_owners)
    {
        newDb.insertNewRowAsIs(regCard);
    }

    log(QString("Write vehicles: %1").arg(m_vehicles.size()));
    for (const auto & regCard : m_vehicles)
    {
        newDb.insertNewRowAsIs(regCard);
    }

    log(QString("Write repairs: %1").arg(m_repairs.size()));
    for (const auto & regCard : m_repairs)
    {
        newDb.insertNewRowAsIs(regCard);
    }

    log(QString("Write attachments: %1").arg(m_repairAttachments.size()));
    for (const auto & regCard : m_repairAttachments)
    {
        newDb.insertNewRowAsIs(regCard);
    }

    return true;
}

bool DbUpdaterDialog::skipOwnerIds(arsl::Id id1, arsl::Id id2)
{
    QPair<arsl::Id, arsl::Id> firstVariant(id1, id2);
    QPair<arsl::Id, arsl::Id> secondVariant(id2, id1);

    for (const auto & pair : m_skipOwnerIds)
    {
        if (pair == firstVariant || pair == secondVariant)
        {
            return true;
        }
    }

    return false;
}

arsl::Size DbUpdaterDialog::parseMileage(const QString & text)
{
    static const QRegularExpression regex(
        //R"(пробег[\s\p{P}]*(\d+(?:\s+\d+)*))",
        R"(\bпробег(?:[^\S\r\n]|\p{P})*(?!\d*\.)(\d+(?:[^\S\r\n]+\d+)*))",
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption
    );
    static const QRegularExpression spacesRegex(R"(\s+)");

    QRegularExpressionMatch match = regex.match(text);

    if (match.hasMatch()) {
        QString rawNumber = match.captured(1);
        rawNumber.remove(spacesRegex);
        return rawNumber.toInt();
    }

    return 0;
}

QString DbUpdaterDialog::normalizePhone(const QString & input)
{
    static const QRegularExpression separator("[,;]");
    const QStringList rawPhones = input.split(separator);
    QStringList normalizedList;

    for (const QString & raw : rawPhones)
    {
        QString digits;
        digits.reserve(raw.size());

        for (const QChar & ch : raw)
        {
            if (ch.isDigit())
            {
                digits.append(ch);
            }
        }

        if (digits.length() == 11 && (digits.startsWith('7') || digits.startsWith('8')))
        {
            digits[0] = '7';
            normalizedList.append("+" + digits);
        }
        else if (digits.length() == 10)
        {
            normalizedList.append("+7" + digits);
        }
        else if (!digits.isEmpty())
        {
            normalizedList.append(digits);
        }
    }

    return normalizedList.join(", ");
}

bool DbUpdaterDialog::compareStringsNormalized(const QString & str1, const QString & str2)
{
    static const QRegularExpression punctRegex(
        QStringLiteral("\\p{P}"),
        QRegularExpression::UseUnicodePropertiesOption
    );

    auto normalize = [](const QString & s) -> QString
    {
        QString result = s;
        result.replace(punctRegex, QStringLiteral(" "));
        return result.simplified();
    };

    return QString::compare(normalize(str1), normalize(str2), Qt::CaseInsensitive) == 0;
}

void DbUpdaterDialog::tryToMergeOwners(arsl::Id to, arsl::Id from)
{
    auto fromIt = std::find_if(m_owners.begin(), m_owners.end(), [from](const auto & owner){
        return owner.id == from;
    });

    auto toIt = std::find_if(m_owners.begin(), m_owners.end(), [to](const auto & owner){
        return owner.id == to;
    });

    if (fromIt == m_owners.end() || toIt == m_owners.end())
    {
        return;
    }

    if (compareStringsNormalized(fromIt->name, toIt->name) && compareStringsNormalized(fromIt->phone, toIt->phone))
    {
        log(QString("Auto merge owners \"%1\" (%2) and \"%3\" (%4)").arg(fromIt->name).arg(fromIt->phone).arg(toIt->name).arg(toIt->phone));

        for (auto & vehicle : m_vehicles)
        {
            if (vehicle.ownerId == fromIt->id)
            {
                vehicle.ownerId = toIt->id;
            }
        }

        fromIt->id = 0;
        fromIt->name.clear();
        fromIt->phone.clear();
    }
}

void DbUpdaterDialog::manualMergeOwners(arsl::Id to, arsl::Id from)
{
    auto fromIt = std::find_if(m_owners.begin(), m_owners.end(), [from](const auto & owner){
        return owner.id == from;
    });

    auto toIt = std::find_if(m_owners.begin(), m_owners.end(), [to](const auto & owner){
        return owner.id == to;
    });

    if (fromIt == m_owners.end() || toIt == m_owners.end())
    {
        return;
    }

    auto question = QString("Owners:\n\"%1\" (%2)\nand\n\"%3\" (%4)\nlook similar. Merge?").
        arg(fromIt->name).arg(fromIt->phone).arg(toIt->name).arg(toIt->phone);

    if (arsl::Modals::question<arsl::Modals::AnswerOptions::No, arsl::Modals::AnswerOptions::Yes>("Merge", question, this) ==
            arsl::Modals::AnswerOptions::Yes)
    {
        MergeDialog mergeDialog(*toIt, *fromIt, this);
        if (mergeDialog.exec() == QDialog::Accepted)
        {
            *toIt = mergeDialog.get();

            for (auto & vehicle : m_vehicles)
            {
                if (vehicle.ownerId == fromIt->id)
                {
                    vehicle.ownerId = toIt->id;
                }
            }

            fromIt->id = 0;
            fromIt->name.clear();
            fromIt->phone.clear();
        }
        else
        {
            m_skipOwnerIds.push_back({toIt->id, fromIt->id});
        }
    }
    else
    {
        m_skipOwnerIds.push_back({toIt->id, fromIt->id});
    }
}

void DbUpdaterDialog::clearMergedOwners()
{
    int i = 0;
    while (i < m_owners.size())
    {
        if (m_owners[i].id == 0)
        {
            m_owners.remove(i);
            continue;
        }
        i++;
    }
}

}
