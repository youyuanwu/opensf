// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ComponentImports.h"

export module opensf.hosting.nat;
import std;

export namespace Hosting2
{
    class NetworkIPAMConfig : public Common::IFabricJsonSerializable
    {
    public:
        NetworkIPAMConfig();

        NetworkIPAMConfig(
            std::wstring subnet,
            std::wstring gateway);

        ~NetworkIPAMConfig() {}

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY_IF(NetworkIPAMConfig::Subnet, subnet_, !subnet_.empty())
            SERIALIZABLE_PROPERTY_IF(NetworkIPAMConfig::Gateway, gateway_, !gateway_.empty())
        END_JSON_SERIALIZABLE_PROPERTIES()

    private:
        std::wstring subnet_;
        std::wstring gateway_;

        static Common::WStringLiteral const Subnet;
        static Common::WStringLiteral const Gateway;
    };

    class NetworkIPAM : public Common::IFabricJsonSerializable
    {
    public:
        NetworkIPAM();

        NetworkIPAM(std::vector<Hosting2::NetworkIPAMConfig> ipamConfig);

        ~NetworkIPAM() {}

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY_IF(NetworkIPAM::Config, ipamConfig_, !ipamConfig_.empty())
        END_JSON_SERIALIZABLE_PROPERTIES()

    private:
        std::vector<Hosting2::NetworkIPAMConfig> ipamConfig_;

        static Common::WStringLiteral const Config;
    };

    class NetworkConfig : public Common::IFabricJsonSerializable
    {
    public:
        NetworkConfig();

        NetworkConfig(
            std::wstring name,
            std::wstring driver,
            bool checkDuplicate,
            Hosting2::NetworkIPAM networkIPAM);

        ~NetworkConfig() {}

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY_IF(NetworkConfig::NetworkName, name_, !name_.empty())
            SERIALIZABLE_PROPERTY_IF(NetworkConfig::Driver, driver_, !driver_.empty())
            SERIALIZABLE_PROPERTY(NetworkConfig::CheckDuplicate, checkDuplicate_)
            SERIALIZABLE_PROPERTY(NetworkConfig::NetworkIPAM, networkIPAM_)
        END_JSON_SERIALIZABLE_PROPERTIES()

    private:
        std::wstring name_;
        std::wstring driver_;
        bool checkDuplicate_;
        NetworkIPAM networkIPAM_;

        static Common::WStringLiteral const NetworkName;
        static Common::WStringLiteral const Driver;
        static Common::WStringLiteral const CheckDuplicate;
        static Common::WStringLiteral const NetworkIPAM;
    };
}
