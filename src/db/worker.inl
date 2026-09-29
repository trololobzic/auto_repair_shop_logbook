#pragma once

#include "worker.hpp"

namespace arsl
{

inline void DatabaseWorker::onInit()
{
    auto res = this->init([this](auto totalSteps){ emit this->progressStarted(totalSteps); },
                          [this](auto step){ emit this->progressValueChanged(step); });

    emit this->progressFinished();
    emit this->initFinished(std::move(res));

    onViewContentReq<OwnerView>();
    onViewContentReq<VehicleView>();
    onViewContentReq<RepairView>();
    onViewContentReq<VehicleBrandView>();
}

template<class T>
inline void DatabaseWorker::onViewContentReq(Id recommendedSelection)
{
    QVector<T> viewContent;
    if (auto res = getViewContent(viewContent); !res)
    {
        emit this->errorOccured(std::move(res.description()));
    }
    emit viewReadingFinished(std::make_shared<const ViewContent>(std::move(viewContent)), recommendedSelection);
}

inline void DatabaseWorker::onSaveNewItem(RegCardWrapperPtr regCardWrapper)
{
    if (!regCardWrapper)
    {
        return;
    }

    emit this->progressStarted(2);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    auto saveRegCard = [&](auto & regCard)
    {
        if (auto res = this->insertNewRow(regCard); !res)
        {
            emit this->errorOccured(std::move(res.description()));
        }

        emit this->progressValueChanged(1);
        boost::hana::for_each(boost::hana::accessors<std::decay_t<decltype(regCard)>>(), [&](const auto & accessor) {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(decltype(accessor){}));
            auto & fieldRef = boost::hana::second(accessor)(regCard);
            if constexpr (utils::startsWith(fieldName, "_"))
            {
                for (auto & derivedRow : fieldRef)
                {
                    derivedRow.fkId = regCard.id;
                    if (auto res = this->insertNewRow(derivedRow); !res)
                    {
                        emit this->errorOccured(std::move(res.description()));
                    }
                }
            }
        });
    };

    std::visit(saveRegCard, *regCardWrapper);

    std::visit([this](const auto & regCard)
    {
        using RegCardType = std::decay_t<decltype(regCard)>;

        // redraw only the modified table and its parent tables
        if constexpr (std::is_same_v<RegCardType, VehicleBrand>)
        {
            onViewContentReq<VehicleBrand>(regCard.id);
        }
        else if constexpr (std::is_same_v<RegCardType, OwnerRegCard>)
        {
            onViewContentReq<OwnerView>(regCard.id);
        }
        else if constexpr (std::is_same_v<RegCardType, VehicleRegCard>)
        {
            onViewContentReq<OwnerView>();
            onViewContentReq<VehicleView>(regCard.id);
        }
        else if constexpr (std::is_same_v<RegCardType, RepairRegCard>)
        {
            onViewContentReq<OwnerView>();
            onViewContentReq<VehicleView>();
            onViewContentReq<RepairView>(regCard.id);
        }
    }, *regCardWrapper);
}

inline void DatabaseWorker::onSaveEditedItem(RegCardWrapperPtr regCardWrapper)
{
}

inline void DatabaseWorker::onEditItem(RegCardEditReq editReq)
try
{
    emit this->progressStarted(2);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    std::visit([this](const auto & request)
    {
        using ReqType = std::decay_t<decltype(request)>;
        using RegCardType = typename ReqType::RegCard;

        RegCardType regCard{};
        regCard.id = request.id;

        if (const auto res = this->getRowById(regCard); !res)
        {
            throw res;
        }

        emit this->progressValueChanged(1);

        boost::hana::for_each(boost::hana::accessors<RegCardType>(), [&](auto accessor){
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(accessor));
            auto & fieldRef = boost::hana::second(accessor)(regCard);
            if constexpr (utils::startsWith(fieldName, '_'))
            {
                if (const auto res = this->getRowsByFkId(regCard.id, fieldRef); !res)
                {
                    throw res;
                }
            }
        });

        emit regCardReadingFinished(std::make_shared<RegCardWrapper>(std::move(regCard)));
    }, editReq);
}
catch (const utils::BoolWithDescription & res)
{
    emit this->errorOccured(std::move(res.description()));
}

