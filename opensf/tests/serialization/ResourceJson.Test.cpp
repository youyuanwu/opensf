#include <tuple>

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.management;
import opensf.servicemodel.modelv2;
import opensf.servicemodel.upgrades;

#include "httpgateway/VolumeResource.h"

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace Management::CentralSecretService;
    using namespace Management::ClusterManager;
    using namespace ServiceModel::ModelV2;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto names = JsonSerializerFlags::EnumInStringFormat;

    void roundTrip(auto & model, std::wstring_view input)
    {
        expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
        std::wstring text;
        expect(opensf::serialize_json(model, text, names).IsSuccess() && text == input);
        IFabricJsonSerializable & http = model;
        expect(opensf::serialize_json(http, text, names).IsSuccess() && text == input);
    }

    boost::ut::suite<"ResourceJson"> const tests = []
    {
        "ResourceJson/SecretQueriesKeepInheritedReferencesAndOptionalValues"_test = []
        {
            GetSecretsDescription query;
            roundTrip(query, LR"({"SecretReferences":[{"Name":"first"},{"Name":"second","Version":"v1"}],"IncludeValue":false})");
            IFabricJsonSerializable & http = query;
            expect(opensf::deserialize_json(http, LR"({"IncludeValue":true})").IsSuccess());
            expect(query.get_IncludeValue() && query.get_SecretReferences().size() == 2);
            SecretsDescription values;
            roundTrip(values, LR"({"Secrets":[{"Name":"first","Version":"","Kind":"opaque","ContentType":"text","Description":"metadata"},)"
                              LR"({"Name":"second","Version":"v1","Value":"sample","Kind":"","ContentType":"","Description":""}]})");
            expect(!opensf::deserialize_json(values, LR"({"Secrets":[{"Value":[]}]})").IsSuccess());
        };

        "ResourceJson/ClaimsPreserveIdentifierOrderAndMetadataMap"_test = []
        {
            Management::ResourceManager::Claim claim;
            roundTrip(claim, LR"({"ResourceId":{"ResourceName":"item","ResourceType":"secret"},"ConsumerIds":[{"ResourceName":"app","ResourceType":"service"}]})");
            Management::ResourceManager::ResourceMetadata metadata;
            expect(opensf::deserialize_json(metadata,
                LR"({"ResourceType":"secret","Metadata":{"key":"first","key":"second"}})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(metadata, text).IsSuccess() &&
                text == LR"({"ResourceType":"secret","Metadata":[{"Key":"key","Value":"first"}]})");
            SecretResourceMetadata inherited(L"item", L"v1");
            expect(opensf::serialize_json(inherited, text).IsSuccess() &&
                text.ends_with(LR"("Metadata":[{"Key":"SecretName","Value":"item"},{"Key":"SecretVersion","Value":"v1"}]})"));
        };

        "ResourceJson/VolumeProvidersKeepLowercaseKindAndOptionalDescription"_test = []
        {
            HttpGateway::VolumeResource<VolumeDescriptionSPtr> request;
            roundTrip(request, LR"({})");
            roundTrip(request, LR"({"properties":{"kind":"ServiceFabricVolumeDisk","volumeName":"disk","sizeDisk":"4GB"}})");
            expect(std::dynamic_pointer_cast<VolumeDescriptionVolumeDisk>(request.Properties) != nullptr);
            VolumeQueryResult result;
            constexpr auto azure = LR"({"name":"logs","properties":{"kind":"AzureFile","volumeName":"logs","accountName":"storage","accountKey":"sample","shareName":"files"}})";
            roundTrip(result, azure);
            expect(std::dynamic_pointer_cast<VolumeDescriptionAzureFile>(result.get_VolumeDescription()) != nullptr);
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&result, bytes).IsSuccess()) << fatal;
            VolumeQueryResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, names).IsSuccess() && text == azure);
            VolumeDescriptionVolumeDisk disk;
            roundTrip(disk, LR"({"kind":"ServiceFabricVolumeDisk","volumeName":"disk","description":"local","sizeDisk":"4GB"})");
            expect(!opensf::deserialize_json(result, LR"({"properties":{"kind":"future"}})").IsSuccess());
        };

        "ResourceJson/ScopedAndIndependentVolumesKeepDifferentEnvelopes"_test = []
        {
            ApplicationScopedVolume scoped;
            roundTrip(scoped, LR"({"name":"cache","destinationPath":"cache","readOnly":false,"creationParameters":{"kind":"ServiceFabricVolumeDisk","sizeDisk":"1GB"}})");
            expect(std::dynamic_pointer_cast<ApplicationScopedVolumeCreationParametersVolumeDisk>(scoped.get_CreationParameters()) != nullptr);
            IndependentVolumeRef external;
            roundTrip(external, LR"({"name":"logs","destinationPath":"logs","readOnly":true})");
            roundTrip(external, LR"({"name":"logs","destinationPath":"logs","readOnly":true,"volumeDescription":{"kind":"ServiceFabricVolumeDisk","volumeName":"logs","sizeDisk":"5GB"}})");
            std::wstring text;
            expect(opensf::serialize_json(scoped, text).IsSuccess() && text.contains(LR"("kind":1,)"));
            expect(opensf::serialize_json(external, text).IsSuccess() && text.contains(LR"("kind":2,)"));
        };
    };
}
