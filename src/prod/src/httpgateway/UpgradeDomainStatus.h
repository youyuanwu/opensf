#pragma once

#include <string>
#include <tuple>

namespace HttpGateway
{
    struct UpgradeDomainStatus
    {
        std::wstring Name;
        FABRIC_UPGRADE_DOMAIN_STATE State = FABRIC_UPGRADE_DOMAIN_STATE_INVALID;

        static constexpr auto json_fields = std::tuple{
            "Name", &UpgradeDomainStatus::Name,
            "State", Common::JsonWireMember<&UpgradeDomainStatus::State>{}};
    };
}