inline void DatabaseWorker::onDeleteItem(RegCardDeleteReq deleteReq)
{
    emit this->progressStarted(1);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    std::visit([this](const auto & request)
    {
        using ReqType = std::decay_t<decltype(request)>;
        using RegCardType = typename ReqType::RegCard;
        this->deleteRow<RegCardType>(request.id);

        if constexpr (std::is_same_v<ReqType, VehicleBrandDeleteReq>)
        {
            onViewContentReq<VehicleBrandView>();
        }
    }, deleteReq);

    onViewContentReq<OwnerView>();
    onViewContentReq<VehicleView>();
    onViewContentReq<RepairView>();
}















#if 0
inline void DatabaseWorker::generateErrorReport()
{
    //TODO
    //qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();

    QString report;

    emit dbError(std::move(report));
}



template<DatabaseWorker::Tables table>
OwnerAttachments DatabaseWorker::getAttachments(quint64 fkId)
{
    OwnerAttachments attachments;
    auto queryString = QString("SELECT * FROM %1 WHERE fk_id=:fk_id;").arg(QVariant::fromValue(table).toString());
    m_query.prepare(queryString);
    m_query.bindValue(":fk_id", fkId);

    if (!m_query.exec())
    {
        //qDebug() << utils::getLastExecutedQuery(m_query) << " " << m_query.lastError().text();
        //TODO: emit error signal
        return attachments;
    }
    while (m_query.next())
    {
        OwnerAttachmentItem attachmentItem;
        attachmentItem.id = m_query.value(m_query.record().indexOf("id")).toUInt();
        attachmentItem.fkId = m_query.value(m_query.record().indexOf("fk_id")).toUInt();
        attachmentItem.fileName = m_query.value(m_query.record().indexOf("file_name")).toString();
        attachmentItem.description = m_query.value(m_query.record().indexOf("description")).toString();
        attachmentItem.data = m_query.value(m_query.record().indexOf("data")).toByteArray();
        attachments.push_back(std::move(attachmentItem));
    }
    return attachments;
}

template<DatabaseWorker::Tables table>
void DatabaseWorker::insertAttachment(const AttachmentItem & attachment)
{
    auto queryString = QString("INSERT INTO %1 (id, fk_id, file_name, description, data) VALUES (null, :fk_id, :file_name, :description, :data);")
        .arg(QVariant::fromValue(table).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":fk_id", attachment.fkId);
    m_query.bindValue(":file_name", attachment.fileName);
    m_query.bindValue(":description", attachment.description);
    m_query.bindValue(":data", attachment.data);

    if (!m_query.exec())
    {
        generateErrorReport();
    }
}

template<DatabaseWorker::Tables table>
void DatabaseWorker::updateAttachment(const AttachmentItem & attachment)
{
    auto queryString = QString("UPDATE %1 SET fk_id=:fk_id, file_name=:file_name, description=:description, data=:data WHERE id=:id;")
        .arg(QVariant::fromValue(Tables::OwnersAttachments).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":id", attachment.id);
    m_query.bindValue(":fk_id", attachment.fkId);
    m_query.bindValue(":file_name", attachment.fileName);
    m_query.bindValue(":description", attachment.description);
    m_query.bindValue(":data", attachment.data);

    if (!m_query.exec())
    {
        generateErrorReport();
    }
}

template<DatabaseWorker::Tables table>
void DatabaseWorker::deleteRowFromTable(quint64 id)
{
    auto queryString = QString("DELETE FROM %1 WHERE id=:id;")
        .arg(QVariant::fromValue(table).toString());

    m_query.prepare(queryString);
    m_query.bindValue(":id", id);
    if (!m_query.exec())
    {
        generateErrorReport();
    }
}

