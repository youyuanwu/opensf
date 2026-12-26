// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>
#include <stddef.h>
#include <type_traits>

namespace Common
{
    template <class T> struct literal_holder
    {
        typedef T const * const_iterator;
        static const bool is_string_literal =
            std::is_same<T, char>::value || std::is_same<T, wchar_t>::value;
        static const size_t adjustment =
            is_string_literal ? 1 : 0;

        literal_holder()
            : begin_(nullptr), end_(nullptr)
        {
        }

        literal_holder(T const * begin, T const * end)
            : begin_(begin), end_(end)
        {
        }

        template <size_t N> literal_holder(T const (&a)[N])
            : begin_(a), end_(a + N - adjustment)
        {}

        T const * begin () const { return begin_; }
        T const * cbegin() const { return begin_; }
        T const * end() const { return end_; }
        T const * cend() const { return end_; }
        size_t size() const { return end() - begin(); }

        void move( T const * begin, T const * end ) { begin_ = begin; end_ = end; }

        explicit operator bool() const
        {
            return (begin_ != nullptr ? 1 : 0);
        }

    private:
        T const * begin_;
        T const * end_;
    };

    typedef literal_holder<char> StringLiteral;
    typedef literal_holder<wchar_t> WStringLiteral;

    bool operator==(StringLiteral const & lhs, StringLiteral const & rhs);
    bool operator!=(StringLiteral const & lhs, StringLiteral const & rhs);
    bool operator==(StringLiteral const & lhs, std::string const & rhs);
    bool operator==(std::string const & lhs, StringLiteral const & rhs);
    bool operator!=(StringLiteral const & lhs, std::string const & rhs);
    bool operator!=(std::string const & lhs, StringLiteral const & rhs);

    bool operator==(WStringLiteral const & lhs, WStringLiteral const & rhs);
    bool operator!=(WStringLiteral const & lhs, WStringLiteral const & rhs);
    bool operator==(WStringLiteral const & lhs, std::wstring const & rhs);
    bool operator==(std::wstring const & lhs, WStringLiteral const & rhs);
    bool operator!=(WStringLiteral const & lhs, std::wstring const & rhs);
    bool operator!=(std::wstring const & lhs, WStringLiteral const & rhs);

    template <class T> class is_literal_holder : public std::integral_constant<bool, false> {};
    template <class T> class is_literal_holder<literal_holder<T>> : public std::integral_constant<bool, true> {};
}
