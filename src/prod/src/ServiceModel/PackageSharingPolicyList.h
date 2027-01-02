// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class PackageSharingPolicyList
        : public Serialization::FabricSerializable
    {
        DEFAULT_COPY_CONSTRUCTOR(PackageSharingPolicyList)

    public:
        PackageSharingPolicyList();
        PackageSharingPolicyList(
            std::vector<PackageSharingPolicyQueryObject> const &);
        PackageSharingPolicyList(PackageSharingPolicyList && other);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

       __declspec(property(get=get_PackageSharingPolicy)) std::vector<PackageSharingPolicyQueryObject> const & PackageSharingPolicy;
       std::vector<PackageSharingPolicyQueryObject> const& get_PackageSharingPolicy() const { return packageSharingPolicies_; }

        PackageSharingPolicyList const & operator= (PackageSharingPolicyList && other);

        FABRIC_FIELDS_01(packageSharingPolicies_)

        Common::ErrorCode FromJsonString(std::wstring const & text);

    private:
        std::vector<PackageSharingPolicyQueryObject> packageSharingPolicies_;

    public:
        static constexpr auto json_fields = std::tuple{"PackageSharingPolicy", &PackageSharingPolicyList::packageSharingPolicies_};
    };
}
