import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.naming;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace Naming;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto gatewayFlags = static_cast<JsonSerializerFlags>(
        JsonSerializerFlags::EnumInStringFormat | JsonSerializerFlags::DateTimeInIsoFormat);

    NamePropertyMetadataResult Metadata(std::uint32_t index)
    {
        NamingUri parent;
        expect(NamingUri::TryParse(std::wstring(L"fabric:/app"), parent)) << fatal;
        return NamePropertyMetadataResult(parent,
            NamePropertyMetadata(L"key", FABRIC_PROPERTY_TYPE_BINARY, 0, L"custom"),
            DateTime::FromUnixTime(0, 0), 9007199254740993, index);
    }

    boost::ut::suite<"NamingJson"> const tests = []
    {
        "NamingJson/SubNamesRetainPageOrderAndAppend"_test = []
        {
            NameDescription name;
            expect(opensf::deserialize_json(name, LR"({"Name":"fabric:/app"})").IsSuccess()) << fatal;
            expect(name.get_Name() == L"fabric:/app");
            PagedSubNameInfoList page;
            expect(opensf::deserialize_json(page,
                LR"({"SubNames":["fabric:/a"],"IsConsistent":true,"ContinuationToken":"next/1"})").IsSuccess()) << fatal;
            expect(opensf::deserialize_json(page, LR"({"SubNames":["fabric:/b"],"ContinuationToken":null})").IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(page, text).IsSuccess()) << fatal;
            expect(text == LR"({"ContinuationToken":"next\/1","IsConsistent":true,"SubNames":["fabric:\/a","fabric:\/b"]})");
            EnumerateSubNamesResult names;
            expect(opensf::deserialize_json(names, text).IsSuccess()) << fatal;
            expect(opensf::serialize_json(names, text).IsSuccess() && text == LR"({"SubNames":["fabric:\/a","fabric:\/b"]})");
        };

        "NamingJson/PropertyMetadataKeepsBinaryOnlyFields"_test = []
        {
            auto metadata = Metadata(7);
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&metadata, bytes).IsSuccess()) << fatal;
            NamePropertyMetadataResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(restored.get_PropertyName() == L"key" && restored.get_OperationIndex() == 7u);
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"TypeId":"Binary","SizeInBytes":0,"CustomTypeId":"custom",)"
                           LR"("LastModifiedUtcTimestamp":"1970-01-01T00:00:00.000Z","SequenceNumber":"9007199254740993","Parent":"fabric:\/app"})");
            NamePropertyMetadataResult parsed;
            expect(opensf::deserialize_json(parsed, text).IsSuccess()) << fatal;
            expect(opensf::serialize_json(parsed, text).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"TypeId":1,)") && text.contains(LR"("LastModifiedUtcTimestamp":"116444736000000000")"));
            expect(!opensf::deserialize_json(parsed, LR"({"SizeInBytes":4294967296})").IsSuccess());
            expect(!opensf::deserialize_json(parsed, LR"({"Parent":"http://host"})").IsSuccess());
        };

        "NamingJson/ValuesActivateByKindAndRespectIncludeValues"_test = []
        {
            for (auto value : {LR"({"Kind":"Binary","Data":[0,255]})", LR"({"Kind":"Int64","Data":"9007199254740993"})",
                               LR"({"Kind":"Double","Data":1.25})", LR"({"Kind":"String","Data":"text"})",
                               LR"({"Kind":"Guid","Data":"12345678-1234-1234-1234-123456789abc"})"})
            {
                auto input = std::wstring(LR"({"PropertyName":"key","CustomTypeId":"custom","Value":)") + value + L"}";
                PropertyDescription description;
                expect(opensf::deserialize_json(description, input).IsSuccess()) << fatal;
                expect(description.get_Value() && description.Verify().IsSuccess()) << fatal;
                std::wstring text;
                expect(opensf::serialize_json(description, text, gatewayFlags).IsSuccess() && text == input);
            }
            PagedPropertyInfoList page;
            expect(opensf::deserialize_json(page,
                LR"({"ContinuationToken":"next","IsConsistent":true,"Properties":[{"Name":"key","Value":{"Kind":"String","Data":"hidden"},)"
                LR"("Metadata":{"TypeId":"String","SizeInBytes":"8.5","Parent":"fabric:/app"}}]})").IsSuccess()) << fatal;
            expect(page.get_Properties().size() == 1u && page.get_Properties()[0].get_Value() != nullptr);
            std::wstring text;
            expect(opensf::serialize_json(page, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"ContinuationToken":"next","IsConsistent":true,"Properties":[{"Name":"key","Metadata":{"TypeId":"String","SizeInBytes":8,)"));
            expect(!text.contains(L"hidden"));
        };

        "NamingJson/ConcreteValuesAndOperationsMatchActivatedWireShapes"_test = []
        {
            auto check = [](auto & model, std::wstring_view input)
            {
                expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
                std::wstring text;
                expect(opensf::serialize_json(model, text, gatewayFlags).IsSuccess() && text == input);
                IFabricJsonSerializable & body = model;
                expect(opensf::serialize_json(body, text, gatewayFlags).IsSuccess() && text == input);
            };
            BinaryPropertyValueDescription bytes;
            check(bytes, LR"({"Kind":"Binary","Data":[0,255]})");
            Int64PropertyValueDescription number;
            check(number, LR"({"Kind":"Int64","Data":"-9007199254740993"})");
            DoublePropertyValueDescription real;
            check(real, LR"({"Kind":"Double","Data":1.25})");
            StringPropertyValueDescription string;
            check(string, LR"({"Kind":"String","Data":"value"})");
            GuidPropertyValueDescription guid;
            check(guid, LR"({"Kind":"Guid","Data":"12345678-1234-1234-1234-123456789abc"})");
            expect(!opensf::deserialize_json(guid, LR"({"Data":"bad"})").IsSuccess());
            PutPropertyBatchOperationDescription put;
            check(put, LR"({"Kind":"Put","PropertyName":"p","CustomTypeId":"type","Value":{"Kind":"String","Data":"x"}})");
            CheckValuePropertyBatchOperationDescription value;
            check(value, LR"({"Kind":"CheckValue","PropertyName":"p"})");
            CheckSequencePropertyBatchOperationDescription sequence;
            check(sequence, LR"({"Kind":"CheckSequence","PropertyName":"p","SequenceNumber":"9007199254740993"})");
            CheckExistsPropertyBatchOperationDescription exists;
            check(exists, LR"({"Kind":"CheckExists","PropertyName":"p","Exists":false})");
            GetPropertyBatchOperationDescription get;
            check(get, LR"({"Kind":"Get","PropertyName":"p","IncludeValue":true})");
        };

        "NamingJson/RepartitionAcceptsNamedKindButAlwaysWritesNumber"_test = []
        {
            NamedRepartitionDescription change;
            expect(opensf::deserialize_json(change, LR"({"Kind":"Named","NamesToAdd":["a"],"NamesToRemove":["b"]})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(change, text, gatewayFlags).IsSuccess() &&
                text == LR"({"Kind":3,"NamesToAdd":["a"],"NamesToRemove":["b"]})");
            IFabricJsonSerializable & body = change;
            expect(opensf::deserialize_json(body, LR"({"Kind":"Named","NamesToAdd":["c"]})").IsSuccess());
            expect(opensf::serialize_json(body, text, gatewayFlags).IsSuccess() &&
                text == LR"({"Kind":3,"NamesToAdd":["a","c"],"NamesToRemove":["b"]})");
            expect(!opensf::deserialize_json(change, LR"({"Kind":"future"})").IsSuccess());
        };

        "NamingJson/BatchOperationsPreserveTypesAndOrder"_test = []
        {
            constexpr auto input =
                LR"({"Operations":[{"Kind":"Put","PropertyName":"a","CustomTypeId":"t","Value":{"Kind":"Int64","Data":"42"}},)"
                LR"({"Kind":"Get","PropertyName":"a","IncludeValue":true},{"Kind":"CheckExists","PropertyName":"a","Exists":true},)"
                LR"({"Kind":"CheckSequence","PropertyName":"a","SequenceNumber":"9007199254740993"},)"
                LR"({"Kind":"CheckValue","PropertyName":"a","Value":{"Kind":"Binary","Data":[255]}},{"Kind":"Delete","PropertyName":"a"}]})";
            PropertyBatchDescription batch;
            expect(opensf::deserialize_json(batch, input).IsSuccess()) << fatal;
            expect(batch.get_Operations().size() == 6u && batch.Verify().IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(batch, text, gatewayFlags).IsSuccess() && text == input);
            expect(opensf::serialize_json(batch, text).IsSuccess() && text.contains(LR"("Kind":7,"PropertyName":"a","Value":{"Kind":1)"));
            expect(opensf::deserialize_json(batch, LR"({"Operations":[{"Kind":5,"PropertyName":"b"}]})").IsSuccess());
            expect(batch.get_Operations().size() == 7u);
            expect(!opensf::deserialize_json(batch, LR"({"Operations":[null]})").IsSuccess());
            expect(!opensf::deserialize_json(batch, LR"({"Operations":[{"Kind":"unknown"}]})").IsSuccess());
            PropertyBatchDescription sparse({nullptr, std::make_shared<GetPropertyBatchOperationDescription>(L"a", true)});
            expect(opensf::serialize_json(sparse, text, gatewayFlags).IsSuccess() &&
                text == LR"({"Operations":[{"Kind":"Get","PropertyName":"a","IncludeValue":true}]})");
            PropertyBatchDescription lateKind;
            expect(opensf::deserialize_json(lateKind, LR"({"Operations":[{"PropertyName":"a","Kind":"Get","IncludeValue":true}]})").IsSuccess());
            expect(!lateKind.Verify().IsSuccess());
        };

        "NamingJson/BatchResultsUseIndexObjectOrFailureFields"_test = []
        {
            NamePropertyOperationBatchResult response;
            response.AddMetadata(Metadata(2));
            response.AddProperty(NamePropertyResult(Metadata(1), {}));
            PropertyBatchInfo info(std::move(response));
            std::wstring text;
            expect(opensf::serialize_json(info, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"Kind":"Successful","Properties":{"1":{"Name":"key","Value":{"Kind":"Binary","Data":[]},"Metadata":)"));
            expect(text.contains(LR"("2":{"Name":"key","Metadata":)") && !text.contains(L"OperationIndex"));
            auto nested = std::make_shared<PropertyBatchInfo>();
            expect(opensf::deserialize_json(nested, LR"({"Kind":"Successful","Properties":{"3":{"Name":"a"}}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(nested, text, gatewayFlags).IsSuccess() && text.starts_with(LR"({"Kind":"Successful","Properties":{"3":{)"));
            for (auto properties : {LR"({"0":{"Name":"first"},"0":{"Name":"second"}})",
                                    LR"([{"Key":"0","Value":{"Name":"first"}},{"Key":"0","Value":{"Name":"second"}}])"})
            {
                PropertyBatchInfo parsed;
                auto input = std::wstring(LR"({"Kind":"Successful","Properties":)") + properties + L"}";
                expect(opensf::deserialize_json(parsed, input).IsSuccess()) << fatal;
                expect(parsed.get_Properties().size() == 1u && parsed.get_Properties().at(L"0").get_Name() == L"first");
                expect(opensf::serialize_json(parsed, text, gatewayFlags).IsSuccess() && text.starts_with(LR"({"Kind":"Successful","Properties":{"0":{)"));
                expect(opensf::deserialize_json(parsed, LR"({"Kind":"Failed","OperationIndex":"2.5","ErrorMessage":"error"})").IsSuccess());
                expect(opensf::serialize_json(parsed, text, gatewayFlags).IsSuccess() &&
                    text == LR"({"Kind":"Failed","ErrorMessage":"error","OperationIndex":2})");
                expect(!opensf::deserialize_json(parsed, LR"({"Properties":{"0":false}})").IsSuccess());
            }
        };
    };
}
