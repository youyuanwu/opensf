// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <ktl.h>
#include <atomic>
#include <compare>
#include <limits.h>

class RvdLogManager;
class RvdLogStreamType;
class RvdLogStreamId;
class RvdLogId;
class RvdLogAsn;



//**
// A log stream is a logical sequence of log records. A client can use an RvdLogStream
// object to write and read log records. It can also use it to truncate a log stream.
// Log streams are physically multiplexed into a single log container, but they are
// logically separate.
//
class RvdLogStream abstract : public KObject<RvdLogStream>, public KShared<RvdLogStream>
{
    K_FORCE_SHARED_WITH_INHERITANCE(RvdLogStream);

    #include "PhysLogStream.h"
};

//
// An RvdLog object is a container of many logically separated log streams.
// It manages the log container in terms of physical space, cache, etc.
//
// Once a client gets an SPtr to a RvdLog object, the log is already mounted.
// It does not have to and cannot call mount(). Only the RvdLogManager
// can mount a physical log.
//
class RvdLog abstract : public KObject<RvdLog>, public KShared<RvdLog>
{
    K_FORCE_SHARED_WITH_INHERITANCE(RvdLog);

    #include "PhysLogContainer.h"
};

//
// The RvdLogManager object is the root entry into the RVD log system instance.
// All other RVD log objects are created directly or indirectly
// through the RvdLogManager interface.
//
// There is typically one global RvdLogManager per machine/process.
// This is to ensure singleton properties of all other objects
// created through the RvdLogManager interface. This singleton property
// is important to coordicate all I/Os from different log users
// to the same physical log, maintain log LSN consistency etc. It is the
// responsibility of the user of the RvdLog facility to manage the lifetime
// of RvdLogManager instances in order to maintain this property.
//
class RvdLogManager abstract : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(RvdLogManager);

    #include "PhysLogManager.h"
    
protected:
    using KAsyncContextBase::Cancel;
};

// Strong unique ID and scalar types used in public API
class RvdLogStreamType : public KStrongType<RvdLogStreamType, KGuid>
{
    K_STRONG_TYPE(RvdLogStreamType, KGuid);

public:
    RvdLogStreamType() {}
    ~RvdLogStreamType() {}
};

class RvdLogStreamId : public KStrongType<RvdLogStreamId, KGuid>
{
    K_STRONG_TYPE(RvdLogStreamId, KGuid);

public:
    RvdLogStreamId() {}
    ~RvdLogStreamId() {}
};

class RvdLogId : public KStrongType<RvdLogId, KGuid>
{
    K_STRONG_TYPE(RvdLogId, KGuid);

public:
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
        static RvdLogAsn const maxAsn(UINT64_MAX);
        return maxAsn;
    }

    bool
    IsNull()
    {
        return (*this) == Null();
    }
};
static_assert(sizeof(RvdLogAsn) == 8 && alignof(RvdLogAsn) == 8 && std::is_trivially_copyable_v<RvdLogAsn>);

struct RvdLogStream::RecordMetadata
{
    RvdLogAsn                       Asn;
    std::uint64_t                       Version;
    RvdLogStream::RecordDisposition Disposition;
    std::uint32_t                           Size;
    std::int64_t                        Debug_LsnValue;
};
