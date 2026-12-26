// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#include "ServiceModel/reliability/failover/GenerationNumber.h"
#include <cstddef>
#include <string>
#include "Common/Formatter.h"
#include "Common/IntegerTypes.h"
#include "Common/TextWriter.h"
#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "Common/VariableArgument.h" // IWYU pragma: keep
#include "ServiceModel/federation/NodeId.h"

using namespace Reliability;
using namespace Federation;
    
GenerationNumber const GenerationNumber::Zero = GenerationNumber();

GenerationNumber::GenerationNumber()
    :   generation_(0),
        owner_(NodeId::MinNodeId)
{
}

GenerationNumber::GenerationNumber(int64 generation, NodeId const & owner)
    :   generation_(generation),
        owner_(owner)
{ 
}

GenerationNumber::GenerationNumber(GenerationNumber const & oldGeneration, NodeId const & owner)
    :   generation_(oldGeneration.generation_ + 1),
        owner_(owner)
{
}


bool GenerationNumber::operator==(GenerationNumber const & other) const
{
    return (generation_ == other.generation_ && owner_ == other.owner_);
}

bool GenerationNumber::operator!=(GenerationNumber const & other) const
{
    return !(*this == other);
}

bool GenerationNumber::operator<(GenerationNumber const & other) const
{
    return ((generation_ < other.generation_) ||
        (generation_ == other.generation_ && owner_ < other.owner_));
}

bool GenerationNumber::operator>(GenerationNumber const & other) const
{
    return ((generation_ > other.generation_) ||
        (generation_ == other.generation_ && owner_ > other.owner_));
}

bool GenerationNumber::operator<=(GenerationNumber const & other) const
{
    return !(*this > other);
}

bool GenerationNumber::operator>=(GenerationNumber const & other) const
{
    return !(*this < other);
}

std::wstring GenerationNumber::ToString() const
{
    std::wstring str;
    Common::StringWriter writer(str);
    WriteTo(writer, Common::FormatOptions(0, false, ""));
    return str;
}

void GenerationNumber::WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const
{
    w.Write("{0}:{1}", generation_, owner_);
}

std::string GenerationNumber::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "{0}:{1}";
    size_t index = 0;

    traceEvent.AddEventField<int64>(format, name + ".generation", index);
    traceEvent.AddEventField<Federation::NodeId>(format, name + ".owner", index);
    return format;
}

void GenerationNumber::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<int64>(generation_);
    context.Write<Federation::NodeId>(owner_);
}
