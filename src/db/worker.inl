#pragma once

#include "worker.hpp"

namespace arsl
{

inline void DatabaseWorker::onStart()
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

        onRegCardUpdated(regCard);
    };

    std::visit(saveRegCard, *regCardWrapper);
}

inline void DatabaseWorker::onSaveEditedItem(RegCardWrapperPtr regCardWrapper)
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

template<class T>
void DatabaseWorker::onRegCardUpdated(const T & regCard)
{
    // redraw only the modified table and its parent tables
    if constexpr (std::is_same_v<T, VehicleBrand>)
    {
        onViewContentReq<VehicleView>();
        onViewContentReq<RepairView>();
        onViewContentReq<VehicleBrand>(regCard.id);
    }
    else if constexpr (std::is_same_v<T, OwnerRegCard>)
    {
        onViewContentReq<OwnerView>(regCard.id);
        onViewContentReq<VehicleView>();
        onViewContentReq<RepairView>();
    }
    else if constexpr (std::is_same_v<T, VehicleRegCard>)
    {
        onViewContentReq<OwnerView>();
        onViewContentReq<VehicleView>(regCard.id);
        onViewContentReq<RepairView>();
    }
    else if constexpr (std::is_same_v<T, RepairRegCard>)
    {
        onViewContentReq<OwnerView>();
        onViewContentReq<VehicleView>();
        onViewContentReq<RepairView>(regCard.id);
    }
}

}