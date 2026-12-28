// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceGroup
{
    class Utility
    {
    public:
        static bool ExtractMemberServiceLocation(
            Naming::ResolvedServicePartitionSPtr const & serviceGroupLocation,
            std::wstring const & serviceName,
            Naming::ResolvedServicePartitionSPtr & serviceMemberLocation);

        static bool ParseServiceGroupAddress(
            std::wstring const & serviceGroupAddress,
            std::wstring const & pattern,
            std::wstring & memberServiceAddress);

        static bool TryConvertToServiceGroupMembers(
            Reliability::ServiceTableEntry const & ste,
            std::vector<Reliability::ServiceTableEntrySPtr> & results);

        static bool TryExtractServiceGroupMemberAddresses(
            std::wstring const & serviceGroupAddress,
            std::map<std::wstring, std::wstring> & memberServiceAddresses);
    };
}
