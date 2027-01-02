// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string_view>
#include <tuple>

#include <cstdint>

namespace ServiceModel
{
    typedef std::map<std::wstring, std::uint8_t> ApplicationTypeHealthPolicyMap;

    class ClusterHealthPolicy 
        : public Serialization::FabricSerializable
    {
    public:
        ClusterHealthPolicy();

        ClusterHealthPolicy(
            bool considerWarningAsError,
            std::uint8_t maxPercentUnhealthyNodes,
            std::uint8_t maxPercentUnhealthyApplications);

        ClusterHealthPolicy(ClusterHealthPolicy const & other) = default;
        ClusterHealthPolicy & operator = (ClusterHealthPolicy const & other) = default;
        
        ClusterHealthPolicy(ClusterHealthPolicy && other) = default;
        ClusterHealthPolicy & operator = (ClusterHealthPolicy && other) = default;

        ~ClusterHealthPolicy();

        __declspec(property(get = get_ApplicationTypeMap)) ApplicationTypeHealthPolicyMap const & ApplicationTypeMap;
        inline ApplicationTypeHealthPolicyMap const & get_ApplicationTypeMap() const { return applicationTypeMap_; }

        __declspec(property(get=get_ConsiderWarningAsError)) bool ConsiderWarningAsError;
        inline bool get_ConsiderWarningAsError() const { return considerWarningAsError_; }
        
        __declspec(property(get=get_MaxPercentUnhealthyNodes)) std::uint8_t MaxPercentUnhealthyNodes;
        inline std::uint8_t get_MaxPercentUnhealthyNodes() const { return maxPercentUnhealthyNodes_; }

        __declspec(property(get=get_MaxPercentUnhealthyApplications)) std::uint8_t MaxPercentUnhealthyApplications;
        inline std::uint8_t get_MaxPercentUnhealthyApplications() const { return maxPercentUnhealthyApplications_; }

        Common::ErrorCode AddApplicationTypeHealthPolicy(std::wstring && applicationTypeName, std::uint8_t maxPercentUnhealthyApplications);

        bool operator == (ClusterHealthPolicy const & other) const;
        bool operator != (ClusterHealthPolicy const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        Common::ErrorCode FromPublicApi(FABRIC_CLUSTER_HEALTH_POLICY const &);
        void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_CLUSTER_HEALTH_POLICY &) const;

        bool TryValidate(/* [out] */ std::wstring & validationErrorMessage) const;

        std::wstring ToString() const;
        static Common::ErrorCode FromString(std::wstring const &, /* [out] */ ClusterHealthPolicy &);
        
        FABRIC_FIELDS_04(considerWarningAsError_, maxPercentUnhealthyNodes_, maxPercentUnhealthyApplications_, applicationTypeMap_);

    private:
        bool considerWarningAsError_;
        std::uint8_t maxPercentUnhealthyNodes_;
        std::uint8_t maxPercentUnhealthyApplications_;
        ApplicationTypeHealthPolicyMap applicationTypeMap_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ConsiderWarningAsError", &ClusterHealthPolicy::considerWarningAsError_,
            "MaxPercentUnhealthyNodes", Common::JsonWireMember<&ClusterHealthPolicy::maxPercentUnhealthyNodes_>{},
            "MaxPercentUnhealthyApplications", Common::JsonWireMember<&ClusterHealthPolicy::maxPercentUnhealthyApplications_>{},
            "ApplicationTypeHealthPolicyMap", Common::JsonWireMember<&ClusterHealthPolicy::applicationTypeMap_>{}};

        static bool json_skip(std::string_view key)
        {
            return key == "ApplicationTypeHealthPolicyMap" && !Common::CommonConfig::GetConfig().get_EnableApplicationTypeHealthEvaluation();
        }
    };

    typedef std::shared_ptr<ClusterHealthPolicy> ClusterHealthPolicySPtr;
    typedef std::unique_ptr<ClusterHealthPolicy> ClusterHealthPolicyUPtr;
}

DEFINE_USER_MAP_UTILITY( std::wstring, std::uint8_t );

