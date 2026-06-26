#pragma once
#include <QtSql/QtSql>
#include <QString>
#include <type_traits>
#include <boost/hana.hpp>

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
    size_t count = 0;
    boost::hana::for_each(boost::hana::accessors<T>(), [&](auto){ count++; });
    return count;
}

template<typename T, size_t index>
constexpr const char * getStructFieldName()
{
    static_assert(index < getStructFiledsCount<T>());
    auto fieldName = boost::hana::first(boost::hana::at_c<index>(boost::hana::accessors<T>()));
    return boost::hana::to<const char *>(fieldName);
}

inline QString getLastExecutedQuery(const QSqlQuery & query)
{
    QString sql = query.executedQuery();
    int nbBindValues = query.boundValues().size();

    for(int i = 0, j = 0; j < nbBindValues;)
    {
        int s = sql.indexOf(QLatin1Char('\''), i);
        i = sql.indexOf(QLatin1Char('?'), i);
        if (i < 1)
        {
            break;
        }

        if(s < i && s > 0)
        {
            i = sql.indexOf(QLatin1Char('\''), s + 1) + 1;
            if(i < 2)
            {
                break;
            }
        }
        else
        {
            const QVariant &var = query.boundValue(j);
            QSqlField field(QLatin1String(""), var.type());
            if (var.isNull())
            {
                field.clear();
            }
            else
            {
                field.setValue(var);
            }
            QString formatV = query.driver()->formatValue(field);
            sql.replace(i, 1, formatV);
            i += formatV.length();
            ++j;
        }
    }

    return sql;
}

struct BoolWithDescription : public QPair<bool, QString>
{
    using Base = QPair<bool, QString>;
    using Base::Base;

    explicit BoolWithDescription(bool value) : Base(value, "") {}

    explicit operator bool() const
    {
        return this->first;
    }

    const QString & description() const &
    {
        return this->second;
    }
};


template <typename T, typename = std::void_t<>>
struct has_size : std::false_type {};

template <typename T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>> : std::true_type {};

template <typename T>
inline constexpr bool has_size_v = has_size<T>::value;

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

template <template <typename...> class TContainer, class TValue, class IdType>
class ContainerComparator
{
public:
    template <class TMethGetId, class TMethCompare>
    ContainerComparator(TContainer<TValue> oldContainer, TContainer<TValue> newContainer, TMethGetId methGetId, TMethCompare methGetCompare) :
        m_oldContainer(std::move(oldContainer)),
        m_newContainer(std::move(newContainer))
    {
        std::unordered_map<IdType, TValue> oldContainerHash;
        for (const auto& item : m_oldContainer)
        {
            oldContainerHash.emplace(methGetId(item), item);
        }

        for (auto & newContainerItem : m_newContainer)
        {
            const auto id = methGetId(newContainerItem);

            if (id == 0)
            {
                m_toInsert.push_back(std::move(newContainerItem));
            }
            else if (auto it = oldContainerHash.find(id); it != oldContainerHash.end())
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

        for (const auto & [id, value] : oldContainerHash)
        {
            m_toDeleteIds.push_back(id);
        }
    }

    const auto & toInsert() const { return m_toInsert; }
    const auto & toUpdate() const { return m_toUpdate; }
    const auto & toDeleteIds() const { return m_toDeleteIds; }

private:
    TContainer<TValue> m_oldContainer;
    TContainer<TValue> m_newContainer;

    TContainer<TValue> m_toInsert;
    TContainer<TValue> m_toUpdate;
    TContainer<IdType> m_toDeleteIds;
};

//Deduction guide for ContainerComparator
template <template <typename...> class TContainer, class TValue, class TMethGetId, class TMethCompare>
ContainerComparator(TContainer<TValue>, TContainer<TValue>, TMethGetId, TMethCompare)
    -> ContainerComparator<TContainer, TValue, std::invoke_result_t<TMethGetId, TValue>>;


template <typename T>
inline bool compareExceptId(const T & lhs, const T & rhs)
{
    bool result = true;
    auto accessors = boost::hana::accessors<T>();

    boost::hana::for_each(accessors, [&](auto accessor){
        if (!result) return;

        std::string_view currentFieldName{boost::hana::to<const char *>(boost::hana::first(accessor))};

        if (currentFieldName != "id")
        {
            auto getField = boost::hana::second(accessor);
            if (getField(lhs) != getField(rhs))
            {
                result = false;
            }
        }
    });

    return result;
}

}

// Declaration of custom types for using its in qt signal-slots system
Q_DECLARE_METATYPE(arsl::utils::BoolWithDescription);