import std;
import boost.ut;
import opensf.json;
import opensf.servicemodel.hosting;

namespace
{
    using Hosting2::ProcessDebugParametersJson;

    auto read(std::string_view contents)
    {
        return opensf::json::read_legacy_object<ProcessDebugParametersJson>(std::as_bytes(std::span(contents)));
    }

    boost::ut::suite<"ProcessDebugParameters"> const tests = []
    {
        using namespace boost::ut;

        "ProcessDebugParameters/ReadsDebugFile"_test = []
        {
            auto value = read(R"({"Arguments":"--name \"\u03b1\"","ExePath":"C:\\tools\\debug.exe"})");
            expect(value.has_value()) << fatal;
            expect(value->ExePath == L"C:\\tools\\debug.exe");
            expect(value->Arguments == L"--name \"\u03b1\"");
        };

        "ProcessDebugParameters/IgnoresUnknownAndNullMembers"_test = []
        {
            auto value = read(R"({"Other":{"items":[1,2]},"ExePath":"debug","Arguments":null})");
            expect(value.has_value()) << fatal;
            expect(value->ExePath == L"debug" && value->Arguments.empty());
            auto partial = read(R"({"Arguments":"-v"})");
            expect(partial.has_value() && partial->ExePath.empty() && partial->Arguments == L"-v");
        };

        "ProcessDebugParameters/PreservesLegacyStringConversions"_test = []
        {
            auto value = read(R"({"ExePath":"debug\u0000suffix","Arguments": 42})");
            expect(value.has_value()) << fatal;
            expect(value->ExePath == L"debug" && value->Arguments == L"42.000000");
        };

        "ProcessDebugParameters/RejectsInvalidOverrides"_test = []
        {
            expect(!read("").has_value());
            expect(!read(R"({"ExePath":"debug","Arguments":false})").has_value());
            expect(!read(R"({"ExePath":"debug","Arguments":)").has_value());
        };
    };
}
