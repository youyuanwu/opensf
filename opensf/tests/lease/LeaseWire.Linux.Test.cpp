#include "Lease/linux/LeaseTypes.h"
#include <cerrno>

import std;
import boost.ut;
import opensf.os.error;

namespace
{
    using namespace boost::ut;

    const suite<"LeaseWire"> tests = []
    {
        "LeaseWire/MissingDurationsReplaceStaleDriverError"_test = []
        {
            TRANSPORT_LISTEN_ENDPOINT endpoint{};
            HANDLE agent = nullptr;
            errno = ERROR_IO_PENDING;
            auto app = RegisterLeasingApplication(&endpoint, L"invalid", nullptr, 2000, 10000, 3, 2,
                nullptr, 1000, [](PVOID) {}, [](LPCWSTR, PVOID) {}, nullptr, nullptr, nullptr, nullptr, &agent);
            auto error = opensf::os::last_error();
            auto raw = errno;
            expect(app == nullptr && agent == nullptr);
            expect(error == ERROR_INVALID_PARAMETER && raw == ERROR_INVALID_PARAMETER);
        };

        "LeaseWire/EndpointKeepsItsUtf16TerminatorAndPort"_test = []
        {
            TRANSPORT_LISTEN_ENDPOINT endpoint{};
            endpoint.Address[0] = L'a';
            endpoint.ResolveType = AF_INET;
            endpoint.Port = 20018;
            constexpr BYTE expected[]{'a', 0, 0, 0, 2, 0, 0x32, 0x4e};
            constexpr ULONG size = sizeof(expected);
            BYTE storage[size + 1]{};
            auto bytes = storage + 1;
            expect(NT_SUCCESS(SerializeMessageListenEndPoint(&endpoint, bytes, size))) << fatal;
            expect(std::memcmp(bytes, expected, size) == 0);
            TRANSPORT_LISTEN_ENDPOINT restored{};
            expect(NT_SUCCESS(DeserializeMessageListenEndPoint(&restored, bytes, size))) << fatal;
            expect(restored.Address[0] == L'a' && restored.Address[1] == 0);
            expect(restored.ResolveType == AF_INET && restored.Port == endpoint.Port);
            expect(!NT_SUCCESS(SerializeMessageListenEndPoint(&endpoint, bytes, 1)));
            expect(!NT_SUCCESS(DeserializeMessageListenEndPoint(&restored, bytes, size - 1)));
        };

        "LeaseWire/IdentifierListHonorsDeclaredBounds"_test = []
        {
            LEASE_RELATIONSHIP_IDENTIFIER_SET input, output;
            auto item = LeaseRelationshipIdentifierConstructor(L"a", L"bb");
            expect(item != nullptr) << fatal;
            KFinally([&] {
                LeaseRelationshipIdentifierDestructor(item);
                for (auto id : output) LeaseRelationshipIdentifierDestructor(id);
            });
            input.insert(item);
            constexpr ULONG size = 4 * sizeof(ULONG) + sizeof(L"a") + sizeof(L"bb");
            BYTE storage[size + 1]{};
            auto bytes = storage + 1;
            expect(!NT_SUCCESS(SerializeLeaseRelationshipIdentifierList(input, bytes, 1, size - 1)));
            expect(NT_SUCCESS(SerializeLeaseRelationshipIdentifierList(input, bytes, 1, size))) << fatal;
            for (ULONG length = 0; length < size; ++length)
                expect(!NT_SUCCESS(DeserializeLeaseRelationshipIdentifierList(output, bytes, length)));
            expect(output.empty());
            expect(NT_SUCCESS(DeserializeLeaseRelationshipIdentifierList(output, bytes, size))) << fatal;
            expect(output.size() == 1 && output.find(item) != output.end());
            ULONG truncated = size - 1;
            std::memcpy(bytes, &truncated, sizeof(truncated));
            expect(!NT_SUCCESS(DeserializeLeaseRelationshipIdentifierList(output, bytes, size)));
        };
    };
}
