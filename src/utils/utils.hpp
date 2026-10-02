#pragma once
#include <QtSql/QtSql>
#include <QString>
#include <numeric>
#include <algorithm>
#include <boost/hana.hpp>
#include "traits.hpp"

namespace arsl::utils
{

template<bool flag = false>
constexpr void compileError()
{
    static_assert(flag, "" );
}

/**
 * \brief This helper function is needed to determine the number of fields of a structure
 *        due to the inability to use `boost::hana::size` in C++17 in compiletime.
 */
template<typename T>
constexpr auto getStructFiledsCount()
{
    auto count = 0u;
    boost::hana::for_each(boost::hana::accessors<T>(), [&](auto){ count++; });
    return count;
}

template<typename T, auto index>
constexpr const char * getStructFieldName()
{
    static_assert(index < getStructFiledsCount<T>());
    auto fieldName = boost::hana::first(boost::hana::at_c<index>(boost::hana::accessors<T>()));
    return boost::hana::to<const char *>(fieldName);
}

/**
 * \brief Ensures at compile-time that a field exists within a Boost.Hana structure.
 *
 * This function validates the provided field name against the metadata of the
 * specified Hana struct. If the field does not exist, a compilation error is triggered.
 * It is useful for safely extracting field names as strings (e.g., for SQL queries or JSON).
 *
 * \tparam Struct The type of the structure defined via BOOST_HANA_DEFINE_STRUCT.
 * \tparam StringC The type of the compile-time string (boost::hana::string).
 * \param search_name The field name wrapped in the BOOST_HANA_STRING("...") macro.
 * \return A std::string_view object containing boost::hana::string object containing the validated field name.
 *
 * \note This function is evaluated entirely at compile-time and carries zero runtime overhead.
 *
 * \code
 * // Usage example:
 * auto field = utils::ensureFieldName<AttachmentItemBase>(BOOST_HANA_STRING("fkId"));
 * std::cout << field; // Outputs: fkId
 *
 * // Compilation error example (typo in field name):
 * // auto wrong = utils::ensureFieldName<AttachmentItemBase>(BOOST_HANA_STRING("fk_Id_typo"));
 * \endcode
 */
template <typename Struct, typename StringC>
constexpr auto ensureFieldName(StringC searchName)
{

    constexpr auto memberNames = boost::hana::transform(boost::hana::accessors<Struct>(),
        [](auto pair) { return boost::hana::first(pair); }
    );

    static_assert(boost::hana::contains(memberNames, searchName), "Field does not exist in the struct!");

    //TODO: possible use next string instead of prev
    //static_assert(boost::hana::value(boost::hana::contains(member_names, StringC{})), "Field does not exist in the struct!");

    return std::string_view{boost::hana::to<const char*>(searchName)};
}

template<typename Struct, typename StringC>
constexpr auto getFieldIdx(StringC fieldName)
{
    constexpr auto memberNames = boost::hana::transform(boost::hana::accessors<Struct>(),
        [](auto pair) { return boost::hana::first(pair); }
    );
    const auto idx = boost::hana::index_if(memberNames, boost::hana::equal.to(fieldName));
    static_assert(boost::hana::is_just(idx), "Field not found in the structure!");
    return idx.value();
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
    return QString::fromUtf8(view.data(), view.size());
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


template <typename T>
inline bool compareExceptId(const T & lhs, const T & rhs)
{
    bool result = true;
    auto accessors = boost::hana::accessors<T>();

    boost::hana::for_each(accessors, [&](auto accessor){
        std::string_view currentFieldName{boost::hana::to<const char *>(boost::hana::first(accessor))};
        if (currentFieldName != "id")
        {
            auto getField = boost::hana::second(accessor);
            result = result && (getField(lhs) == getField(rhs));
        }
    });

    return result;
}

template<typename T>
inline bool compare(const T & lhs, const T & rhs)
{
    bool result = true;
    auto accessors = boost::hana::accessors<T>();
    boost::hana::for_each(accessors, [&](auto accessor){
        auto getField = boost::hana::second(accessor);
        result = result && (getField(lhs) == getField(rhs));
    });
    return result;
}

inline auto makeCircularIndices(size_t size, size_t selectedRow, bool forward)
{
    std::vector<size_t> res(size);
    std::iota(res.begin(), res.end(), 0);

    if (size < 2)
    {
        return res;
    }

    selectedRow %= size;
    std::rotate(res.begin(), res.begin() + selectedRow + 1, res.end());

    if (!forward)
    {
        std::reverse(res.begin(), res.end());
        std::rotate(res.begin(), res.begin() + 1, res.end());
    }

    return res;
}

}

// Declaration of custom types for using its in qt signal-slots system
Q_DECLARE_METATYPE(arsl::utils::BoolWithDescription);