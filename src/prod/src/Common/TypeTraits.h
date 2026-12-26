// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <type_traits>

namespace Common
{
    struct Guid;

    template <class T> struct is_blittable : public std::integral_constant<bool,
        (std::is_trivial<T>::value ||
            (std::is_trivially_copy_constructible<T>::value &&
            std::is_trivially_copy_assignable<T>::value && std::is_trivially_destructible<T>::value))
        && !(std::is_pointer<T>::value || std::is_member_pointer<T>::value)> {};

    template<> struct is_blittable<Guid> : public std::true_type {};

    namespace detail
    {
        struct NilType
        {
        };

        template <typename T>
        struct IsNilType
        {
            static const bool value = false;
        };

        template <>
        struct IsNilType<NilType>
        {
            static const bool value = true;
            typedef void True;
        };
    }

    template <typename T, class Enable = void>
    struct TestExists
    {
        typedef T Type;
    };

    template <typename T>
    struct TestExists<T, typename std::enable_if<!std::is_class<T>::value>::type>
    {
        typedef detail::NilType Type;
    };
}
