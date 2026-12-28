import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

namespace ServiceModelTests
{
    Common::ErrorCode RoundTripModelV2Endpoint(std::wstring const & json, std::wstring & output)
    {
        using ServiceModel::ModelV2::ContainerEndpointDescription;
        ContainerEndpointDescription endpoint;
        auto error = opensf::deserialize_json(endpoint, json);
        if (!error.IsSuccess()) { return error; }

        std::vector<unsigned char> buffer;
        error = Common::FabricSerializer::Serialize(&endpoint, buffer);
        if (!error.IsSuccess()) { return error; }

        ContainerEndpointDescription restored;
        error = Common::FabricSerializer::Deserialize(restored, buffer);
        if (!error.IsSuccess()) { return error; }

        return opensf::serialize_json(restored, output);
    }
}
