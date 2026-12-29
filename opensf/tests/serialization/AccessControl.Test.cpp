#include <cstdint>
#include <ostream>
#include <vector>
#include "Common/ScopedHeap.h"
#include "ServiceModel/InternalFabricTypes.h"

import boost.ut;
import opensf.common.error;
import opensf.common.serialization;
import opensf.servicemodel.security;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    boost::ut::suite<"AccessControlModel"> const tests = []
    {
        using namespace boost::ut;
        using namespace AccessControl;

        "AccessControlModel/PrincipalAndHighAccessBitSurviveSerialization"_test = []
        {
            FABRIC_SECURITY_X509_PRINCIPAL_IDENTIFIER name{L"worker", nullptr};
            FABRIC_SECURITY_PRINCIPAL_IDENTIFIER principal{FABRIC_SECURITY_PRINCIPAL_IDENTIFIER_KIND_X509, &name};
            FABRIC_SECURITY_ACE entry{FABRIC_SECURITY_ACE_TYPE_ALLOWED, &principal, 0x80000001u, nullptr};
            FABRIC_SECURITY_ACL input{1, &entry, nullptr};
            FabricAcl acl;
            expect(FabricAcl::FromPublic(&input, acl).IsSuccess()) << fatal;

            std::vector<std::uint8_t> bytes;
            expect(Common::FabricSerializer::Serialize(&acl, bytes).IsSuccess()) << fatal;
            FabricAcl restored;
            expect(Common::FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(restored.AccessCheckX509(L"worker", 0x80000000u));
            expect(!restored.AccessCheckX509(L"worker", 2u));
            expect(!restored.AccessCheckX509(L"other", 1u));

            Common::ScopedHeap heap;
            FABRIC_SECURITY_ACL output{};
            restored.ToPublic(heap, output);
            expect(output.AceCount == 1u) << fatal;
            expect(output.AceItems[0].AccessMask == entry.AccessMask);
            expect(output.AceItems[0].Principal->Kind == principal.Kind);
        };
    };
}
