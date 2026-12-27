#pragma once

#include <set>
#include <string>
#include "Common/IntegerTypes.h"

namespace Reliability::LoadBalancingComponent
{
    void WritePLBDump(uint16 contextSequenceId, std::wstring const & text);
    std::wstring FormatUpgradeDomains(std::set<std::wstring> const & domains);
}
