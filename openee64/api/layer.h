// Age of AI on OpenEE64: what every C++ unit of the layer starts with (openee64/api/, docs/openee64.md). His C types
// are opaque here as they are in his code; a value crosses between his C type and OpenEE64's through layer::as, an
// object through layer::obj.
#ifndef AGEOFAI_OPENEE64_LAYER_H
#define AGEOFAI_OPENEE64_LAYER_H
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace layer {
// the object behind his opaque pointer, as OpenEE64's class
template <class C> inline C* obj(const void* inObject) { return static_cast<C*>(const_cast<void*>(inObject)); }

// a value of his C type as OpenEE64's, or back: numbers and enums by value, a pointer as the same address, one plain
// value as another of its size (his ivec2, OpenEE64's U2DPoint<long>)
template <class T, class S> inline T as(S inValue)
{
    if constexpr (std::is_same_v<T, S>) return inValue;
    else if constexpr (std::is_pointer_v<T> && std::is_pointer_v<S>) return reinterpret_cast<T>(inValue);
    else if constexpr ((std::is_arithmetic_v<T> || std::is_enum_v<T>) && (std::is_arithmetic_v<S> || std::is_enum_v<S>))
        return static_cast<T>(inValue);
    else if constexpr (std::is_class_v<T> && std::is_class_v<S> && sizeof(T) == sizeof(S)
                       && std::is_trivially_copyable_v<T> && std::is_trivially_copyable_v<S>) {
        T value;
        std::memcpy(&value, &inValue, sizeof(T));
        return value;
    }
    else { static_assert(sizeof(T) == 0, "no plain way from his type to OpenEE64's: a hand-written adapter"); }
}

// whether his pointer may stand for an object: not a text's (a string is made, not pointed at)
template <class S> inline constexpr bool kPointsAtObject = std::is_pointer_v<S>
    && !std::is_same_v<std::remove_cv_t<std::remove_pointer_t<S>>, char>
    && !std::is_same_v<std::remove_cv_t<std::remove_pointer_t<S>>, wchar_t>;

// his argument where OpenEE64's function says what it takes: a value as that value, his pointer as its object
template <class S> struct Arg {
    S mValue;
    template <class T, std::enable_if_t<!std::is_class_v<T> || !std::is_pointer_v<S>, int> = 0>
    operator T() const { return as<T, S>(mValue); }
    template <class T, std::enable_if_t<std::is_class_v<T> && kPointsAtObject<S>, int> = 0>
    operator T&() const { return *reinterpret_cast<T*>(const_cast<void*>(static_cast<const void*>(mValue))); }
};
template <class S> inline Arg<S> arg(S inValue) { return Arg<S>{inValue}; }

// his array of T where OpenEE64 holds those values in a row: its array of the same elements, or one object of them
template <class T, class M> inline T* first(M& inMember)
{
    typedef std::remove_all_extents_t<M> Element;
    static_assert(std::is_class_v<Element> ? sizeof(Element) % sizeof(T) == 0 : sizeof(Element) == sizeof(T),
                  "his array's elements and OpenEE64's differ in size");
    return reinterpret_cast<T*>(&inMember);
}

// OpenEE64's argument as his hook takes it: an object passed by reference as his pointer to it, the rest as layer::as
template <class T, class S> inline T give(S& inValue)
{
    if constexpr (std::is_class_v<S> && std::is_pointer_v<T>)
        return reinterpret_cast<T>(const_cast<std::remove_const_t<S>*>(&inValue));
    else return as<T, S>(inValue);
}
}

extern "C" {
#include "api/gen/types.h"
}
#endif
