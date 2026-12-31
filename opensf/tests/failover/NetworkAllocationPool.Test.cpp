#include "Common/DateTime.h"
#include "Common/StringCollection.h"
#include "Common/RwLock.h"
#include "Transport/MessageTypes.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Reliability/Failover/fm/NetworkStoreTypes.h"

import std;
import boost.ut;
import opensf.common.components;
import opensf.win32.errors;

namespace
{
    using namespace boost::ut;
    using Management::NetworkInventoryManager::NIMIPv4AllocationPool;

    const suite<"NetworkAllocationPool"> tests = []
    {
        "NetworkAllocationPool/IPv4ScalarsUseHostOrder"_test = []
        {
            auto check = [](std::wstring const & text, unsigned expected) {
                unsigned value = 0;
                expect(NIMIPv4AllocationPool::GetScalarFromIpAddress(text, value).IsSuccess()) << fatal;
                expect(eq(value, expected));
                expect(NIMIPv4AllocationPool::GetIpString(value) == text);
            };
            check(L"0.0.0.0", 0);
            check(L"192.0.2.1", 0xc0000201u);
            check(L"255.255.255.255", 0xffffffffu);
        };

        "NetworkAllocationPool/RejectsMalformedIPv4WithoutChangingOutput"_test = []
        {
            for (auto const & text : std::vector<std::wstring>{
                L"", L"::1", L"192.0.2.256", L"127.1", L"1.2.3.4:80", L"\u0131.2.3.4",
                std::wstring(L"1.2.3.4\0x", 9)})
            {
                unsigned value = 42;
                auto error = NIMIPv4AllocationPool::GetScalarFromIpAddress(text, value);
                expect(error.IsWin32Error(opensf::win32::SocketInvalidArgument));
                expect(eq(value, 42u));
            }
        };
    };
}
