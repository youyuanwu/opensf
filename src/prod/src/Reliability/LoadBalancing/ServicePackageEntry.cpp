// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"

import std;
import opensf.common.formatting;
import opensf.loadbalancing.descriptions;
import opensf.loadbalancing.entries;

using namespace Reliability::LoadBalancingComponent;
using namespace Common;

GlobalWString const ServicePackageEntry::TraceDescription = make_global<std::wstring>(L"[ServicePackageEntries]\r\n#servicePackageName loads");

ServicePackageEntry::ServicePackageEntry(
    std::wstring const & name,
    LoadEntry && loads,
    std::vector<std::wstring> && images)
    : name_(name),
    loads_(std::move(loads)),
    containerImages_(std::move(images))
{
}

ServicePackageEntry::ServicePackageEntry(ServicePackageEntry && other)
    : name_(std::move(other.name_)),
    loads_(std::move(other.loads_)),
    containerImages_(std::move(other.containerImages_))
{
}

ServicePackageEntry & ServicePackageEntry::operator=(ServicePackageEntry && other)
{
    if (this != &other)
    {
        name_ = std::move(other.name_);
        loads_ = std::move(other.loads_);
        containerImages_ = std::move(other.containerImages_);
    }
    return *this;
}

void ServicePackageEntry::WriteTo(Common::TextWriter & writer, Common::FormatOptions const &) const
{
    writer.Write("{0} {1} {2}", name_, loads_, containerImages_);
}

void ServicePackageEntry::WriteToEtw(std::uint16_t contextSequenceId) const
{
    WritePLBDump(contextSequenceId, wformatString(*this));
}
