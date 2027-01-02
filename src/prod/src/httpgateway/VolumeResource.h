#pragma once

#include <tuple>
#include <type_traits>

namespace HttpGateway
{
    template<class T>
    struct VolumeResource : Common::IFabricJsonSerializable
    {
        T Properties;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        static constexpr auto json_fields = std::tuple{
            "properties", Common::JsonConditionalMember<&VolumeResource::Properties,
                [](auto const & model) {
                    if constexpr (std::is_same_v<T, Management::ClusterManager::VolumeDescriptionSPtr>)
                    {
                        return model.Properties != nullptr;
                    }
                    else { return true; }
                }>{}};
    };
}
