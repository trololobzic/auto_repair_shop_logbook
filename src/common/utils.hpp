#pragma once
#include <QtSql/QtSql>
#include <QString>
#include <boost/range/irange.hpp>
#include <boost/range/adaptor/transformed.hpp>
#include "traits.hpp"

namespace arsl::utils
{

template<bool flag = false>
constexpr void compileError()
{
    static_assert(flag, "" );
}



struct BoolWithDescription : public QPair<bool, QString>
{
    using Base = QPair<bool, QString>;
    using Base::Base;

    BoolWithDescription(bool value) : Base(value, "") {}

    operator bool() const
    {
        return this->first;
    }

    const QString & description() const &
    {
        return this->second;
    }
};

template<class TStrings>
QStringList toQStringList(TStrings && strings)
{
    using Strings = std::decay_t<TStrings>;

    if constexpr (std::is_same_v<Strings, QStringList>)
    {
        return std::forward<TStrings>(strings);
    }
    else
    {
        QStringList stringList;
        if constexpr (has_size_v<Strings>)
        {
            stringList.reserve(static_cast<int>(strings.size()));
        }

        for (auto && string : std::forward<TStrings>(strings))
        {
            stringList.append(std::forward<decltype(string)>(string));
        }
        return stringList;
    }
}

inline QString toQString(std::string_view view)
{
    return QString::fromUtf8(view.data(), static_cast<int>(view.size()));
}

constexpr bool startsWith(std::string_view sv, std::string_view prefix) noexcept
{
    return sv.rfind(prefix, 0) == 0;
}

constexpr bool startsWith(std::string_view sv, char ch) noexcept
{
    return !sv.empty() && sv[0] == ch;
}

template <template <typename...> class TContainer, class TValue, class IdType>
class ContainerComparator
{
public:
    template <class TMethGetId, class TMethCompare>
    ContainerComparator(TContainer<TValue> oldContainer, TContainer<TValue> newContainer, TMethGetId methGetId, TMethCompare methGetCompare)
    {
        m_toInsert.reserve(newContainer.size());
        m_toUpdate.reserve(newContainer.size());
        m_toDeleteIds.reserve(oldContainer.size());

        std::unordered_map<IdType, TValue> oldContainerHash;
        oldContainerHash.reserve(oldContainer.size());

        for (auto & item : oldContainer)
        {
            const auto id = methGetId(item);
            oldContainerHash.emplace(id, std::move(item));
        }

        for (auto & newContainerItem : newContainer)
        {
            const auto id = methGetId(newContainerItem);
            if (auto it = oldContainerHash.find(id); it != oldContainerHash.end())
            {
                if (!methGetCompare(newContainerItem, it->second))
                {
                    m_toUpdate.push_back(std::move(newContainerItem));
                }
                oldContainerHash.erase(it);
            }
            else
            {
                m_toInsert.push_back(std::move(newContainerItem));
            }
        }

        std::transform(oldContainerHash.begin(), oldContainerHash.end(), std::back_inserter(m_toDeleteIds), [](const auto& pair){ return pair.first; });

        m_toInsert.shrink_to_fit();
        m_toUpdate.shrink_to_fit();
        m_toDeleteIds.shrink_to_fit();
    }

    auto & toInsert() & { return m_toInsert; }
    auto & toUpdate() & { return m_toUpdate; }
    auto & toDeleteIds() & { return m_toDeleteIds; }

    auto && toInsert() && { return std::move(m_toInsert); }
    auto && toUpdate() && { return std::move(m_toUpdate); }
    auto && toDeleteIds() && { return std::move(m_toDeleteIds); }

private:
    TContainer<TValue> m_toInsert;
    TContainer<TValue> m_toUpdate;
    TContainer<IdType> m_toDeleteIds;
};

/// \brief Deduction guide for ContainerComparator
template <template <typename...> class TContainer, class TValue, class TMethGetId, class TMethCompare>
ContainerComparator(TContainer<TValue>, TContainer<TValue>, TMethGetId, TMethCompare)
    -> ContainerComparator<TContainer, TValue, std::invoke_result_t<TMethGetId, TValue>>;


inline auto makeCircularIndices(size_t size, size_t selectedRow, bool forward)
{
    auto getIndex = [=](size_t step){
        if (forward)
        {
            return (selectedRow + 1 + step) % size;
        }
        else
        {
            return (selectedRow + size - 1 - step % size) % size;
        }
    };
    return boost::irange<size_t>(0, size) | boost::adaptors::transformed(getIndex);
}

}

// Declaration of custom types for using its in qt signal-slots system
Q_DECLARE_METATYPE(arsl::utils::BoolWithDescription);