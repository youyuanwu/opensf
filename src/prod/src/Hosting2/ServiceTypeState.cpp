// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.hosting.registration;

using namespace Common;
using namespace Hosting2;

ServiceTypeState::ServiceTypeState()
    : Status(ServiceTypeStatus::Invalid),
    RuntimeId(),
    CodePackageName(),
    HostId(),
    FailureId(),
    LastSequenceNumber(0)
{
}

ServiceTypeState::ServiceTypeState(
    ServiceTypeStatus::Enum status, 
    std::uint64_t lastSequenceNumber)
    : Status(status),
    RuntimeId(),
    CodePackageName(),
    HostId(),
    FailureId(),
    LastSequenceNumber(lastSequenceNumber)
{
}

ServiceTypeState::ServiceTypeState(ServiceTypeState const & other)
    : Status(other.Status),
    RuntimeId(other.RuntimeId),
    CodePackageName(other.CodePackageName),
    HostId(other.HostId),
    FailureId(other.FailureId),
    LastSequenceNumber(other.LastSequenceNumber)
{
}

ServiceTypeState::ServiceTypeState(ServiceTypeState && other)
    : Status(other.Status),
    RuntimeId(std::move(other.RuntimeId)),
    CodePackageName(std::move(other.CodePackageName)),
    HostId(std::move(other.HostId)),
    FailureId(std::move(other.FailureId)),
    LastSequenceNumber(other.LastSequenceNumber)
{
}

ServiceTypeState const & ServiceTypeState::operator = (ServiceTypeState const & other)
{
    if (this != & other)
    {
        this->Status = other.Status;
        this->RuntimeId = other.RuntimeId;
        this->CodePackageName = other.CodePackageName;
        this->HostId = other.HostId;
        this->FailureId = other.FailureId;
        this->LastSequenceNumber = other.LastSequenceNumber;
    }

    return *this;
}

ServiceTypeState const & ServiceTypeState::operator = (ServiceTypeState && other)
{
    if (this != & other)
    {
        this->Status = other.Status;
        this->RuntimeId = std::move(other.RuntimeId);
        this->CodePackageName = std::move(other.CodePackageName);
        this->HostId = std::move(other.HostId);
        this->FailureId = std::move(other.FailureId);
        this->LastSequenceNumber = other.LastSequenceNumber;
    }

    return *this;
}

void ServiceTypeState::WriteTo(TextWriter& w, FormatOptions const&) const
{
    w.Write("{ ");
    w.Write("Status={0},", Status);
    w.Write("RuntimeId={0},", RuntimeId);
    w.Write("CodePackageName={0},", CodePackageName);
    w.Write("HostId={0},", HostId);
    w.Write("FailureId={0},", FailureId);
    w.Write("LastSequenceNumber={0}", LastSequenceNumber);
    w.Write("}");
}
