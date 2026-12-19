#pragma once

#include <type_traits>

namespace arsl
{
/*
template <typename T, typename = std::void_t<>>
struct has_underlying_type : std::false_type {};

template <typename T>
struct has_underlying_type<T, std::void_t<typename T::UnderlyingType>> : std::true_type {};

template <typename T>
inline constexpr bool has_underlying_type_v = has_underlying_type<T>::value;
*/

template <typename T, typename = std::void_t<>>
struct has_size : std::false_type {};

template <typename T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>> : std::true_type {};

template <typename T>
inline constexpr bool has_size_v = has_size<T>::value;

}