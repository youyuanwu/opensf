// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RuntimeTypes.h"

import std;
import opensf.common.tracing;
import opensf.replication.events;
import opensf.replication.operations;

namespace Reliability {
namespace ReplicationComponent {

using Common::Stopwatch;
using Common::TimeSpan;
using Common::ComUtility;

ComOperation::ComOperation(
    FABRIC_OPERATION_METADATA const & metadata,
    FABRIC_EPOCH const & epoch,
    FABRIC_SEQUENCE_NUMBER lastOperationInBatch)
    :   IFabricOperation(), 
        ComUnknownBase(),
        metadata_(metadata),
        epoch_(epoch),
        lastOperationInBatch_(lastOperationInBatch),
        dataSize_(0),
        enqueueTime_(Stopwatch::Now()),
        commitTime_(0),
        completeTime_(0),
        cleanupTime_(0)
{
}

ComOperation::~ComOperation()
{
}

const FABRIC_OPERATION_METADATA * STDMETHODCALLTYPE ComOperation::get_Metadata(void)
{
    return &metadata_;
}
            
std::uint64_t ComOperation::get_DataSize()
{
    if (dataSize_ == 0)
    {
        dataSize_ = GetDataSize();
    }

    return dataSize_;
}
        
// The operation is committed, but not completed.
 TimeSpan ComOperation::Commit()
{
    if (commitTime_.get_Ticks() == 0)
        commitTime_ = Stopwatch::Now();
    
    auto timeSpan = TimeSpan::FromTicks(commitTime_.get_Ticks() - enqueueTime_.get_Ticks());

    OperationQueueEventSource::Events->OperationCommit(
        metadata_.SequenceNumber,
        timeSpan.TotalMilliseconds());

    return timeSpan;
}

// The operation is completed - the user doesn't need it anymore.
// Based on the purpose of the container, the operation may still be needed
// until Cleanup is called.
TimeSpan ComOperation::Complete()
{
    if (completeTime_.get_Ticks() == 0)
        completeTime_ = Stopwatch::Now();

    auto timeSpan = TimeSpan::FromTicks(completeTime_.get_Ticks() - enqueueTime_.get_Ticks());

    OperationQueueEventSource::Events->OperationComplete(
        metadata_.SequenceNumber,
        timeSpan.TotalMilliseconds());

    return timeSpan;
}

// The operation is not needed anymore, so it can be cleaned up.
// Once this is called, the replication engine should remove it from the queue
// that is holding it.
TimeSpan ComOperation::Cleanup()
{
    if (cleanupTime_.get_Ticks() == 0)
        cleanupTime_ = Stopwatch::Now();

    auto timeSpan = TimeSpan::FromTicks(cleanupTime_.get_Ticks() - enqueueTime_.get_Ticks());

    OperationQueueEventSource::Events->OperationCleanup(
        metadata_.SequenceNumber,
        timeSpan.TotalMilliseconds());

    return timeSpan;
}

std::uint64_t ComOperation::GetDataSize()
{
    std::uint64_t totalSize = 0;
    ULONG count = 0;
    FABRIC_OPERATION_DATA_BUFFER const * buffers = NULL;

    if (SUCCEEDED(GetData(&count, &buffers)) && NULL != buffers)
    {
        for (auto const & buffer : std::span(buffers, count))
        {
            totalSize += buffer.BufferSize;
        }
    }

    return totalSize;
}
    
} // end namespace ReplicationComponent
} // end namespace Reliability
