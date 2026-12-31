// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "NamingTcpMessageImports.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Reliability;
using namespace ServiceModel;

ReportFaultRequestMessageBody::ReportFaultRequestMessageBody()
: nodeName_(),
  faultType_(FaultType::Invalid),
  replicaId_(0),
  partitionId_(Guid::Empty()),
  isForce_(false),
  activityDescription_()
{
}

ReportFaultRequestMessageBody::ReportFaultRequestMessageBody(
    std::wstring const & nodeName,
    FaultType::Enum faultType,
    std::int64_t replicaId,
    Guid const & partitionId,
    bool isForce,
    Common::ActivityDescription const & activityDescription)
: nodeName_(std::move(nodeName)),
  faultType_(faultType),
  replicaId_(replicaId),
  partitionId_(partitionId),
  isForce_(isForce),
  activityDescription_(activityDescription)
{
}

ReportFaultRequestMessageBody::ReportFaultRequestMessageBody(ReportFaultRequestMessageBody && other)
: nodeName_(std::move(other.nodeName_)),
  faultType_(std::move(other.faultType_)),
  replicaId_(std::move(other.replicaId_)),
  partitionId_(std::move(other.partitionId_)),
  isForce_(std::move(other.isForce_)),
  activityDescription_(std::move(other.activityDescription_))
{
}

ReportFaultRequestMessageBody & ReportFaultRequestMessageBody::operator=(ReportFaultRequestMessageBody && other)
{
    if (this != &other)
    {
        nodeName_ = std::move(other.nodeName_);
        faultType_ = std::move(other.faultType_);
        replicaId_ = std::move(other.replicaId_);
        partitionId_ = std::move(other.partitionId_);
        isForce_ = std::move(other.isForce_);
        activityDescription_ = std::move(other.activityDescription_);
    }

    return *this;
}


std::string ReportFaultRequestMessageBody::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "Node = {0} Partition = {1} Replica = {2} FaultType = {3} IsForce = {4} ActivityDescription = {5}";
    std::size_t index = 0;

    traceEvent.AddEventField<std::wstring>(format, name + ".node", index);
    traceEvent.AddEventField<Guid>(format, name + ".guid", index);
    traceEvent.AddEventField<std::int64_t>(format, name + ".replica", index);
    traceEvent.AddEventField<FaultType::Trace>(format, name + ".faultType", index);
    traceEvent.AddEventField<bool>(format, name + ".isForce", index);
    traceEvent.AddEventField<Common::ActivityDescription>(format, name + ".activityDescription", index);

    return format;
}

void ReportFaultRequestMessageBody::FillEventData(TraceEventContext & context) const
{
    context.Write(nodeName_);
    context.Write(partitionId_);
    context.Write(replicaId_);
    context.WriteCopy<unsigned int>(static_cast<unsigned int>(faultType_));
    context.Write(isForce_);
    context.Write(activityDescription_);
}

void ReportFaultRequestMessageBody::WriteTo(TextWriter& w, FormatOptions const &) const
{
    w.Write("Node = {0} Partition = {1} Replica = {2} FaultType = {3} IsForce = {4} ActivityDescription = {5}", nodeName_, partitionId_, replicaId_, faultType_, isForce_, activityDescription_);
}
