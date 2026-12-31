// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/TraceEventContext.h"
#include "Common/flags.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.failover;

using namespace Common;
using namespace ServiceModel;
using namespace Reliability;

ServiceNotificationFilter::ServiceNotificationFilter()
    : filterId_(0)
    , name_()
    , flags_()
{
}

ServiceNotificationFilter::ServiceNotificationFilter(ServiceNotificationFilter const & other)
    : filterId_(other.filterId_)
    , name_(other.name_)
    , flags_(other.flags_)
{
}

ServiceNotificationFilter::ServiceNotificationFilter(ServiceNotificationFilter && other)
    : filterId_(std::move(other.filterId_))
    , name_(std::move(other.name_))
    , flags_(std::move(other.flags_))
{
}

ServiceNotificationFilter::ServiceNotificationFilter(
    NamingUri const & name,
    ServiceNotificationFilterFlags const & flags)
    : filterId_(0)
    , name_(name)
    , flags_(flags)
{
}

ErrorCode ServiceNotificationFilter::FromPublicApi(
    FABRIC_SERVICE_NOTIFICATION_FILTER_DESCRIPTION const & publicDescription)
{
    auto error = NamingUri::TryParse(publicDescription.Name, "Name", name_);
    if (!error.IsSuccess())
    {
        return error;
    }

    flags_.FromPublicApi(publicDescription.Flags);

    return ErrorCodeValue::Success;
}

std::string ServiceNotificationFilter::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{   
    std::string format = "(id={0} name={1} flags={2})";
    std::size_t index = 0;

    traceEvent.AddEventField<std::uint64_t>(format, name + ".filterId", index);
    traceEvent.AddEventField<Uri>(format, name + ".name", index);
    traceEvent.AddEventField<unsigned int>(format, name + ".flags", index);

    return format;
}

void ServiceNotificationFilter::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<std::uint64_t>(filterId_);
    context.Write<NamingUri>(name_);
    context.Write<unsigned int>(*flags_);
}

void ServiceNotificationFilter::WriteTo(/* [in] */ Common::TextWriter& writer, Common::FormatOptions const&) const
{
    writer.Write(
        "(id={0} name={1} flags={2})",
        filterId_,
        name_,
        flags_);
}
