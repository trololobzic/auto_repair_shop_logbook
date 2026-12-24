#pragma once
#include <boost/hana.hpp>

namespace arsl::utils
{

/**
 * \brief This helper function is needed to determine the number of fields of a structure
 *        due to the inability to use `boost::hana::size` in C++17 in compiletime.
 */
template<typename TStruct>
constexpr auto getStructFiledsCount()
{
    auto count = 0u;
    boost::hana::for_each(boost::hana::accessors<TStruct>(), [&](auto){ count++; });
    return count;
}

template<typename TStruct, auto index>
constexpr const char * getStructFieldName()
{
    static_assert(index < getStructFiledsCount<TStruct>());
    auto fieldName = boost::hana::first(boost::hana::at_c<index>(boost::hana::accessors<TStruct>()));
    return boost::hana::to<const char *>(fieldName);
}

/**
 * \brief Ensures at compile-time that a field exists within a Boost.Hana structure.
 *
 * This function validates the provided field name against the metadata of the
 * specified Hana struct. If the field does not exist, a compilation error is triggered.
 * It is useful for safely extracting field names as strings (e.g., for SQL queries or JSON).
 *
 * \tparam TStruct The type of the structure defined via BOOST_HANA_DEFINE_STRUCT.
 * \tparam TFieldNameStr The type of the compile-time string (boost::hana::string).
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
template <typename TStruct, typename TFieldNameStr>
constexpr auto ensureFieldName(TFieldNameStr)
{
    constexpr auto memberNames = boost::hana::transform(boost::hana::accessors<TStruct>(),
        [](auto pair){ return boost::hana::first(pair); }
    );

    static_assert(boost::hana::contains(memberNames, std::decay_t<TFieldNameStr>{}), "Field does not exist in the struct!");

    constexpr auto searchName = TFieldNameStr{};
    return std::string_view{boost::hana::to<const char*>(searchName)};
}

template<typename TStruct, typename TFieldNameStr>
constexpr auto getFieldIdx(TFieldNameStr)
{
    constexpr auto memberNames = boost::hana::transform(boost::hana::accessors<TStruct>(),
        [](auto pair){ return boost::hana::first(pair); }
    );
    const auto idx = boost::hana::index_if(memberNames, boost::hana::equal.to(TFieldNameStr{}));
    static_assert(boost::hana::is_just(idx), "Field not found in the structure!");
    return idx.value();
}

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
    // bool result = true;
    // auto accessors = boost::hana::accessors<T>();
    // boost::hana::for_each(accessors, [&](auto accessor){
    //     auto getField = boost::hana::second(accessor);
    //     result = result && (getField(lhs) == getField(rhs));
    // });
    // return result;

    return boost::hana::unpack(boost::hana::accessors<T>(), [&](auto... accessor) {
        return ((boost::hana::second(accessor)(lhs) == boost::hana::second(accessor)(rhs)) && ...);
    });
}

}