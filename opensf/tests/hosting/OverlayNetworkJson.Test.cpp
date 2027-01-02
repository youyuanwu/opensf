#include "Common/ComponentImports.h"
#include "Hosting2/HostingPointers.h"
#include "Hosting2/OverlayNetworkDefinition.h"
#include "Hosting2/OverlayNetworkContainerParameters.h"
#include "Hosting2/OverlayNetworkRoute.h"
#include "Hosting2/OverlayNetworkRoutingInformation.h"

import std;
import boost.ut;
import opensf.common.json;

namespace
{
    using namespace Hosting2;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    boost::ut::suite<"OverlayNetworkJson"> const tests = []
    {
        "OverlayNetworkJson/ContainerAndDefinitionUseDifferentAddressKeys"_test = []
        {
            OverlayNetworkContainerParameters container(L"id", L"net", false);
            std::wstring text;
            expect(opensf::serialize_json(container, text).IsSuccess() &&
                text == LR"({"ContainerId":"id","NetworkName":"net","OutBoundNAT":false})");
            expect(opensf::deserialize_json(container,
                LR"({"MacAddress":"mac","IPAddress":"10.1.0.2","GatewayAddress":"10.1.0.1","DNSServerList":"dns","InfraIPAddress":"10.0.0.1",)"
                LR"("NetworkDefinition":{"Name":"net","Type":"Overlay","Subnet":"10.1.0.0/24","VxlanID":"42.5","InfraIPAddress":"10.0.0.1"}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(container, text).IsSuccess() &&
                text == LR"({"ContainerId":"id","NetworkName":"net","MacAddress":"mac","IPAddress":"10.1.0.2","GatewayAddress":"10.1.0.1",)"
                        LR"("DNSServerList":"dns","InfraIPAddress":"10.0.0.1","OutBoundNAT":false,"NetworkDefinition":)"
                        LR"({"Name":"net","Type":"Overlay","Subnet":"10.1.0.0\/24","VxlanID":42,"InfraIPAddress":"10.0.0.1"}})");
            expect(!opensf::deserialize_json(container, LR"({"NetworkDefinition":{"VxlanID":2147483648}})").IsSuccess());
        };

        "OverlayNetworkJson/RoutesKeepUnquotedSequenceAndSkipNullPointers"_test = []
        {
            OverlayNetworkRoutingInformation routes(L"net", L"host", L"instance", 9007199254740993, true,
                {nullptr, std::make_shared<OverlayNetworkRoute>(L"ip", L"", L"node")});
            constexpr auto input = LR"({"NetworkName":"net","InfraIPAddress":"host","InstanceID":"instance","SequenceNumber":9007199254740993,)"
                                   LR"("IsDelta":true,"Endpoints":[{"IPV4Address":"ip","NodeIpAddress":"node"}]})";
            std::wstring text;
            expect(opensf::serialize_json(routes, text).IsSuccess() && text == input);
            OverlayNetworkRoutingInformation restored(L"", L"", L"", 0, false, {});
            expect(opensf::deserialize_json(restored, input).IsSuccess()) << fatal;
            expect(restored.get_SequenceNumber() == 9007199254740993);
            Common::IFabricJsonSerializable & body = restored;
            expect(opensf::serialize_json(body, text).IsSuccess() && text == input);
            expect(opensf::deserialize_json(restored, LR"({"SequenceNumber":"-2.5"})").IsSuccess());
            expect(restored.get_SequenceNumber() == -2);
            expect(!opensf::deserialize_json(restored, LR"({"SequenceNumber":9223372036854775808})").IsSuccess());
            expect(!opensf::deserialize_json(restored, LR"({"Endpoints":[null]})").IsSuccess());
        };
    };
}
