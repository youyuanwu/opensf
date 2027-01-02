#pragma once

#include <tuple>

namespace ServiceModel
{
    template<auto Name, auto Weight, auto Primary, auto Secondary>
    struct ServiceLoadMetricJson
    {
        static constexpr auto fields = std::tuple{
            "Name", Name,
            "Weight", Common::JsonWireMember<Weight>{},
            "PrimaryDefaultLoad", Common::JsonWireMember<Primary>{},
            "SecondaryDefaultLoad", Common::JsonWireMember<Secondary>{},
            "DefaultLoad", Common::JsonWireMember<Primary>{}};

        template<class T>
        using Input = Common::JsonAliasInput<T, Primary, "DefaultLoad">;
    };
}
