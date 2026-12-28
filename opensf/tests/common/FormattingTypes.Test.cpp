#include "Common/VariableArgument.h"
#include "Common/Guid.h"
#include "Common/ServiceInfoUtility.h"

#if defined(GUID_DEFINED) || defined(__IUnknown_INTERFACE_DEFINED__) || defined(FAILED)
#error Formatting and GUID headers must not include PAL
#endif

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.win32types;

namespace
{
    using namespace Common;
    using boost::ut::expect;

    boost::ut::suite<"FormattingTypes"> const tests = []
    {
        using boost::ut::operator""_test;

        "FormattingTypes/XmlAndSdkOverloads"_test = []
        {
            FABRIC_EPOCH epoch{42, 16, nullptr};
            expect(wformatString("{0} {1} {2} {3}", XmlNodeType_EndElement,
                FABRIC_HEALTH_STATE_WARNING, epoch, std::numeric_limits<uint32>::max())
                == L"XmlNodeType_EndElement Warning 42.10 4294967295");
        };

        "FormattingTypes/PartitionIdPreservesGuidBytes"_test = []
        {
            FABRIC_PARTITION_ID id{0xabcdef01, 0x1234, 0x5678, {0x90, 0xab, 0xcd, 0xef, 1, 2, 3, 4}};
            FABRIC_NAMED_PARTITION_INFORMATION named{id, L"partition", nullptr};
            FABRIC_SERVICE_PARTITION_INFORMATION partition{FABRIC_SERVICE_PARTITION_KIND_NAMED, &named};
            Guid guid(ServiceInfoUtility::GetPartitionId(&partition));
            std::vector<unsigned char> bytes;
            guid.ToBytes(bytes);
            expect(Guid(bytes) == guid);
            expect(wformatString("{0}", guid) == L"abcdef01-1234-5678-90ab-cdef01020304");
        };
    };
}
