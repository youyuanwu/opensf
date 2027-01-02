#include "Common/FabricSerializer.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.servicemodel.hosting;
import opensf.servicemodel.query;

namespace
{
    using ServiceModel::ContainerInfoArgMap;
    using ServiceModel::ContainerLogDriverConfigDescription;

    struct LogConfigRecord : Serialization::FabricSerializable
    {
        std::map<std::wstring, std::wstring> options;
        FABRIC_FIELDS_01(options)
    };

    boost::ut::suite<"ContainerMaps"> const tests = []
    {
        using boost::ut::expect;
        using boost::ut::fatal;
        using boost::ut::operator""_test;

        "ContainerMaps/AcceptsBothFormatsAndKeepsFirstValue"_test = []
        {
            for (auto payload : {LR"({"name":"first","name":"second","n":42})",
                     LR"([{"Value":"first","Key":"name"},{"Key":"name","Value":"second"},{"Key":"n","Value":42}])"})
            {
                ContainerLogDriverConfigDescription driver;
                expect(driver.FromJsonString(std::wstring(L"{\"Config\":") + payload + L"}").IsSuccess()) << fatal;
                expect(driver.Config.size() == 2 && driver.Config.at(L"name") == L"first");
                expect(driver.Config.at(L"n") == L"42.000000");
                ContainerInfoArgMap args;
                expect(args.FromJsonString(std::wstring(L"{\"ContainerInfoArgMap\":") + payload + L"}").IsSuccess()) << fatal;
                expect(args.GetValue(L"name") == L"first" && args.GetValue(L"n") == L"42.000000");
            }
        };

        "ContainerMaps/PreservesClientEnvelopeAndEscaping"_test = []
        {
            ContainerInfoArgMap args;
            args.Insert(L"uri", L"/logs");
            args.Insert(L"key\"", L"\u03b1");
            std::wstring json;
            expect(args.ToJsonString(json).IsSuccess()) << fatal;
            expect(json == L"{\"ContainerInfoArgMap\":{\"key\\\"\":\"\u03b1\",\"uri\":\"\\/logs\"}}");
            ContainerInfoArgMap restored;
            expect(restored.FromJsonString(json).IsSuccess()) << fatal;
            expect(restored.GetValue(L"key\"") == L"\u03b1" && restored.GetValue(L"uri") == L"/logs");
        };

        "ContainerMaps/DistinguishesMissingAndMalformedOptions"_test = []
        {
            for (auto text : {LR"({"Config":{}})", LR"({"Config":[]})", LR"({"Config":null})", LR"({"Future":1})"})
            {
                ContainerLogDriverConfigDescription driver;
                expect(driver.FromJsonString(text).IsSuccess() && driver.Config.empty());
            }
            for (auto text : {LR"({"Config":false})", LR"({"Config":{"bad":null}})", LR"({"Config":[false]})",
                     LR"({"Config":{"bad":"unterminated)"})
            {
                ContainerLogDriverConfigDescription driver;
                expect(driver.FromJsonString(text).IsError(Common::ErrorCodeValue::SerializationError));
            }
        };

        "ContainerMaps/LogDriverRetainsSingleMapBinaryLayout"_test = []
        {
            ContainerLogDriverConfigDescription driver;
            driver.Config.emplace(L"max-size", L"10m");
            LogConfigRecord reference;
            reference.options = driver.Config;
            std::vector<std::byte> actual, expected;
            expect(Common::FabricSerializer::Serialize(&driver, actual).IsSuccess()) << fatal;
            expect(Common::FabricSerializer::Serialize(&reference, expected).IsSuccess()) << fatal;
            expect(actual == expected);
        };
    };
}
