// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Guid.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"
#include "BoundedSet.h"

import std;
import opensf.common.formatting;
import opensf.loadbalancing.descriptions;
import opensf.loadbalancing.entries;

using namespace std;
using namespace Common;
using namespace Reliability::LoadBalancingComponent;

template<typename T>
void BoundedSet<T>::WriteTo(Common::TextWriter& writer, Common::FormatOptions const&) const
{
    writer.Write("[");
    for (auto it = elements_.begin(); it != elements_.end(); ++it)
    {
        writer.Write("{0} ", Dereference(*it));
    }
    writer.Write("]");
}

template<typename T>
void BoundedSet<T>::WriteToEtw(std::uint16_t contextSequenceId) const
{
    WritePLBDump(contextSequenceId, wformatString(*this));
}

namespace Reliability
{
    namespace LoadBalancingComponent
    {
        template class BoundedSet<PlacementReplica const*>;
        template class BoundedSet<Common::Guid>;
    }
}
