#pragma once

#include <QString>
#include <QByteArray>
#include <type_traits>

namespace arsl
{

template <typename T>
struct dependent_false : std::false_type {};

template <typename T, typename = void>
struct SqliteTypeTraits
{
    static_assert(dependent_false<T>::value, "No known conversion to sqlite type");
};

template <typename T>
struct SqliteTypeTraits<T, std::enable_if_t<std::is_integral_v<T> || std::is_same_v<T, bool>>>
{
    static constexpr std::string_view type_name = "INTEGER";
};

template <typename T>
struct SqliteTypeTraits<T, std::enable_if_t<std::is_floating_point_v<T>>>
{
    static constexpr std::string_view type_name = "REAL";
};

template <typename T>
struct SqliteTypeTraits<T, std::enable_if_t<std::is_same_v<T, QString> || std::is_same_v<T, std::string>>>
{
    static constexpr std::string_view type_name = "TEXT";
};

template <typename T>
struct SqliteTypeTraits<T, std::enable_if_t<std::is_same_v<T, QByteArray>>>
{
    static constexpr std::string_view type_name = "BLOB";
};

}