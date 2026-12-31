// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringUtility.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "ServiceModel/federation/NodeId.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;

void NodeInstance::WriteTo(TextWriter& w, FormatOptions const&) const
{
    w.Write("{0}:{1}", id_, instanceId_);
}

std::wstring NodeInstance::ToString() const
{
    return wformatString(*this);
}

std::string NodeInstance::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "{0}:{1}";
    std::size_t index = 0;

    traceEvent.AddEventField<Federation::NodeId>(format, name + ".id", index);
    traceEvent.AddEventField<std::uint64_t>(format, name + ".instance", index);
            
    return format;
}

void NodeInstance::FillEventData(TraceEventContext & context) const
{
    context.Write<Federation::NodeId>(id_);
    context.Write<std::uint64_t>(instanceId_);
}

bool NodeInstance::TryParse(std::wstring const & data, /* [out] */ NodeInstance & nodeInstance)
{
    std::size_t splitLoc = data.find(L":", 0);
    if (splitLoc == std::wstring::npos || splitLoc == 0 || splitLoc == data.size() - 1)
    {
        return false;
    }
            
    std::wstring nodeIdStr = data.substr(0, splitLoc);
    std::wstring iIdStr = data.substr(splitLoc + 1);

    std::uint64_t instanceId;
    if (!StringUtility::TryFromWString<std::uint64_t>(iIdStr, instanceId))
    {
        return false; 
    }

    NodeId id;
    if (!NodeId::TryParse(nodeIdStr, id))
    {
        return false;
    }
            
    nodeInstance = NodeInstance(id, instanceId);
    return true;
}
