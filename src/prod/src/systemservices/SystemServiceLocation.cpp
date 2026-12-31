// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceMessageTypes.h"
#include "Common/Serializable.h"
import opensf.common.json;
#include "ExtractedEndpointList.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Transport;
using namespace SystemServices;

FABRIC_REPLICA_ID const SystemServiceLocation::ReplicaId_AnyReplica = 0;
std::int64_t const SystemServiceLocation::ReplicaInstance_AnyReplica = 0;

StringLiteral const TraceComponent("SystemServiceLocation");
StringLiteral const LocationFormat("{0}+{1}+{2}+{3}+{4}");

GlobalWString SystemServiceLocation::TokenDelimiter = make_global<std::wstring>(L"+");

SystemServiceLocation::SystemServiceLocation()
    : nodeInstance_()
    , partitionId_()
    , replicaId_(0)
    , replicaInstance_(0)
    , location_()
    , hostAddress_()
{
}

SystemServiceLocation::SystemServiceLocation(
    Federation::NodeInstance const & nodeInstance, 
    Common::Guid const & partitionId, 
    ::FABRIC_REPLICA_ID replicaId,
    std::int64_t replicaInstance)
    : nodeInstance_(nodeInstance)
    , partitionId_(partitionId)
    , replicaId_(replicaId)
    , replicaInstance_(replicaInstance)
    , location_()
    , hostAddress_()
{
    this->InitializeLocation();
}

SystemServiceLocation::SystemServiceLocation(
    Federation::NodeInstance const & nodeInstance, 
    Common::Guid const & partitionId, 
    ::FABRIC_REPLICA_ID replicaId,
    std::int64_t replicaInstance,
    std::wstring const & hostAddress)
    : nodeInstance_(nodeInstance)
    , partitionId_(partitionId)
    , replicaId_(replicaId)
    , replicaInstance_(replicaInstance)
    , location_()
    , hostAddress_(hostAddress)
{
    this->InitializeLocation();
}

void SystemServiceLocation::InitializeLocation()
{
    StringWriter writer(location_);

    // NodeInstance is used for routing
    // Partition/Replica IDs are used to uniquely identify service instance
    //
    writer.Write(
        LocationFormat,
        nodeInstance_,
        partitionId_,
        static_cast<std::int64_t>(replicaId_),
        replicaInstance_,
        hostAddress_);
}

ErrorCode SystemServiceLocation::Create(
    Federation::NodeInstance const & nodeInstance, 
    Common::Guid const & partitionId, 
    ::FABRIC_REPLICA_ID replicaId,
    std::int64_t replicaInstance,
    std::wstring const & hostAddress,
    /* [out] */ SystemServiceLocation & result)
{
    if (StringUtility::Contains<std::wstring>(hostAddress, TokenDelimiter))
    {
        WriteWarning(
            TraceComponent,
            "Host address cannot contain '{0}': address='{1}'",
            TokenDelimiter,
            hostAddress);

        return ErrorCodeValue::InvalidAddress;
    }

    result = SystemServiceLocation(nodeInstance, partitionId, replicaId, replicaInstance, hostAddress);

    return ErrorCodeValue::Success;
}

SystemServiceLocation & SystemServiceLocation::operator = (SystemServiceLocation && other)
{
    nodeInstance_ = std::move(other.nodeInstance_);
    partitionId_ = std::move(other.partitionId_);
    replicaId_ = std::move(other.replicaId_);
    replicaInstance_ = std::move(other.replicaInstance_);
    hostAddress_ = std::move(other.hostAddress_);
    location_ = std::move(other.location_);
    return *this;
}

bool SystemServiceLocation::operator == (SystemServiceLocation const & other)
{
    return (nodeInstance_ == other.nodeInstance_
        && partitionId_ == other.partitionId_
        && replicaId_ == other.replicaId_
        && replicaInstance_ == other.replicaInstance_
        && hostAddress_ == other.hostAddress_);
}

bool SystemServiceLocation::EqualsIgnoreInstances(SystemServiceLocation const & other) const
{
    return (partitionId_ == other.partitionId_ && replicaId_ == other.replicaId_);
}

SystemServiceFilterHeader SystemServiceLocation::CreateFilterHeader() const
{
    return SystemServiceFilterHeader(partitionId_, replicaId_, replicaInstance_);
}

bool SystemServiceLocation::TryParse(
    std::wstring const & serviceLocation,
    /* [out] */ SystemServiceLocation & result)
{
    return TryParse(serviceLocation, false, result);
}

bool SystemServiceLocation::TryParse(
    std::wstring const & serviceLocation,
    bool isFabSrvService,
    /* [out] */ SystemServiceLocation & result)
{
	std::wstring temp;
	if (isFabSrvService)
	{
		ExtractedEndpointList extractedEndpointList;
        if (!ExtractedEndpointList::FromString(serviceLocation, extractedEndpointList))
        {
            return false;
        }        

		if (!extractedEndpointList.GetFirstEndpoint(temp))
        {      
            return false;
        }
	}
	else
	{
		temp = serviceLocation;
	}
    
    std::vector<std::wstring> tokens;
	StringUtility::Split<std::wstring>(temp, tokens, TokenDelimiter);

    if (tokens.size() < 4)
    {
        Assert::TestAssert(
            "Could not parse service location '{0}'",
			temp);
        return false;
    }

    Federation::NodeInstance nodeInstance;
    if (!Federation::NodeInstance::TryParse(tokens[0], nodeInstance))
    {
        Assert::TestAssert(
            "Could not parse '{0}' as a node Instance",
            tokens[0]);
        return false;
    }

    Guid partitionId(tokens[1]);

    ::FABRIC_REPLICA_ID replicaId;
    if (!StringUtility::TryFromWString<std::int64_t>(tokens[2], replicaId))
    {
        Assert::TestAssert(
            "Could not parse '{0}' as a replica Id",
            tokens[2]);
        return false;
    }

    std::int64_t replicaInstance;
    if (!StringUtility::TryFromWString<std::int64_t>(tokens[3], replicaInstance))
    {
        Assert::TestAssert(
            "Could not parse '{0}' as a replica Instance",
            tokens[3]);
        return false;
    }

    std::wstring hostAddress;
    if (tokens.size() >= 5)
    {
        hostAddress = tokens[4];
    }

    result = SystemServiceLocation(nodeInstance, partitionId, replicaId, replicaInstance, hostAddress);

    return true;
}

void SystemServiceLocation::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w << location_;
}

std::string SystemServiceLocation::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{   
    std::size_t index = 0;
    std::string locationFormat("{0}+{1}+{2}+{3}+{4}");

    traceEvent.AddEventField<Federation::NodeInstance>(locationFormat, name + ".node", index);
    traceEvent.AddEventField<Guid>(locationFormat, name + ".partitionId", index);
    traceEvent.AddEventField<std::int64_t>(locationFormat, name + ".replicaId", index);
    traceEvent.AddEventField<std::int64_t>(locationFormat, name + ".replicaInstance", index);
    traceEvent.AddEventField<std::wstring>(locationFormat, name + ".hostAddress", index);

    return locationFormat;
}

void SystemServiceLocation::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<Federation::NodeInstance>(nodeInstance_);
    context.Write<Guid>(partitionId_);
    context.Write<std::int64_t>(static_cast<std::int64_t>(replicaId_));
    context.Write<std::int64_t>(replicaInstance_);
    context.Write<std::wstring>(hostAddress_);
}
