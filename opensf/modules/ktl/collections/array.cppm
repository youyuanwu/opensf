// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

module;

#include <cstdint>

export module opensf.ktl.collections:array;
import std;
import opensf.ktl.memory;

namespace ktl::detail
{
    // Fabric's bool array codec needs a real bool*, not vector<bool> proxies.
    struct BoolSlots
    {
        std::unique_ptr<bool[]> values;
        std::uint32_t count = 0;

        explicit BoolSlots(std::size_t size = 0)
            : values(size ? std::make_unique<bool[]>(size) : nullptr),
              count(static_cast<std::uint32_t>(size))
        {
        }

        bool* data() const { return values.get(); }
        std::size_t size() const { return values ? count : 0; }
    };
}

// Serialization reads directly into Data()[0..Max()) and commits the logical
// length with SetCount(). All slots, not just the active prefix, must be live.
export template<class T>
class KArray : public KObject<KArray<T>>
{
    using Slots = std::conditional_t<std::is_same_v<T, bool>, ktl::detail::BoolSlots, std::vector<T>>;

public:
    explicit KArray(/* [in] */ std::uint32_t capacity = 16, /* [in] */ std::uint32_t growth = 100)
        : KArray(capacity, 0, growth) {}

    explicit KArray(/* [in] */ KAllocator&, /* [in] */ std::uint32_t capacity = 16, /* [in] */ std::uint32_t growth = 100)
        : KArray(capacity, growth) {}

    KArray(/* [in] */ KAllocator&, /* [in] */ std::uint32_t capacity, /* [in] */ std::uint32_t count, /* [in] */ std::uint32_t growth)
        : KArray(capacity, count, growth) {}

    KArray(/* [in] */ std::uint32_t capacity, /* [in] */ std::uint32_t count, /* [in] */ std::uint32_t growth)
        : _growth(growth)
    {
        ktl::Invariant(count <= capacity, "count <= capacity");
        try
        {
            // Fixed-size skip-list arrays contain locks and cannot relocate elements.
            _slots = Slots(capacity);
            _count = count;
        }
        catch (std::bad_alloc const&) { this->SetConstructorStatus(ktl::status::insufficient_resources); }
    }

    KArray(/* [in] */ KArray const& other)
        : KArray(other.Max(), other.Count(), other._growth)
    {
        if (ktl::status::succeeded(this->Status())) { std::copy_n(other.Data(), _count, Data()); }
    }

    KArray(/* [in] */ KArray&& other) noexcept
        : _slots(std::move(other._slots)),
          _count(std::exchange(other._count, 0)), _growth(other._growth)
    {
        this->SetConstructorStatus(other.Status());
    }

    KArray& operator=(/* [in] */ KArray const& other)
    {
        if (this != &other)
        {
            *this = KArray(other);
        }
        return *this;
    }

    KArray& operator=(/* [in] */ KArray&& other) noexcept
    {
        if (this != &other)
        {
            _slots = std::move(other._slots);
            _count = std::exchange(other._count, 0);
            _growth = other._growth;
            this->SetStatus(other.Status());
        }
        return *this;
    }

    bool operator==(/* [in] */ KArray const& other) const
    {
        return _count == other.Count() && std::equal(begin(), end(), other.begin());
    }

    bool IsEmpty() const { return _count == 0; }
    std::uint32_t Count() const { return _count; }
    std::uint32_t Max() const { return static_cast<std::uint32_t>(_slots.size()); }
    T* Data() const { return _slots.data(); }
    T* begin() const { return Data(); }
    T* end() const { return Data() + _count; }

    T& operator[](/* [in] */ std::uint32_t index) const
    {
        ktl::Invariant(index < _count, "index < _count");
        return Data()[index];
    }

    auto GetEnumerator(/* [in][optional] */ std::int32_t first = 0, /* [in][optional] */ std::int32_t last = INT32_MAX, /* [in][optional] */ std::int32_t step = 1)
    {
        if (last == INT32_MAX) { last = static_cast<std::int32_t>(_count); }
        ktl::Invariant(first >= 0 && first <= static_cast<std::int64_t>(_count),
            "first >= 0 && first <= static_cast<std::int64_t>(_count)");
        ktl::Invariant(last >= -1 && last <= static_cast<std::int64_t>(_count),
            "last >= -1 && last <= static_cast<std::int64_t>(_count)");
        ktl::Invariant((step > 0 && first <= last) || (step < 0 && first >= last),
            "(step > 0 && first <= last) || (step < 0 && first >= last)");
        auto distance = std::abs(static_cast<std::int64_t>(last) - first);
        auto stride = std::abs(static_cast<std::int64_t>(step));
        auto length = first == _count ? 0 : (distance + stride - 1) / stride;
        return std::views::iota(std::int64_t{0}, length)
            | std::views::transform([this, first, step](std::int64_t i) -> T& { return (*this)[first + i * step]; });
    }

    ktl::StatusCode Reserve(/* [in] */ std::uint32_t capacity)
    {
        if (capacity <= Max()) { return ktl::status::success; }
        try
        {
            Slots next(capacity);
            std::move(begin(), end(), next.data());
            _slots = std::move(next);
            return ktl::status::success;
        }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }

    ktl::StatusCode Append(/* [in] */ T const& value) { return Add(value); }
    ktl::StatusCode Append(/* [in] */ T&& value) { return Add(std::move(value)); }

    ktl::StatusCode InsertAt(/* [in] */ std::uint32_t index, /* [in] */ T const& value)
    {
        if (index > _count) { return K_STATUS_OUT_OF_BOUNDS; }
        auto status = Append(value);
        if (ktl::status::succeeded(status)) { std::rotate(begin() + index, end() - 1, end()); }
        return status;
    }

    bool RemoveRange(/* [in] */ std::uint32_t index, /* [in] */ std::uint32_t count)
    {
        if (index >= _count) { return false; }
        if (!count) { return true; }
        count = std::min(count, _count - index);
        std::move(begin() + index + count, end(), begin() + index);
        return SetCount(_count - count);
    }

    bool Remove(/* [in] */ std::uint32_t index) { return RemoveRange(index, 1); }
    void Clear() { SetCount(0); }

    bool SetCount(/* [in] */ std::uint32_t count)
    {
        if (count > Max()) { return false; }
        while (_count > count)
        {
            auto slot = Data() + --_count;
            std::destroy_at(slot);
            std::construct_at(slot);
        }
        _count = count;
        return true;
    }

private:
    template<class U>
    ktl::StatusCode Add(U&& value)
    {
        if (_count == Max())
        {
            auto increment = std::max<std::uint64_t>(1, static_cast<std::uint64_t>(_count) * _growth / 100);
            if (!_growth || increment > UINT32_MAX - _count)
            {
                this->SetStatus(ktl::status::insufficient_resources);
                return this->Status();
            }

            try
            {
                Slots next(_count + increment);
                // The argument may refer to an element of the current allocation.
                next.data()[_count] = std::forward<U>(value);
                std::move(begin(), end(), next.data());
                _slots = std::move(next);
            }
            catch (std::bad_alloc const&)
            {
                this->SetStatus(ktl::status::insufficient_resources);
                return this->Status();
            }
        }
        else { Data()[_count] = std::forward<U>(value); }
        ++_count;
        return ktl::status::success;
    }

    mutable Slots _slots;
    std::uint32_t _count = 0;
    std::uint32_t _growth;
};

export template<class T>
using KSharedArray = KSharedType<KArray<T>>;