inline void DatabaseWorker::onGetOwnersList()
{
    emit this->ownersListReady(getViewContent<OwnerView>());
}

inline void DatabaseWorker::onSaveNewOwner(arsl::OwnerRegCard owner)
{
    auto step = 0;
    emit this->progressStarted(2 + owner.attachments.size());
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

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
            .arg(QVariant::fromValue(Tables::Owners).toString());

        m_query.prepare(queryString);
        m_query.bindValue(":name", owner.name);
        m_query.bindValue(":phone", owner.phone);
        m_query.bindValue(":address", owner.address);
        m_query.bindValue(":description", owner.description);

        if (!m_query.exec())
        {
            generateErrorReport();
        }
        emit progressValueChanged(++step);
    }

    {
        if (!m_query.exec(QString(R"(select last_insert_rowid();)")))
        {
            generateErrorReport();
        }
        while (m_query.next())
        {
            owner.id = m_query.value(m_query.record().indexOf("last_insert_rowid()")).toUInt() ;
        }
        emit progressValueChanged(++step);
    }

    {
        for (auto & attachment : owner.attachments)
        {
            attachment.fkId = owner.id;
            insertAttachment<Tables::OwnersAttachments>(attachment);
            emit progressValueChanged(++step);
        }
    }

    emit this->ownersListReady(getViewContent<OwnerView>(), owner.id);
}

inline void DatabaseWorker::onSaveEditedOwner(arsl::OwnerRegCard owner)
{
    auto step = 0;
    emit this->progressStarted(5);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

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
            .arg(QVariant::fromValue(Tables::Owners).toString());

        m_query.prepare(queryString);
        m_query.bindValue(":id", owner.id);
        m_query.bindValue(":name", owner.name);
        m_query.bindValue(":phone", owner.phone);
        m_query.bindValue(":address", owner.address);
        m_query.bindValue(":description", owner.description);

        if (!m_query.exec())
        {
            generateErrorReport();
        }
        emit progressValueChanged(++step);
    }

    {
        auto oldAttachments = getAttachments<Tables::OwnersAttachments>(owner.id);
        emit progressValueChanged(++step);

        utils::ContainerComparator comparator(oldAttachments,
            owner.attachments,
            [](const auto & a) { return a.id; },
            [](const auto & a1, const auto & a2) { return utils::compareExceptId(a1, a2); });

        for (auto & attachment : comparator.toInsert())
        {
            attachment.fkId = owner.id;
            insertAttachment<Tables::OwnersAttachments>(attachment);
        }
        emit progressValueChanged(++step);

        for (auto & attachment : comparator.toUpdate())
        {
            attachment.fkId = owner.id;
            updateAttachment<Tables::OwnersAttachments>(attachment);
        }
        emit progressValueChanged(++step);

        for (const auto & id : comparator.toDeleteIds())
        {
            deleteRowFromTable<Tables::OwnersAttachments>(id);
        }
        emit progressValueChanged(++step);
    }

    emit this->ownersListReady(getViewContent<OwnerView>(), owner.id);
}

inline void DatabaseWorker::onGetOwner(quint64 id)
{
    auto step = 0;
    emit this->progressStarted(2);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    OwnerRegCard ownerRegCard;

    auto queryString = QString("SELECT * FROM %1 WHERE id=:id;").arg(QVariant::fromValue(Tables::Owners).toString());
    m_query.prepare(queryString);
    m_query.bindValue(":id", id);

    if (!m_query.exec())
    {
        generateErrorReport();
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
    emit progressValueChanged(++step);

    ownerRegCard.attachments = getAttachments<Tables::OwnersAttachments>(id);
    emit progressValueChanged(++step);
    emit ownerRegCardReady(std::move(ownerRegCard));
}

inline void DatabaseWorker::onDeleteOwner(quint64 id)
{
    auto step = 0;
    emit this->progressStarted(1);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    deleteRowFromTable<Tables::Owners>(id);
    emit progressValueChanged(++step);

    emit this->ownersListReady(getViewContent<OwnerView>());
}
#endif


}