// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.physical_log:types;
import std;
export import opensf.ktl.types;

export extern "C++" {
// Strong unique ID and scalar types used in public API
class RvdLogStreamType : public KStrongType<RvdLogStreamType, KGuid>
{
public:
    using KStrongType::KStrongType;
    RvdLogStreamType() {}
    ~RvdLogStreamType() {}
};

class RvdLogStreamId : public KStrongType<RvdLogStreamId, KGuid>
{
public:
    using KStrongType::KStrongType;
    RvdLogStreamId() {}
    ~RvdLogStreamId() {}
};

class RvdLogId : public KStrongType<RvdLogId, KGuid>
{
public:
    using KStrongType::KStrongType;
    RvdLogId() {}
    ~RvdLogId() {}
};

namespace ktl::log
{
    // Records are copied as bytes. Keep the scalar representation and use Get()
    // rather than a plain record copy when taking a snapshot of a live cursor.
    template<class Derived, class Value>
    class sequence_number
    {
        static_assert(std::atomic_ref<Value>::required_alignment <= alignof(Value));
        mutable Value value_;

    protected:
        std::atomic_ref<Value> atomic_value() const noexcept { return std::atomic_ref(value_); }

    public:
        sequence_number(Value value) noexcept : value_(value) {}
        Value Get() const noexcept { return atomic_value().load(); }
        void Set(Value value) noexcept { atomic_value().store(value); }
        volatile Value& GetReference() noexcept { return value_; }

        friend bool operator==(Derived const& left, Derived const& right) noexcept { return left.Get() == right.Get(); }
        friend auto operator<=>(Derived const& left, Derived const& right) noexcept { return left.Get() <=> right.Get(); }

        bool SetIfLarger(Value candidate) noexcept
        {
            auto value = atomic_value();
            auto current = value.load();
            while (candidate > current)
            {
                if (value.compare_exchange_strong(current, candidate)) { return true; }
            }
            return false;
        }

        bool SetIfLarger(Derived& candidate) noexcept { return SetIfLarger(candidate.Get()); }
    };
}

class RvdLogAsn : public ktl::log::sequence_number<RvdLogAsn, std::uint64_t>
{
public:
    using sequence_number::sequence_number;
    RvdLogAsn() : sequence_number(0) {}

    // All valid log ASNs must be between Null and Max, exclusively.
    static RvdLogAsn const&
    Null()
    {
        static RvdLogAsn const nullAsn((std::uint64_t)0);
        return nullAsn;
    }

    static RvdLogAsn const&
    Min()
    {
        static RvdLogAsn const minAsn((std::uint64_t)1);
        return minAsn;
    }

    static RvdLogAsn const&
    Max()
    {
        static RvdLogAsn const maxAsn(std::numeric_limits<std::uint64_t>::max());
        return maxAsn;
    }

    bool
    IsNull()
    {
        return (*this) == Null();
    }
};
static_assert(sizeof(RvdLogAsn) == 8 && alignof(RvdLogAsn) == 8 && std::is_trivially_copyable_v<RvdLogAsn>);
}

export namespace ktl::log
{
    enum ReadType
    {
        ReadTypeNotSpecified, ReadExactRecord, ReadNextRecord, ReadPreviousRecord,
        ReadContainingRecord, ReadNextFromSpecificAsn, ReadPreviousFromSpecificAsn
    };

    enum RecordDisposition : std::uint32_t
    {
        eDispositionPending = 0,    // The log record is being written to a stable storage.
        eDispositionPersisted = 1,  // The log record has been persisted on a stable storage.
        eDispositionNone = 2,       // The log record does not exist.
    };

    struct RecordMetadata
    {
        RvdLogAsn         Asn;
        std::uint64_t     Version;
        RecordDisposition Disposition;
        std::uint32_t     Size;
        std::int64_t      Debug_LsnValue;
    };
}
