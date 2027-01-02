import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.chaos;
import opensf.servicemodel.queryresults;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace Management::FaultAnalysisService;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto gatewayFlags = static_cast<JsonSerializerFlags>(
        JsonSerializerFlags::EnumInStringFormat | JsonSerializerFlags::DateTimeInIsoFormat);

    boost::ut::suite<"ChaosJson"> const tests = []
    {
        "ChaosJson/ParametersKeepObjectContextAndOptionalFilters"_test = []
        {
            ChaosDescription chaos;
            expect(opensf::deserialize_json(chaos, LR"({"Status":"Running","ScheduleStatus":"Active"})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(chaos, text, gatewayFlags).IsSuccess() && text == LR"({"Status":"Running","ScheduleStatus":"Active"})");
            expect(opensf::deserialize_json(chaos,
                LR"({"ChaosParameters":{"MaxConcurrentFaults":"3.5","TimeToRunInSeconds":"9007199254740993","EnableMoveReplicaFaults":false,)"
                LR"("Context":{"Map":[{"Key":"k","Value":"first"},{"Key":"k","Value":"second"}]},)"
                LR"("ChaosTargetFilter":{"NodeTypeInclusionList":["nt"],"ApplicationInclusionList":["fabric:/a"]}}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(chaos, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"ChaosParameters":{"MaxClusterStabilizationTimeoutInSeconds":60,"MaxConcurrentFaults":3,)"
                           LR"("WaitTimeBetweenIterationsInSeconds":30,"WaitTimeBetweenFaultsInSeconds":20,"TimeToRunInSeconds":"9007199254740993",)"
                           LR"("EnableMoveReplicaFaults":false,"Context":{"Map":{"k":"first"}},"ChaosTargetFilter":{"NodeTypeInclusionList":["nt"],)"
                           LR"("ApplicationInclusionList":["fabric:\/a"]}},"Status":"Running","ScheduleStatus":"Active"})");
            ChaosDescription restored;
            IFabricJsonSerializable & body = restored;
            expect(opensf::deserialize_json(body, text).IsSuccess()) << fatal;
            std::wstring dynamic;
            expect(opensf::serialize_json(body, dynamic, gatewayFlags).IsSuccess() && dynamic == text);
            expect(!opensf::deserialize_json(chaos, LR"({"ChaosParameters":{"TimeToRunInSeconds":"-1"}})").IsSuccess());
            expect(!opensf::deserialize_json(chaos, LR"({"ScheduleStatus":"unknown"})").IsSuccess());
        };

        "ChaosJson/SchedulePreservesDictionaryJobsAndBinaryLayout"_test = []
        {
            ChaosScheduleDescription request;
            expect(opensf::deserialize_json(request,
                LR"({"Version":"4294967295","Schedule":{"StartDate":"1970-01-01T00:00:00.000Z","ExpiryDate":"1970-01-02T00:00:00.000Z",)"
                LR"("ChaosParametersDictionary":{"work":{"Context":{"Map":{"source":"test"}},"ClusterHealthPolicy":{"ConsiderWarningAsError":true}}},)"
                LR"("Jobs":[{"ChaosParameters":"work","Days":{"Monday":true},"Times":[{"StartTime":{"Hour":1,"Minute":30},"EndTime":{"Hour":2,"Minute":45}}]}]}})").IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&request, bytes).IsSuccess()) << fatal;
            ChaosScheduleDescription restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"Version":4294967295,"Schedule":{"StartDate":"1970-01-01T00:00:00.000Z","ExpiryDate":"1970-01-02T00:00:00.000Z","ChaosParametersDictionary":[{"Key":"work","Value":)"));
            expect(text.contains(LR"("ClusterHealthPolicy":{"ConsiderWarningAsError":true)"));
            expect(text.contains(LR"("Context":{"Map":{"source":"test"}})"));
            expect(text.ends_with(LR"("Jobs":[{"ChaosParameters":"work","Days":{"Sunday":false,"Monday":true,"Tuesday":false,"Wednesday":false,"Thursday":false,"Friday":false,"Saturday":false},)"
                                 LR"("Times":[{"StartTime":{"Hour":1,"Minute":30},"EndTime":{"Hour":2,"Minute":45}}]}]}})"));
            ChaosScheduleDescription fromArray;
            expect(opensf::deserialize_json(fromArray, text).IsSuccess()) << fatal;
            std::wstring again;
            expect(opensf::serialize_json(fromArray, again, gatewayFlags).IsSuccess() && again == text);
            expect(!opensf::deserialize_json(request, LR"({"Schedule":{"Jobs":[{"Times":[{"StartTime":{"Hour":-1}}]}]}})").IsSuccess());
        };

        "ChaosJson/HistoryActivatesEventKindsInsideReportsAndPages"_test = []
        {
            constexpr auto input = LR"({"Status":"Stopped","ContinuationToken":"next","History":[)"
                                   LR"({"ChaosEvent":{"Kind":"ExecutingFaults","TimeStampUtc":"1970-01-01T00:00:00.000Z","Faults":["move"]}},)"
                                   LR"({"ChaosEvent":{"Kind":"Stopped","TimeStampUtc":"1970-01-02T00:00:00.000Z","Reason":"done"}},{}]})";
            ChaosReport report;
            expect(opensf::deserialize_json(report, input).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(report, text, gatewayFlags).IsSuccess() && text == input);
            ChaosEventsSegment page;
            expect(opensf::deserialize_json(page, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(page, text, gatewayFlags).IsSuccess() &&
                text == L"{" + std::wstring(input).substr(std::wstring_view(input).find(L"\"ContinuationToken\"")));
            expect(!opensf::deserialize_json(page, LR"({"History":[{"ChaosEvent":{"Kind":"Unknown"}}]})").IsSuccess());
            ChaosEvent started;
            expect(opensf::deserialize_json(started,
                LR"({"ChaosEvent":{"Kind":"Started","TimeStampUtc":"116444736000000000","ChaosParameters":{"MaxConcurrentFaults":4}}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(started, text, gatewayFlags).IsSuccess() &&
                text.contains(LR"("Kind":"Started","TimeStampUtc":"1970-01-01T00:00:00.000Z","ChaosParameters":)") &&
                text.contains(LR"("MaxConcurrentFaults":4)"));
            StoppedEvent stopped;
            constexpr auto event = LR"({"Kind":"Stopped","TimeStampUtc":"1970-01-02T00:00:00.000Z","Reason":"done"})";
            expect(opensf::deserialize_json(stopped, event).IsSuccess() &&
                opensf::serialize_json(stopped, text, gatewayFlags).IsSuccess() && text == event);
        };

        "ChaosJson/FilterAndPagingKeepWireKeysAndQuotedLimit"_test = []
        {
            GetChaosEventsDescription request;
            constexpr auto input = LR"({"Filter":{"StartTimeUtc":"1970-01-01T00:00:00.000Z","EndTimeUtc":"1970-01-02T00:00:00.000Z"},)"
                                   LR"("QueryPagingDescription":{"ContinuationToken":"next","MaxResults":"9223372036854775807"},"ClientType":"REST"})";
            expect(opensf::deserialize_json(request, input).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(request, text, gatewayFlags).IsSuccess() && text == input);
            expect(opensf::serialize_json(request, text).IsSuccess() && text.contains(LR"("StartTimeUtc":"116444736000000000")"));
            expect(!opensf::deserialize_json(request, LR"({"QueryPagingDescription":{"MaxResults":"9223372036854775808"}})").IsSuccess());
            ServiceModel::PagingStatus status;
            expect(opensf::deserialize_json(status, input).IsSuccess() && status.get_ContinuationToken().empty());
            expect(opensf::deserialize_json(status, LR"({"ContinuationToken":"a/b"})").IsSuccess());
            expect(opensf::serialize_json(status, text).IsSuccess() && text == LR"({"ContinuationToken":"a\/b"})");
        };
    };
}
