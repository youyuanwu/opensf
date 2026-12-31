// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceEventWriter.h"

import std;
import opensf.common.tracing;
import opensf.healthmanager.entities;

using namespace Common;
using namespace Federation;
using namespace Management::HealthManager;

SequenceStreamRequestContext::SequenceStreamRequestContext(
    Store::ReplicaActivityId const & replicaActivityId,
    Common::AsyncOperationSPtr const & owner,
    /* [in] */ ISequenceStreamRequestContextProcessor & requestProcessor,
    SequenceStreamInformation && sequenceStream)
    : RequestContext(replicaActivityId, owner)
    , sequenceStream_(std::move(sequenceStream))
    , requestProcessor_(requestProcessor)
{
}

SequenceStreamRequestContext::SequenceStreamRequestContext(SequenceStreamRequestContext && other)
    : RequestContext(std::move(other))
    , sequenceStream_(std::move(other.sequenceStream_))
    , requestProcessor_(other.requestProcessor_)
{
}

SequenceStreamRequestContext & SequenceStreamRequestContext::operator = (SequenceStreamRequestContext && other)
{
    if (this != &other)
    {
        sequenceStream_ = std::move(other.sequenceStream_);
        requestProcessor_ = other.requestProcessor_;
    }

    RequestContext::operator=(std::move(other));
    return *this;
}

SequenceStreamRequestContext::~SequenceStreamRequestContext()
{
}

void SequenceStreamRequestContext::OnRequestCompleted()
{
    requestProcessor_.OnSequenceStreamProcessed(this->Owner, *this, this->Error);
}

void SequenceStreamRequestContext::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write(
        "{0}:SequenceStreamContext({1}+{2}:{3} [{4}, {5}), invalidate:{6})", 
        this->ReplicaActivityId,
        sequenceStream_.SourceId,
        wformatString(sequenceStream_.Kind),
        sequenceStream_.Instance,
        sequenceStream_.FromLsn,
        sequenceStream_.UpToLsn,
        sequenceStream_.InvalidateLsn);
}

void SequenceStreamRequestContext::WriteToEtw(std::uint16_t contextSequenceId) const
{
    HMCommonEvents::Trace->SequenceStreamRequestContextTrace(
        contextSequenceId,
        this->ReplicaActivityId,
        0, /*TODO: remove, not used*/
        sequenceStream_.SourceId,
        wformatString(sequenceStream_.Kind),
        sequenceStream_.Instance,
        sequenceStream_.FromLsn,
        sequenceStream_.UpToLsn,
        sequenceStream_.InvalidateLsn);
}

std::size_t SequenceStreamRequestContext::EstimateSize() const
{
    return sequenceStream_.EstimateSize();
}
