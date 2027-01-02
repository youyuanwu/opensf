#include "Hosting2/ContainerApiResult.h"
#include "Hosting2/NodeAvailableImages.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.json;

namespace
{
    boost::ut::suite<"ContainerApi"> const tests = []
    {
        using boost::ut::expect;
        using boost::ut::fatal;
        using boost::ut::operator""_test;
        using namespace Hosting2;

        "ContainerApi/ResponseWireFormat"_test = []
        {
            ContainerApiResponse response(200, L"application/json", L"gzip", L"/\U0001f30d");
            expect(response.Result().ToString() ==
                LR"({"Status":200,"Content-Type":"application\/json","Content-Encoding":"gzip","Body":"\/\ud83c\udf0d"})");
            expect(response.ToString() == L"{\"ContainerApiResult\":" + response.Result().ToString() + L"}");
            expect(ContainerApiResponse(204, L"text/plain", L"gzip", L"").ToString() ==
                LR"({"ContainerApiResult":{"Status":204}})");
            expect(ContainerApiResponse(404, L"", L"", L"missing").ToString() ==
                LR"({"ContainerApiResult":{"Status":404,"Body":"missing"}})");
            expect(ContainerApiResponse(200, L"", L"", std::wstring(L"a\0b", 3)).ToString() ==
                LR"({"ContainerApiResult":{"Status":200,"Body":"a"}})");
            std::wstring output = L"unchanged";
            expect(ContainerApiResponse(200, L"", L"", L"\xd800").ToJsonString(output)
                .IsError(Common::ErrorCodeValue::SerializationError));
            expect(output == L"unchanged");
        };

        "ContainerApi/ReadsLegacyEnvelope"_test = []
        {
            ContainerApiResponse response;
            expect(response.FromJsonString(
                LR"({"ContainerApiResult":{"Status":"200.9","Body":42,"Content-Type":"text","Content-Encoding":null},"Extra":[1]})").IsSuccess()) << fatal;
            expect(response.Result().Status() == 200u && response.Result().Body() == L"42.000000");
            expect(response.Result().ContentType() == L"text" && response.Result().ContentEncoding().empty());
            expect(response.FromJsonString(LR"({"ContainerApiResult":{"Status":null,"Body":null}})").IsSuccess());
            expect(response.Result().Status() == 200u && response.Result().Body() == L"42.000000");
            for (auto input : {LR"({"ContainerApiResult":{"Status":-1}})", LR"({"ContainerApiResult":{"Status":4294967296}})",
                     LR"({"ContainerApiResult":{"Status":false}})", LR"({"ContainerApiResult":{"Status":200})",
                     LR"({"ContainerApiResult":{}}{})"})
            {
                expect(response.FromJsonString(input).IsError(Common::ErrorCodeValue::SerializationError));
            }
        };

        "ContainerApi/ReadsImageTags"_test = []
        {
            using Images = std::vector<NodeAvailableImage>;
            auto images = opensf::json::read_wire<Images>(
                LR"([{"RepoTags":["a/b:1","b:2"],"Size":1},{"RepoTags":null},{}])");
            expect(images.has_value()) << fatal;
            expect(images->size() == 3u) << fatal;
            expect(images->front().RepoTags == std::vector<std::wstring>{L"a/b:1", L"b:2"});
            expect((*images)[1].RepoTags.empty() && (*images)[2].RepoTags.empty());
            auto repeated = opensf::json::read_wire<Images>(LR"([{"RepoTags":["a"],"RepoTags":["b"]}])");
            expect(repeated && repeated->size() == 1u && repeated->front().RepoTags == std::vector<std::wstring>{L"a", L"b"});
            expect(!opensf::json::read_wire<Images>(LR"([{"RepoTags":false}])").has_value());
            expect(!opensf::json::read_wire<Images>(LR"([{"RepoTags":["a"]})").has_value());
        };
    };
}
