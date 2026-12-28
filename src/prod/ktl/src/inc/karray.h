// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <algorithm>
#include <memory>
#include <ranges>
#include <vector>

namespace ktl::detail
{
    template<class T>
    struct ArrayAllocator
    {
        using value_type = T;
        using propagate_on_container_move_assignment = std::true_type;

        KAllocator* owner;

        explicit ArrayAllocator(KAllocator& allocator) noexcept : owner(&allocator) {}
        template<class U>
        ArrayAllocator(ArrayAllocator<U> const& other) noexcept : owner(other.owner) {}

        T* allocate(size_t count)
        {
            static_assert(alignof(T) <= 16);
            if (count > SIZE_MAX / sizeof(T)) { throw std::bad_array_new_length(); }
            auto data = KAllocatorSupport::Allocate(owner, count * sizeof(T), KTL_TAG_ARRAY);
            if (!data) { throw std::bad_alloc(); }
            return static_cast<T*>(data);
        }

        void deallocate(T* data, size_t) noexcept { KAllocatorSupport::Free(data); }

        void construct(T* slot)
        {
            if constexpr (KAllocatorRequired<T>::value) { std::construct_at(slot, *owner); }
            else { std::construct_at(slot); }
        }

        bool operator==(ArrayAllocator const&) const = default;
    };

    template<class T>
    using ArraySlots = std::vector<T, ArrayAllocator<T>>;

    // Fabric's bool array codec needs a real bool*, not vector<bool> proxies.
    struct BoolSlots
    {
        std::unique_ptr<bool[]> values;
        ULONG count = 0;

        BoolSlots(size_t size, ArrayAllocator<bool>)
            : values(size ? std::make_unique<bool[]>(size) : nullptr),
              count(static_cast<ULONG>(size))
        {
        }

        bool* data() const { return values.get(); }
        size_t size() const { return values ? count : 0; }
    };
}

// Serialization reads directly into Data()[0..Max()) and commits the logical
// length with SetCount(). All slots, not just the active prefix, must be live.
template<class T>
class KArray : public KObject<KArray<T>>
{
    KAllocator_Required();
    using Slots = std::conditional_t<std::is_same_v<T, bool>, ktl::detail::BoolSlots, ktl::detail::ArraySlots<T>>;
    using Allocator = ktl::detail::ArrayAllocator<T>;

public:
    explicit KArray(KAllocator& allocator, ULONG capacity = 16, ULONG growth = 100)
        : KArray(allocator, capacity, 0, growth) {}

