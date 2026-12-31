#pragma once

#include <cstdint>
#include <set>
#include <string>

namespace Reliability::LoadBalancingComponent
{
    void WritePLBDump(std::uint16_t contextSequenceId, std::wstring const & text);
    std::wstring FormatUpgradeDomains(std::set<std::wstring> const & domains);
}
