// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstddef>
#include <type_traits>
#include "Common/IntegerTypes.h"

namespace Common
{
    enum memory_order
    {
        memory_order_relaxed, memory_order_acquire, memory_order_release,
        memory_order_acq_rel, memory_order_seq_cst
    };

    namespace detail
    {
        // LONG is long on Windows but int on LP64. Compare-exchange takes it by reference.
        using atomic_long_type = std::conditional_t<sizeof(long) == sizeof(int32), long, int32>;

        inline void atomic_fence(memory_order order) noexcept
        {
            switch (order)
            {
            case memory_order_relaxed: return;
            case memory_order_acquire: std::atomic_thread_fence(std::memory_order_acquire); return;
            case memory_order_release: std::atomic_thread_fence(std::memory_order_release); return;
            case memory_order_acq_rel: std::atomic_thread_fence(std::memory_order_acq_rel); return;
            case memory_order_seq_cst: std::atomic_thread_fence(std::memory_order_seq_cst); return;
            }
        }

        template<class T>
        class atomic_integer
        {
        public:
            atomic_integer() = default;
            explicit atomic_integer(T value) : value_(value) {}

            bool is_lock_free() const volatile { return value_.is_lock_free(); }
            void store(T value) volatile { value_.store(value); }
            T load() const volatile { return value_.load(); }
            T exchange(T value) volatile { return value_.exchange(value); }
            void fence(memory_order order) const volatile { atomic_fence(order); }

            T fetch_add(T operand) volatile { return value_.fetch_add(operand); }
            T fetch_sub(T operand) volatile { return value_.fetch_sub(operand); }
            T fetch_and(T operand) volatile { return value_.fetch_and(operand); }
            T fetch_or(T operand) volatile { return value_.fetch_or(operand); }
            T fetch_xor(T operand) volatile { return value_.fetch_xor(operand); }

            // SF's compound arithmetic returns the old value, unlike std::atomic.
            T operator+=(T operand) volatile { return fetch_add(operand); }
            T operator-=(T operand) volatile { return fetch_sub(operand); }
            T operator++(int) volatile { return value_++; }
            T operator--(int) volatile { return value_--; }
            T operator++() volatile { return ++value_; }
            T operator--() volatile { return --value_; }

        protected:
            std::atomic<T> value_{0};
        };
    }

    // Flags and booleans historically occupy a full LONG, not one byte.
    class atomic_flag
    {
    public:
        bool test_and_set() volatile { return value_.exchange(1) != 0; }
        void clear() volatile { value_.store(0); }

    private:
        std::atomic<detail::atomic_long_type> value_{0};
    };

    class atomic_bool
    {
    public:
        atomic_bool() = default;
        explicit atomic_bool(bool value) : value_(value) {}

        bool is_lock_free() const volatile { return value_.is_lock_free(); }
        void store(bool value) volatile { value_.store(value); }
        bool load() const volatile { return value_.load() != 0; }
        bool exchange(bool value) volatile { return value_.exchange(value) != 0; }
        void fence(memory_order order) const volatile { detail::atomic_fence(order); }

        bool compare_exchange_weak(bool & expected, bool desired) volatile
        {
            return compare_exchange_strong(expected, desired);
        }

        bool compare_exchange_strong(bool & expected, bool desired) volatile
        {
            detail::atomic_long_type previous = expected;
            if (value_.compare_exchange_strong(previous, desired)) { return true; }
            expected = previous != 0;
            return false;
        }

    private:
        std::atomic<detail::atomic_long_type> value_{0};
    };

    class atomic_address
    {
    public:
        atomic_address() = default;
        explicit atomic_address(void * value) : value_(static_cast<unsigned char *>(value)) {}

        bool is_lock_free() const volatile { return value_.is_lock_free(); }
        void store(void * value) volatile { value_.store(static_cast<unsigned char *>(value)); }
        void * load() const volatile { return value_.load(); }
        void * exchange(void * value) volatile { return value_.exchange(static_cast<unsigned char *>(value)); }
        void * fetch_add(std::ptrdiff_t offset) volatile { return value_.fetch_add(offset); }
        void * fetch_sub(std::ptrdiff_t offset) volatile { return value_.fetch_sub(offset); }
        void fence(memory_order order) const volatile { detail::atomic_fence(order); }

    private:
        std::atomic<unsigned char *> value_{nullptr};
    };

    class atomic_long : public detail::atomic_integer<detail::atomic_long_type>
    {
    public:
        using atomic_integer::atomic_integer;

        using value_type = detail::atomic_long_type;

        bool compare_exchange_weak(value_type & expected, value_type desired)
        {
            // Existing callers rely on InterlockedCompareExchange never failing spuriously.
            return value_.compare_exchange_strong(expected, desired);
        }
    };

    class atomic_uint64 : public detail::atomic_integer<uint64>
    {
    public:
        using atomic_integer::atomic_integer;

        uint64 operator|=(uint64 operand) volatile { return value_ |= operand; }
        uint64 operator&=(uint64 operand) volatile { return value_ &= operand; }
        uint64 operator^=(uint64 operand) volatile { return value_ ^= operand; }
    };

    template<class T> struct atomic {};

    template<> class atomic<bool> : public atomic_bool
    {
    public:
        atomic() = default;
        atomic(bool value) : atomic_bool(value) {}
    };

    template<> class atomic<atomic_long::value_type> : public atomic_long
    {
    public:
        atomic() = default;
        atomic(value_type value) : atomic_long(value) {}
    };

    template<> class atomic<void *> : public atomic_address
    {
    public:
        using atomic_address::atomic_address;
    };

    template<class T>
    class atomic<T *>
    {
    public:
        atomic() = default;
        explicit atomic(T * value) : value_(value) {}

        void store(T * value) volatile { value_.store(value); }
        T * load() const volatile { return value_.load(); }
        T * exchange(T * value) volatile { return value_.exchange(value); }
        T * fetch_add(std::ptrdiff_t offset) volatile { return value_.fetch_add(offset); }
        T * fetch_sub(std::ptrdiff_t offset) volatile { return value_.fetch_sub(offset); }

    private:
        std::atomic<T *> value_{nullptr};
    };

    static_assert(sizeof(atomic_flag) == sizeof(int32) && alignof(atomic_flag) == alignof(int32));
    static_assert(sizeof(atomic_bool) == sizeof(int32) && alignof(atomic_bool) == alignof(int32));
    static_assert(sizeof(atomic_long) == sizeof(int32) && alignof(atomic_long) == alignof(int32));
    static_assert(sizeof(atomic_uint64) == sizeof(uint64) && alignof(atomic_uint64) == alignof(uint64));
    static_assert(sizeof(atomic_address) == sizeof(void *) && alignof(atomic_address) == alignof(void *));
}
