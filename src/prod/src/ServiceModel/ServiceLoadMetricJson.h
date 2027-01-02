#pragma once

#include <cstdint>
#include <optional>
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

        // SF applies DefaultLoad last, even when it precedes PrimaryDefaultLoad
        // in the document. Keep its value local to this single object read.
        template<class T>
        struct Input
        {
            T & model;
            std::optional<std::uint32_t> defaultLoad;

            static constexpr auto json_fields = std::tuple{
                "Name", [](auto & input) -> auto & { return input.model.*Name; },
                "Weight", [](auto & input) { return Common::JsonWireMember<Weight>{}(input.model); },
                "PrimaryDefaultLoad", [](auto & input) { return Common::JsonWireMember<Primary>{}(input.model); },
                "SecondaryDefaultLoad", [](auto & input) { return Common::JsonWireMember<Secondary>{}(input.model); },
                "DefaultLoad", Common::JsonWireMember<&Input::defaultLoad>{}};

            void apply()
            {
                if (defaultLoad) { model.*Primary = *defaultLoad; }
            }
        };
    };
}
