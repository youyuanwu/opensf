#include <cstdint>
#include "Common/ScopedHeap.h"

import std;
import boost.ut;
import opensf.fabrictypes.internal;
import opensf.common.error;
import opensf.common.serialization;
import opensf.servicemodel.security;
import opensf.win32.security;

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
            constexpr auto mask = opensf::win32::GenericRead | opensf::win32::FileReadData;
            static_assert(~mask == 0x7ffffffeu);
            FABRIC_SECURITY_ACE entry{FABRIC_SECURITY_ACE_TYPE_ALLOWED, &principal, mask, nullptr};
            FABRIC_SECURITY_ACL input{1, &entry, nullptr};
            FabricAcl acl;
            expect(FabricAcl::FromPublic(&input, acl).IsSuccess()) << fatal;

            std::vector<std::byte> bytes;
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
            expect(output.AceItems[0].AccessMask == 0x80000001u);
            expect(output.AceItems[0].Principal->Kind == principal.Kind);
        };
    };
}