    KArray(KAllocator& allocator, ULONG capacity, ULONG count, ULONG growth)
        : _allocator(allocator), _slots(0, _allocator), _growth(growth)
    {
        KInvariant(count <= capacity);
        try
        {
            // Fixed-size skip-list arrays contain locks and cannot relocate elements.
            _slots = Slots(capacity, _allocator);
            _count = count;
        }
        catch (std::bad_alloc const&) { this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES); }
    }

    KArray(KArray const& other)
        : KArray(*other._allocator.owner, other.Max(), other.Count(), other._growth)
    {
        if (NT_SUCCESS(this->Status())) { std::copy_n(other.Data(), _count, Data()); }
    }

    KArray(KArray&& other) noexcept
        : _allocator(other._allocator), _slots(std::move(other._slots)),
          _count(std::exchange(other._count, 0)), _growth(other._growth)
    {
        this->SetConstructorStatus(other.Status());
    }

    KArray& operator=(KArray const& other)
    {
        if (this != &other)
        {
            KArray copy(*_allocator.owner, other.Max(), other.Count(), other._growth);
            if (NT_SUCCESS(copy.Status())) { std::copy_n(other.Data(), other.Count(), copy.Data()); }
            *this = std::move(copy);
        }
        return *this;
    }

    KArray& operator=(KArray&& other) noexcept
    {
        if (this != &other)
        {
            _allocator = other._allocator;
            _slots = std::move(other._slots);
            _count = std::exchange(other._count, 0);
            _growth = other._growth;
            this->SetStatus(other.Status());
        }
        return *this;
    }

    bool operator==(KArray const& other) const
    {
        return _count == other.Count() && std::equal(begin(), end(), other.begin());
    }

    BOOLEAN IsEmpty() const { return _count == 0; }
    ULONG Count() const { return _count; }
    ULONG Max() const { return static_cast<ULONG>(_slots.size()); }
    T* Data() const { return _slots.data(); }
    T* begin() const { return Data(); }
    T* end() const { return Data() + _count; }

    T& operator[](ULONG index) const
    {
        KInvariant(index < _count);
        return Data()[index];
    }

    auto GetEnumerator(LONG first = 0, LONG last = MAXLONG, LONG step = 1)
    {
        if (last == MAXLONG) { last = static_cast<LONG>(_count); }
        KInvariant(first >= 0 && first <= static_cast<int64_t>(_count));
        KInvariant(last >= -1 && last <= static_cast<int64_t>(_count));
        KInvariant((step > 0 && first <= last) || (step < 0 && first >= last));
        auto distance = std::abs(static_cast<int64_t>(last) - first);
        auto stride = std::abs(static_cast<int64_t>(step));
        auto length = first == _count ? 0 : (distance + stride - 1) / stride;
        return std::views::iota(int64_t{0}, length)
            | std::views::transform([this, first, step](int64_t i) -> T& { return (*this)[first + i * step]; });
    }

    NTSTATUS Reserve(ULONG capacity)
    {
        if (capacity <= Max()) { return STATUS_SUCCESS; }
        try
        {
            Slots next(capacity, _allocator);
            std::move(begin(), end(), next.data());
            _slots = std::move(next);
            return STATUS_SUCCESS;
        }
        catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    }

    NTSTATUS Append(T const& value) { return Add(value); }
    NTSTATUS Append(T&& value) { return Add(std::move(value)); }

    NTSTATUS InsertAt(ULONG index, T const& value)
    {
        if (index > _count) { return K_STATUS_OUT_OF_BOUNDS; }
        auto status = Append(value);
        if (NT_SUCCESS(status)) { std::rotate(begin() + index, end() - 1, end()); }
        return status;
    }

    BOOLEAN RemoveRange(ULONG index, ULONG count)
    {
        if (index >= _count) { return FALSE; }
        if (!count) { return TRUE; }
        count = std::min(count, _count - index);
        std::move(begin() + index + count, end(), begin() + index);
        return SetCount(_count - count);
    }

    BOOLEAN Remove(ULONG index) { return RemoveRange(index, 1); }
    void Clear() { SetCount(0); }

    BOOLEAN SetCount(ULONG count)
    {
        if (count > Max()) { return FALSE; }
        while (_count > count)
        {
            auto slot = Data() + --_count;
            std::destroy_at(slot);
            _allocator.construct(slot);
        }
        _count = count;
        return TRUE;
    }

private:
    template<class U>
    NTSTATUS Add(U&& value)
    {
        if (_count == Max())
        {
            auto increment = std::max<uint64_t>(1, static_cast<uint64_t>(_count) * _growth / 100);
            if (!_growth || increment > UINT32_MAX - _count)
            {
                this->SetStatus(STATUS_INSUFFICIENT_RESOURCES);
                return this->Status();
            }

            try
            {
                Slots next(_count + increment, _allocator);
                // The argument may refer to an element of the current allocation.
                next.data()[_count] = std::forward<U>(value);
                std::move(begin(), end(), next.data());
                _slots = std::move(next);
            }
            catch (std::bad_alloc const&)
            {
                this->SetStatus(STATUS_INSUFFICIENT_RESOURCES);
                return this->Status();
            }
        }
        else { Data()[_count] = std::forward<U>(value); }
        ++_count;
        return STATUS_SUCCESS;
    }

    Allocator _allocator;
    mutable Slots _slots;
    ULONG _count = 0;
    ULONG _growth;
};

#ifndef KTL_CORE_LIB
template<class T>
using KSharedArray = KSharedType<KArray<T>>;
#endif
