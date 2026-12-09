#ifndef BLIB_ECS_TRAITS_ALIASESBASE_HPP
#define BLIB_ECS_TRAITS_ALIASESBASE_HPP

#include <type_traits>

namespace bl
{
namespace ecs
{
namespace trait
{
/**
 * @brief Component trait to allow derived component class types to alias their base classes. Components may only alias
 *        one base class type
 *
 * @tparam TBase The type of base class that is aliased
 * @ingroup ECS
 */
template<typename TBase>
struct AliasesBase {
    using AliasedBaseType = TBase;
};

namespace detail
{
struct Trash {};

template<typename T, typename = void>
struct HasAliasedBase {
    static constexpr bool V = false;
    using TBase             = Trash;
};

template<typename T>
struct HasAliasedBase<T, std::void_t<typename T::AliasedBaseType>> {
    static constexpr bool V = std::is_base_of_v<AliasesBase<typename T::AliasedBaseType>, T>;
    using TBase             = std::conditional_t<V, typename T::AliasedBaseType, Trash>;
};
} // namespace detail

} // namespace trait
} // namespace ecs
} // namespace bl

#endif
