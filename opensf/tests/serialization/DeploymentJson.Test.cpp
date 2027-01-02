import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.manifest;
import opensf.servicemodel.storage;
import opensf.servicemodel.upgrades;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace ServiceModel;
    using namespace Management::ClusterManager;
    using namespace Management::FileStoreService;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto gatewayFlags = static_cast<JsonSerializerFlags>(
        JsonSerializerFlags::EnumInStringFormat | JsonSerializerFlags::DateTimeInIsoFormat);

    boost::ut::suite<"DeploymentJson"> const tests = []
    {
        "DeploymentJson/ApplicationCapacityRetainsParameterMapAndNumericBounds"_test = []
        {
            ApplicationDescriptionWrapper app;
            expect(opensf::deserialize_json(app,
                LR"({"Name":"app","TypeName":"T","TypeVersion":"v","ParameterList":{"x":"first","x":"second"},)"
                LR"("ApplicationCapacity":{"MinimumNodes":"2.5","MaximumNodes":4,"ApplicationMetrics":[{"Name":"cpu",)"
                LR"("ReservationCapacity":"1","MaximumCapacity":"8","TotalApplicationCapacity":"32"}]}})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(app, text).IsSuccess()) << fatal;
            expect(text == LR"({"Name":"app","TypeName":"T","TypeVersion":"v","ParameterList":[{"Key":"x","Value":"first"}],)"
                           LR"("ApplicationCapacity":{"MinimumNodes":2,"MaximumNodes":4,"ApplicationMetrics":[{"Name":"cpu",)"
                           LR"("ReservationCapacity":1,"MaximumCapacity":8,"TotalApplicationCapacity":32}]}})");
            expect(!opensf::deserialize_json(app, LR"({"ApplicationCapacity":{"ApplicationMetrics":[{"MaximumCapacity":-1}]}})").IsSuccess());
            ApplicationUpdateDescriptionWrapper update;
            expect(opensf::deserialize_json(update, LR"({"ApplicationName":"app","MinimumNodes":2,"MaximumNodes":"4294967295","Flags":7})").IsSuccess()) << fatal;
            expect(!update.get_UpdateMinimumNodes() && !update.get_UpdateMaximumNodes() && !update.get_UpdateMetrics());
            expect(opensf::serialize_json(update, text).IsSuccess() &&
                text == LR"({"ApplicationName":"app","RemoveApplicationCapacity":false,"MinimumNodes":2,"MaximumNodes":4294967295,"ApplicationMetrics":[]})");
            expect(!opensf::deserialize_json(update, LR"({"MaximumNodes":4294967296})").IsSuccess());
            ApplicationParameter parameter;
            expect(opensf::deserialize_json(parameter, LR"({"Name":"x","Value":12})").IsSuccess());
            expect(parameter.get_Name() == L"x" && parameter.get_Value() == L"12.000000");
        };

        "DeploymentJson/ProvisioningRetainsKindActivationAndMessageBody"_test = []
        {
            constexpr auto image = LR"({"Kind":"ImageStorePath","Async":true,"ApplicationTypeBuildPath":"pkg","ApplicationPackageCleanupPolicy":"Manual"})";
            constexpr auto external = LR"({"Kind":"ExternalStore","Async":false,"ApplicationTypeName":"T","ApplicationTypeVersion":"2",)"
                                      LR"("ApplicationPackageDownloadUri":"https:\/\/example.org\/app.sfpkg"})";
            std::wstring text;
            ImageStoreProvisionApplicationTypeDescription local;
            ExternalStoreProvisionApplicationTypeDescription remote;
            expect(opensf::deserialize_json(local, image).IsSuccess() &&
                opensf::serialize_json(local, text, gatewayFlags).IsSuccess() && text == image);
            expect(opensf::deserialize_json(remote, external).IsSuccess() &&
                opensf::serialize_json(remote, text, gatewayFlags).IsSuccess() && text == external);
            for (auto input : {image, external})
            {
                ProvisionApplicationTypeDescriptionBaseSPtr source;
                expect(opensf::deserialize_json(source, input).IsSuccess()) << fatal;
                expect(opensf::serialize_json(source, text, gatewayFlags).IsSuccess() && text == input);
                ProvisionApplicationTypeDescription request;
                expect(request.Update(std::move(source)).IsSuccess()) << fatal;
                expect(request.NeedsDownload() == (input == external));
                expect(opensf::serialize_json(request, text, gatewayFlags).IsSuccess()) << fatal;
                expect(!text.contains(L"\"Kind\""));
                std::wstring body;
                IFabricJsonSerializable & http = request;
                expect(opensf::serialize_json(http, body, gatewayFlags).IsSuccess() && body == text);
            }
            UnprovisionApplicationTypeDescription remove;
            IFabricJsonSerializable & body = remove;
            constexpr auto input = LR"({"ApplicationTypeName":"T","ApplicationTypeVersion":"2","Async":true})";
            expect(opensf::deserialize_json(body, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(remove, text).IsSuccess() && text == input);
        };

        "DeploymentJson/StorePagePreservesVersionOrderAndUnsignedSizes"_test = []
        {
            StorePagedContentInfo page;
            constexpr auto input = LR"({"StoreFiles":[{"StoreRelativePath":"pkg","FileVersion":{"EpochDataLossNumber":"-1",)"
                                   LR"("VersionNumber":"9007199254740993","EpochConfigurationNumber":"4"},"FileSize":"18446744073709551615",)"
                                   LR"("ModifiedDate":"1970-01-01T00:00:00.000Z"}],"StoreFolders":[{"StoreRelativePath":"dir","FileCount":"7"}],"ContinuationToken":"next"})";
            expect(opensf::deserialize_json(page, input).IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&page, bytes).IsSuccess()) << fatal;
            StorePagedContentInfo restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess() && text == input);
            StoreContentInfo flat;
            expect(opensf::deserialize_json(flat, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(flat, text).IsSuccess() && !text.contains(L"ContinuationToken"));
            expect(text.contains(LR"("ModifiedDate":"116444736000000000")"));
            expect(!opensf::deserialize_json(flat, LR"({"StoreFolders":[{"FileCount":"-1"}]})").IsSuccess());
        };

        "DeploymentJson/UploadRangesAndImageStoreRequests"_test = []
        {
            auto check = [](auto & model, std::wstring_view input)
            {
                expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
                std::wstring text;
                expect(opensf::serialize_json(model, text, gatewayFlags).IsSuccess() && text == input);
            };
            UploadSession upload;
            check(upload, LR"({"UploadSessions":[{"StoreRelativePath":"pkg","SessionId":"12345678-1234-1234-1234-123456789abc",)"
                          LR"("FileSize":"9007199254740994","ModifiedDate":"1970-01-01T00:00:00.000Z","ExpectedRanges":[{"StartPosition":"0","EndPosition":"9007199254740993"}]}]})");
            UploadChunkContentDescription chunk;
            check(chunk, LR"({"SessionId":"12345678-1234-1234-1234-123456789abc","StartPosition":"0","EndPosition":"9007199254740993"})");
            expect(!opensf::deserialize_json(chunk, LR"({"SessionId":"invalid"})").IsSuccess());
            Management::ImageStore::ImageStoreListDescription list;
            check(list, LR"({"RemoteLocation":"dir","ContinuationToken":"next","IsRecursive":true})");
            Management::ImageStore::ImageStoreCopyDescription copy;
            check(copy, LR"({"RemoteSource":"src","RemoteDestination":"dst","SkipFiles":["ignored"],"CopyFlag":"Overwrite","CheckMarkFile":false})");
            expect(!opensf::deserialize_json(copy, LR"({"CopyFlag":"future"})").IsSuccess());
        };
    };
}
