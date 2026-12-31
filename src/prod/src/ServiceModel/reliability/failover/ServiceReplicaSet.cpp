// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.serialization;
import opensf.common.tracing;
import opensf.servicemodel.failover;

using namespace Common;
using namespace Reliability;

INITIALIZE_SIZE_ESTIMATION(ServiceReplicaSet)

GlobalWString InvalidPrimaryTrace = make_global<std::wstring>(L"Primary=[-invalid-], ");
GlobalWString SecondariesTrace = make_global<std::wstring>(L"Secondaries");
GlobalWString ReplicasTrace = make_global<std::wstring>(L"Replicas");

ServiceReplicaSet::ServiceReplicaSet()
    : isStateful_(false),
    isPrimaryLocationValid_(false),
    primaryLocation_(),
    replicaLocations_(),
    lookupVersion_(0)
{
}

ServiceReplicaSet::ServiceReplicaSet(
    bool isStateful,
    bool isPrimaryLocationValid,
    std::wstring && primaryLocation,
    std::vector<std::wstring> && replicaLocations,
    std::int64_t lookupVersion)
    : isStateful_(isStateful),
    isPrimaryLocationValid_(isPrimaryLocationValid),
    primaryLocation_(std::move(primaryLocation)),
    replicaLocations_(std::move(replicaLocations)),
    lookupVersion_(lookupVersion)
{
}

ServiceReplicaSet::ServiceReplicaSet(ServiceReplicaSet const & other)
    : isStateful_(other.isStateful_),
    isPrimaryLocationValid_(other.isPrimaryLocationValid_),
    primaryLocation_(other.primaryLocation_),
    replicaLocations_(other.replicaLocations_),
    lookupVersion_(other.lookupVersion_)
{
}

ServiceReplicaSet & ServiceReplicaSet::operator=(ServiceReplicaSet const & other)
{
    if (this != &other)
    {
        isStateful_ = other.isStateful_;
        isPrimaryLocationValid_ = other.isPrimaryLocationValid_;
        primaryLocation_ = other.primaryLocation_;
        replicaLocations_ = other.replicaLocations_;
        lookupVersion_ = other.lookupVersion_;
    }

    return *this;
}
        
ServiceReplicaSet::ServiceReplicaSet(ServiceReplicaSet && other)
    : isStateful_(std::move(other.isStateful_)),
        isPrimaryLocationValid_(std::move(other.isPrimaryLocationValid_)),
        primaryLocation_(std::move(other.primaryLocation_)),
        replicaLocations_(std::move(other.replicaLocations_)),
        lookupVersion_(std::move(other.lookupVersion_))
{
}

ServiceReplicaSet & ServiceReplicaSet::operator=(ServiceReplicaSet && other)
{
    if (this != &other)
    {
        isStateful_ = std::move(other.isStateful_);
        isPrimaryLocationValid_ = std::move(other.isPrimaryLocationValid_);
        primaryLocation_ = std::move(other.primaryLocation_);
        replicaLocations_ = std::move(other.replicaLocations_);
        lookupVersion_ = std::move(other.lookupVersion_);
    }

    return *this;
}

bool ServiceReplicaSet::IsEmpty() const
{
    if (IsStateful)
    {
        return !IsPrimaryLocationValid && SecondaryLocations.size() == 0;
    }
    else
    {
        return ReplicaLocations.size() == 0;
    }
}

bool ServiceReplicaSet::operator == (ServiceReplicaSet const & other) const
{
    bool equals = true;

    equals = isStateful_ == other.isStateful_;
    if (!equals) { return equals; }

    equals = isPrimaryLocationValid_ == other.isPrimaryLocationValid_;
    if (!equals) { return equals; }

    equals = primaryLocation_ == other.primaryLocation_;
    if (!equals) { return equals; }

    equals = replicaLocations_.size() == other.replicaLocations_.size();
    if (!equals) { return equals; }

    for (auto ix=0; ix<replicaLocations_.size(); ++ix)
    {
        equals = replicaLocations_[ix] == other.replicaLocations_[ix];
        if (!equals) { return equals; }
    }

    equals = lookupVersion_ == other.lookupVersion_;
    return equals;
}

bool ServiceReplicaSet::operator != (ServiceReplicaSet const & other) const
{
    return !(*this == other);
}

void ServiceReplicaSet::WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const
{
    if (isStateful_)
    {
        if (isPrimaryLocationValid_)
        {
            w.WriteLine("Primary: {0}", primaryLocation_);
        }

        w.WriteLine("Secondaries:");
        for (std::wstring const& secondaryLocation : replicaLocations_)
        {
            w.WriteLine("  {0}", secondaryLocation);
        }
    }
    else
    {
        w.WriteLine("Replicas:");
        for (std::wstring const& replicaLocation : replicaLocations_)
        {
            w.WriteLine("  {0}", replicaLocation);
        }
    }
            
    w.WriteLine("Version: {0}", lookupVersion_);
}

std::string ServiceReplicaSet::AddField(Common::TraceEvent &traceEvent, std::string const& name)
{
    traceEvent.AddField<std::wstring>(name + ".primary");
    traceEvent.AddField<std::wstring>(name + ".replicaType");
    traceEvent.AddField<std::wstring>(name + ".replicas");
    traceEvent.AddField<std::int64_t>(name + ".version");
    return "{0}{1}=[{2}], Version={3}";
}
         
void ServiceReplicaSet::FillEventData(TraceEventContext &context) const
{
    if (isStateful_)
    {
        if (isPrimaryLocationValid_)
        {
            context.WriteCopy(wformatString("Primary=[{0}], ", primaryLocation_));
        }
        else
        {
            context.Write<std::wstring>(*InvalidPrimaryTrace);
        }

        context.Write<std::wstring>(*SecondariesTrace);
    }
    else
    {
        context.Write<std::wstring>(L"");
        context.Write<std::wstring>(*ReplicasTrace);
    }

    std::wstring replicas;
    StringWriter writer(replicas);
    bool isFirst = true;
    for (auto it = replicaLocations_.begin(); it != replicaLocations_.end(); ++it)
    {
        if (!isFirst)
        {
            writer << L", ";
        }
        else
        {
            isFirst = false;
        }

        writer << L"'" << *it << L"'";
    }

    context.WriteCopy<std::wstring>(replicas);

    context.Write<std::int64_t>(lookupVersion_);
}

