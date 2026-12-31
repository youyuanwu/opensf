#include <cstdint>

import std;
import opensf.common.components;
import opensf.node.services;
import opensf.os.error;
import boost.ut;
import opensf.win32.errors;

namespace
{
    using namespace boost::ut;
    using LeaseWrapper::LeaseAgent;

    const suite<"LeaseEndpoint"> tests = []
    {
        "LeaseEndpoint/DriverMillisecondsRespectSignedLimits"_test = []
        {
            using Common::TimeSpan;
            std::int32_t milliseconds = 0;
            expect(LeaseAgent::TryGetLeaseMilliseconds(TimeSpan::MaxValue, milliseconds) && milliseconds == INT32_MAX);
            for (auto value : {INT32_MIN, -1, 0, INT32_MAX})
            {
                expect(LeaseAgent::TryGetLeaseMilliseconds(TimeSpan::FromMilliseconds(value), milliseconds));
                expect(milliseconds == value);
            }
            for (auto value : {std::int64_t{INT32_MIN} - 1, std::int64_t{INT32_MAX} + 1})
            {
                milliseconds = 17;
                bool ok = LeaseAgent::TryGetLeaseMilliseconds(TimeSpan::FromMilliseconds(value), milliseconds);
                auto error = opensf::os::last_error();
                expect(!ok && error == opensf::win32::InvalidParameter);
                expect(milliseconds == 17);
            }
        };

        "LeaseEndpoint/HostNameMustFitWithTerminator"_test = []
        {
            TRANSPORT_LISTEN_ENDPOINT endpoint{};
            std::wstring host(std::size(endpoint.Address) - 1, L'a');
            endpoint.Address[host.size()] = L'x';
            expect(LeaseAgent::InitializeListenEndpoint(nullptr, host + L":20018", endpoint)) << fatal;
            expect(endpoint.Port == 20018);
            expect(endpoint.Address[host.size()] == 0) << fatal;
            expect(host == endpoint.Address);

            auto address = host + L"b:20018";
            bool ok = LeaseAgent::InitializeListenEndpoint(nullptr, address, endpoint);
            auto error = opensf::os::last_error();
            expect(!ok && error == opensf::win32::InvalidParameter);
        };

        "LeaseEndpoint/RejectsInvalidPortAndEmbeddedNull"_test = []
        {
            TRANSPORT_LISTEN_ENDPOINT endpoint{};
            for (auto const & address : {std::wstring(L"host:invalid"), std::wstring(L"127.0.0.1") + L'\0' + L"x:80"})
            {
                bool ok = LeaseAgent::InitializeListenEndpoint(nullptr, address, endpoint);
                auto error = opensf::os::last_error_code();
                expect(!ok && error.value() == opensf::win32::InvalidParameter);
            }
        };
    };
}
