#pragma once

namespace Hosting2
{
    class OneboxHostingConfig : public Common::ComponentConfig
    {
        DECLARE_COMPONENT_CONFIG(OneboxHostingConfig, "OneboxHosting")
        TEST_CONFIG_ENTRY(bool, L"Hosting", RunApplicationsAsCurrentUser, false, Common::ConfigEntryUpgradePolicy::Static);

    public:
        static bool UseCurrentUser()
        {
            static OneboxHostingConfig config;
            return config.RunApplicationsAsCurrentUser &&
                getuid() != 0 && geteuid() != 0 && !HostingConfig::GetConfig().RunAsPolicyEnabled;
        }
    };
}
