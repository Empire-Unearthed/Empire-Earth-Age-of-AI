// Age of AI on OpenEE64: what every C++ unit of the layer starts with (openee64/api/, docs/openee64.md). His C types
// are opaque here as they are in his code; a value crosses between his C type and OpenEE64's through layer::as, an
// object through layer::obj.
#ifndef AGEOFAI_OPENEE64_LAYER_H
#define AGEOFAI_OPENEE64_LAYER_H
#include <cstdint>
#include <typeinfo>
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

// a class's decorated name, the same in every module: Microsoft's raw_name (name() would bring the runtime's
// demangler, and its heap, into the module); Itanium's name() is already that
inline const char* class_name(const std::type_info& inType)
{
#ifdef _WIN32
    return inType.raw_name();
#else
    return inType.name();
#endif
}

// his pointer to a value of OpenEE64's: the same size, or (Linux and macOS) his 4-byte whole number at the low half
// of an 8-byte long (little-endian), right while the value fits his and a write of his is not negative
template <class F, class T> constexpr bool fits()
{
    return sizeof(F) == sizeof(T) || (std::is_integral_v<F> && std::is_integral_v<T> && sizeof(T) == 4 &&
                                      sizeof(F) == 8 && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__);
}

// his array of T where OpenEE64 holds those values in a row: its array of the same elements, or one object of them.
// Numbers of another size (a long, 8 bytes on Linux and macOS, for his int) his pointer cannot step through: NULL
// there, and his element i read and written one by one (item, set_item)
template <class T, class M> inline T* first(M& inMember)
{
    typedef std::remove_all_extents_t<M> Element;
    static_assert(!std::is_class_v<Element> || sizeof(Element) % sizeof(T) == 0,
                  "his array's elements and OpenEE64's differ in size");
    if constexpr (!std::is_class_v<Element> && sizeof(Element) != sizeof(T))
        return nullptr;
    else
        return reinterpret_cast<T*>(&inMember);
}
template <class T, class M> inline T item(M& inMember, int inIndex)
{
    typedef std::remove_all_extents_t<M> Element;
    if constexpr (!std::is_class_v<Element> && sizeof(Element) != sizeof(T))
        return static_cast<T>(reinterpret_cast<Element*>(&inMember)[inIndex]);
    else
        return first<T>(inMember)[inIndex];
}
template <class T, class M> inline void set_item(M& inMember, int inIndex, T inValue)
{
    typedef std::remove_all_extents_t<M> Element;
    if constexpr (!std::is_class_v<Element> && sizeof(Element) != sizeof(T))
        reinterpret_cast<Element*>(&inMember)[inIndex] = static_cast<Element>(inValue);
    else
        first<T>(inMember)[inIndex] = inValue;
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
