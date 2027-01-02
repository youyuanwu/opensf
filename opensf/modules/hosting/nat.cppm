// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.hosting.nat;
import std;

export namespace Hosting2
{
    struct NetworkIPAMConfig
    {
        static constexpr bool json_omit_empty = true;
        std::wstring Subnet;
        std::wstring Gateway;
    };

    struct NetworkIPAM
    {
        static constexpr bool json_omit_empty = true;
        std::vector<NetworkIPAMConfig> Config;
    };

    struct NetworkConfig
    {
        static constexpr bool json_omit_empty = true;
        std::wstring Name;
        std::wstring Driver;
        bool CheckDuplicate{};
        NetworkIPAM Ipam;
    };
}
