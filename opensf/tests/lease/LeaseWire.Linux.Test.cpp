#include "Lease/linux/LeaseTypes.h"
#include "Common/TimeSpan.h"
#include <cerrno>
#include <kfinally.h>

import std;
import boost.ut;
import opensf.os.error;

namespace
{
    using namespace boost::ut;

    const suite<"LeaseWire"> tests = []
    {
        "LeaseWire/LongGrantPreservesExpirationTicks"_test = []
        {
            LEASE_AGENT_CONTEXT agent{};
            agent.IsInDelayTimer = false;
            LEASE_RELATIONSHIP_CONTEXT relationship{};
            REMOTE_LEASE_AGENT_CONTEXT remote{};
            remote.State = OPEN;
            remote.LeaseRelationshipContext = &relationship;
            agent.RemoteLeaseAgentContextHashTable.insert(&remote);
            LEASING_APPLICATION_CONTEXT app{};
            wchar_t name[] = L"long-grant";
            app.LeasingApplicationIdentifier = name;
            app.LeaseAgentContext = &agent;
            app.GlobalLeaseExpireTime.QuadPart = INT64_MAX;
            app.LastGrantExpireTime.QuadPart = INT64_MAX;

            LARGE_INTEGER before, after;
            GetCurrentTime(&before);
            relationship.SubjectSuspendTime.QuadPart = before.QuadPart + Common::TimeSpan::TicksPerHour;
            constexpr std::int32_t request = 300'000;
            constexpr auto ticks = request * Common::TimeSpan::TicksPerMillisecond;
            std::int32_t granted = 0;
            GetLeasingApplicationTTL(&app, request, &granted);
            GetCurrentTime(&after);
            expect(granted == request);
            expect(app.LastGrantExpireTime.QuadPart >= before.QuadPart + ticks);
            expect(app.LastGrantExpireTime.QuadPart <= after.QuadPart + ticks);
        };

        "LeaseWire/RemoteAgentStaysReadyAfterLastRelease"_test = []
        {
            REMOTE_LEASE_AGENT_CONTEXT agent{};
            agent.ZeroRefCountEvent.Set();
            AddRef(&agent);
            AddRef(&agent);
            agent.State = FAILED;
            expect(!IsRemoteLeaseAgentReadyForDeallocation(&agent, false));
            Release(&agent);
            expect(!IsRemoteLeaseAgentReadyForDeallocation(&agent, false));
            Release(&agent);
            expect(IsRemoteLeaseAgentReadyForDeallocation(&agent, false) != 0) << fatal;
            expect(IsRemoteLeaseAgentReadyForDeallocation(&agent, true) != 0);
        };

        "LeaseWire/MissingDurationsReplaceStaleDriverError"_test = []
        {
            TRANSPORT_LISTEN_ENDPOINT endpoint{};
            HANDLE agent = nullptr;
            errno = opensf::win32::IoPending;
            auto app = RegisterLeasingApplication(&endpoint, L"invalid", nullptr, 2000, 10000, 3, 2,
                nullptr, 1000, [](PVOID) {}, [](LPCWSTR, PVOID) {}, nullptr, nullptr, nullptr, nullptr, &agent);
            auto error = opensf::os::last_error();
            auto raw = errno;
            expect(app == nullptr && agent == nullptr);
            expect(error == opensf::win32::InvalidParameter && raw == opensf::win32::InvalidParameter);
        };

        "LeaseWire/EndpointKeepsItsUtf16TerminatorAndPort"_test = []
        {
            TRANSPORT_LISTEN_ENDPOINT endpoint{};
            endpoint.Address[0] = L'a';
            endpoint.ResolveType = AF_INET;
            endpoint.Port = 20018;
            constexpr std::uint8_t expected[]{'a', 0, 0, 0, 2, 0, 0x32, 0x4e};
            constexpr std::uint32_t size = sizeof(expected);
            std::uint8_t storage[size + 1]{};
            auto bytes = storage + 1;
            expect(ktl::status::succeeded(SerializeMessageListenEndPoint(&endpoint, bytes, size))) << fatal;
            expect(std::memcmp(bytes, expected, size) == 0);
            TRANSPORT_LISTEN_ENDPOINT restored{};
            expect(ktl::status::succeeded(DeserializeMessageListenEndPoint(&restored, bytes, size))) << fatal;
            expect(restored.Address[0] == L'a' && restored.Address[1] == 0);
            expect(restored.ResolveType == AF_INET && restored.Port == endpoint.Port);
            expect(SerializeMessageListenEndPoint(&endpoint, bytes, 1) == static_cast<NTSTATUS>(0x80093005u));
            expect(!ktl::status::succeeded(DeserializeMessageListenEndPoint(&restored, bytes, size - 1)));
        };

        "LeaseWire/IdentifierListHonorsDeclaredBounds"_test = []
        {
            LEASE_RELATIONSHIP_IDENTIFIER_SET input, output;
            auto item = LeaseRelationshipIdentifierConstructor(L"a", L"bb");
            expect(item != nullptr) << fatal;
            auto cleanup = __MakeKFinally([&] {
                LeaseRelationshipIdentifierDestructor(item);
                for (auto id : output) LeaseRelationshipIdentifierDestructor(id);
            });
            input.insert(item);
            constexpr std::uint8_t expected[]{
                26, 0, 0, 0, 1, 0, 0, 0,
                4, 0, 0, 0, 'a', 0, 0, 0,
                6, 0, 0, 0, 'b', 0, 'b', 0, 0, 0};
            constexpr std::uint32_t size = sizeof(expected);
            std::uint8_t storage[size + 1]{};
            auto bytes = storage + 1;
            expect(!ktl::status::succeeded(SerializeLeaseRelationshipIdentifierList(input, bytes, 1, size - 1)));
            expect(ktl::status::succeeded(SerializeLeaseRelationshipIdentifierList(input, bytes, 1, size))) << fatal;
            expect(std::memcmp(bytes, expected, size) == 0);
            for (std::uint32_t length = 0; length < size; ++length)
                expect(!ktl::status::succeeded(DeserializeLeaseRelationshipIdentifierList(output, bytes, length)));
            expect(output.empty());
            expect(ktl::status::succeeded(DeserializeLeaseRelationshipIdentifierList(output, bytes, size))) << fatal;
            expect(output.size() == 1 && output.find(item) != output.end());
            std::uint32_t truncated = size - 1;
            std::memcpy(bytes, &truncated, sizeof(truncated));
            expect(!ktl::status::succeeded(DeserializeLeaseRelationshipIdentifierList(output, bytes, size)));
        };
    };
}
