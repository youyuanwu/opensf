// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iterator>
#include <string>
#include <stddef.h>
#include <algorithm>
#include <memory>
#include <utility>
#include "Common/Global.h"
#include "Common/PlatformString.h"

#ifdef PLATFORM_UNIX

#define copy_n_checked(input, inputCount, output, outputCount) \
    std::copy_n(input, inputCount, output)

#define uninitialized_copy_n_checked(input, inputCount, output, outputCount) \
    std::uninitialized_copy_n(input, inputCount, output)

#else

#define copy_n_checked(input, inputCount, output, outputCount) \
    std::copy_n(input, inputCount, stdext::checked_array_iterator<std::iterator_traits<decltype(output)>::pointer>(output, outputCount));

#define uninitialized_copy_n_checked(input, inputCount, output, outputCount) \
    std::uninitialized_copy_n(input, inputCount, stdext::checked_array_iterator<std::iterator_traits<decltype(output)>::pointer>(output, outputCount))

#endif

namespace Common
{
    namespace detail
    {
        template <class T> class rref_holder
        {
            rref_holder & operator = (rref_holder const&);
        public:
            rref_holder (rref_holder const & r) : value_(std::move(r.value_)) {}
            rref_holder (T && value) : value_(std::move(value)) {}
            operator T () { return std::move(value_); }
            T move_out() { return std::move(value_); }
        private:
            mutable T value_;
        };
    }

    template <class T> detail::rref_holder<T> rref_move(T & value) { return detail::rref_holder<T>(std::move(value)); }
}

namespace Common
{
    using std::make_unique;

    namespace detail
    {
        struct tracker_base
        {
            virtual ~tracker_base() {}
        };

        template <class Handler> struct tracker_impl : public tracker_base
        {
            tracker_impl (Handler && handler) : handler_(std::move(handler)) {}
            ~tracker_impl() { handler_(); }
        private:
            Handler handler_;
        };
    }
    typedef std::unique_ptr<detail::tracker_base> tracker;
    typedef std::shared_ptr<detail::tracker_base> shared_tracker;

    template <class Handler>
    tracker make_tracker(Handler && handler)
    {
        return std::make_unique<detail::tracker_impl<Handler>>(std::move(handler));
    }

    template <class Handler>
    tracker make_shared_tracker(Handler && handler)
    {
        return std::make_shared<detail::tracker_impl<Handler>>(std::move(handler));
    }
}
