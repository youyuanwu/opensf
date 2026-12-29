// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <ktl.h>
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

class RvdLogAsn : public KStrongType<RvdLogAsn, std::uint64_t volatile>
{
    K_STRONG_TYPE(RvdLogAsn, std::uint64_t volatile);

public:
    RvdLogAsn() : KStrongType<RvdLogAsn, std::uint64_t volatile>(RvdLogAsn::Null()) {}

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

    std::uint8_t
    IsNull()
    {
        return (*this) == Null();
    }

    __inline std::uint8_t
    SetIfLarger(std::uint64_t newValue)
    {
        auto oldValue = __atomic_load_n(&_Value, __ATOMIC_SEQ_CST);
        while (newValue > oldValue)
        {
            if (__atomic_compare_exchange_n(&_Value, &oldValue, newValue, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
            {
                return true;
            }
        }

        return false;
    }

    __inline std::uint8_t
    SetIfLarger(RvdLogAsn& NewSuggestedAsn)
    {
        return SetIfLarger(NewSuggestedAsn.Get());
    }
};

struct RvdLogStream::RecordMetadata
{
    RvdLogAsn                       Asn;
    std::uint64_t                       Version;
    RvdLogStream::RecordDisposition Disposition;
    std::uint32_t                           Size;
    std::int64_t                        Debug_LsnValue;
};
