// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"

import std;
import opensf.common.tracing;
import opensf.servicemodel.events;
import opensf.servicemodel.naming;

using namespace Common;
using namespace Naming;

NamedRepartitionDescription::NamedRepartitionDescription()
    : RepartitionDescription(PartitionKind::Named)
    , namesToAdd_()
    , namesToRemove_()
{
}

NamedRepartitionDescription::NamedRepartitionDescription(std::vector<std::wstring> && toAdd, std::vector<std::wstring> && toRemove)
    : RepartitionDescription(PartitionKind::Named)
    , namesToAdd_(std::move(toAdd))
    , namesToRemove_(std::move(toRemove))
{
}

NamedRepartitionDescription::NamedRepartitionDescription(std::vector<std::wstring> const & toAdd, std::vector<std::wstring> const & toRemove)
    : RepartitionDescription(PartitionKind::Named)
    , namesToAdd_(toAdd)
    , namesToRemove_(toRemove)
{
}

NamedRepartitionDescription::NamedRepartitionDescription(NamedRepartitionDescription && other)
    : RepartitionDescription(PartitionKind::Named)
    , namesToAdd_(std::move(other.namesToAdd_))
    , namesToRemove_(std::move(other.namesToRemove_))
{
}

void NamedRepartitionDescription::OnWriteToEtw(std::uint16_t contextSequenceId) const
{
    ServiceModel::ServiceModelEventSource::Trace->NamedRepartitionDescription(
        contextSequenceId,
        wformatString(namesToAdd_), 
        wformatString(namesToRemove_));
}

void NamedRepartitionDescription::WriteTo(/* [in] */ Common::TextWriter& w, Common::FormatOptions const&) const
{
    w << "toAdd=" << namesToAdd_;
    w << ", toRemove=" << namesToRemove_;
}
