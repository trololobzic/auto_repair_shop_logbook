#include <QScopeGuard>
#include <QFile>
#include <QDir>

#include "worker.hpp"

namespace arsl
{

void DatabaseWorker::onStart()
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

void DatabaseWorker::onSaveNewItem(RegCardWrapperPtr regCardWrapper)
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

        onRegCardUpdated(regCard);
    };

    std::visit(saveRegCard, *regCardWrapper);
}

void DatabaseWorker::onSaveEditedItem(RegCardWrapperPtr regCardWrapper)
try
{
    if (!regCardWrapper)
    {
        return;
    }

    emit this->progressStarted(6);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    auto saveRegCard = [&](auto & regCard)
    {
        if (auto res = this->updateRow(regCard); !res)
        {
            throw res;
        }
        emit this->progressValueChanged(1);

        boost::hana::for_each(boost::hana::accessors<std::decay_t<decltype(regCard)>>(), [&](const auto & accessor) {
            constexpr std::string_view fieldName = boost::hana::to<char const*>(boost::hana::first(decltype(accessor){}));
            auto & fieldRef = boost::hana::second(accessor)(regCard);
            if constexpr (utils::startsWith(fieldName, "_"))
            {
                using ContainerType = std::decay_t<decltype(fieldRef)>;
                ContainerType oldAttachments;
                if (const auto res = this->getRowsByFkId(regCard.id, oldAttachments); !res)
                {
                    throw res;
                }
                emit this->progressValueChanged(2);

                utils::ContainerComparator comparator(std::move(oldAttachments),
                    std::move(fieldRef),
                    [](const auto & a){ return a.id; },
                    [](const auto & a1, const auto & a2){ return utils::compareExceptId(a1, a2); });

                for (auto & newAttachment : comparator.toInsert())
                {
                    newAttachment.fkId = regCard.id;
                    if (auto res = this->insertNewRow(newAttachment); !res)
                    {
                        throw res;
                    }
                }
                emit this->progressValueChanged(3);

                for (auto & updatedAttachment : comparator.toUpdate())
                {
                    updatedAttachment.fkId = regCard.id;
                    if (auto res = this->updateRow(updatedAttachment); !res)
                    {
                        throw res;
                    }
                }
                emit this->progressValueChanged(4);

                for (const auto & id : comparator.toDeleteIds())
                {
                    if (auto res = this->deleteRow<typename ContainerType::value_type>(id); !res)
                    {
                        throw res;
                    }
                }
                emit this->progressValueChanged(5);
            }
        });

        onRegCardUpdated(regCard);
    };

    std::visit(saveRegCard, *regCardWrapper);
}
catch (const utils::BoolWithDescription & res)
{
    emit this->errorOccured(std::move(res.description()));
}

void DatabaseWorker::onEditItem(RegCardEditReq editReq)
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

void DatabaseWorker::onDeleteItem(RegCardDeleteReq deleteReq)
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

void DatabaseWorker::onBackupRequested(QString path)
{
    emit this->progressStarted(2);
    auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

    if (!QFileInfo::exists(Base::m_path))
    {
        emit this->errorOccured(QString("Source file not exist ") + Base::m_path);
        return;
    }

    if (QDir dir = QFileInfo(path).absoluteDir(); !dir.exists() && !dir.mkpath("."))
    {
        emit this->errorOccured(QString("Can not create directory ") + dir.absolutePath());
        return;
    }

    emit this->progressValueChanged(1);

    if (QFile::exists(path) && !QFile::remove(path))
    {
        emit this->errorOccured(QString("Can not clear destination file ") + path);
        return;
    }

    {
        QSqlQuery query(Base::m_db);
        query.exec("PRAGMA wal_checkpoint(TRUNCATE);");
        Base::close();
    }

    if (!QFile::copy(Base::m_path, path))
    {
        emit this->errorOccured("Error occured during creation database backup");
    }

    Base::m_db.open();
}

void DatabaseWorker::onRestoreRequested(QString path)
{
    {
        emit this->progressStarted(2);
        auto scopeGuard = qScopeGuard([this]{ emit this->progressFinished(); });

        if (!QFileInfo::exists(path))
        {
            emit this->errorOccured(QString("Source file not exist ") + path);
            return;
        }

        Base::m_db.close();
        QFile::remove(Base::m_path + "-wal");
        QFile::remove(Base::m_path + "-shm");
        QFile::remove(Base::m_path);

        emit this->progressValueChanged(1);
        if (!QFile::copy(path, Base::m_path))
        {
            emit this->errorOccured("Error occured during creation database backup");

            return;
        }

        Base::m_db.open();
    }

    onStart();
}

void DatabaseWorker::onInfoRequested()
{
    DatabaseInfo info;
    auto dbFileInfo = QFileInfo(Base::m_path);
    info.path = dbFileInfo.canonicalFilePath();
    info.size = dbFileInfo.size();

    info.userVer = Base::m_currentVersion;
    info.cacheSize = Base::m_cacheSize;
    info.journalMode = Base::m_journalMode;

    QSqlQuery query(Base::m_db);
    query.setForwardOnly(true);
    query.exec("SELECT sqlite_version();");
    while (query.next())
    {
        info.driverVer = query.value(0).toString();
    }

    emit infoReady(std::move(info));
}

}