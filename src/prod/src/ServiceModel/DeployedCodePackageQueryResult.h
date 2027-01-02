// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class DeployedCodePackageQueryResult
        : public Serialization::FabricSerializable
    {
    public:
        DeployedCodePackageQueryResult();
        DeployedCodePackageQueryResult(
            std::wstring const & codePackageName,
            std::wstring const & codePackageVersion,
            std::wstring const & serviceManifestName,
            std::wstring const & servicePackageActivationId,
            HostType::Enum hostType,
            HostIsolationMode::Enum hostIsolationMode,
            DeploymentStatus::Enum deployedCodePackageStatus,
            std::uint32_t runFrequencyInterval,
            bool hasSetupEntryPoint,
            ServiceModel::CodePackageEntryPoint && mainEntryPoint,
            ServiceModel::CodePackageEntryPoint && setupEntryPoint,
            std::wstring const & serviceNameInternalUseOnly);

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_CODE_PACKAGE_QUERY_RESULT_ITEM & publicDeployedCodePackageQueryResult) const ;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_DEPLOYED_CODE_PACKAGE_QUERY_RESULT_ITEM const & publicDeployedCodePackageQueryResult);

        __declspec(property(get=get_CodePackageName)) std::wstring const &CodePackageName;
        std::wstring const& get_CodePackageName() const { return codePackageName_; }

         __declspec(property(get=get_CodePackageVersion)) std::wstring const &CodePackageVersion;
        std::wstring const& get_CodePackageVersion() const { return codePackageVersion_; }

        __declspec(property(get=get_ServiceManifestName)) std::wstring const & ServiceManifestName;
        std::wstring const& get_ServiceManifestName() const { return serviceManifestName_; }

        __declspec(property(get = get_ServicePackageActivationId)) std::wstring const & ServicePackageActivationId;
        std::wstring const & get_ServicePackageActivationId() const { return servicePackageActivationId_; }

        __declspec(property(get = get_HostType)) HostType::Enum HostType;
        HostType::Enum get_HostType() const { return hostType_; }

        __declspec(property(get = get_HostIsolationMode)) HostIsolationMode::Enum HostIsolationMode;
        HostIsolationMode::Enum get_HostIsolationMode() const { return hostIsolationMode_; }

        __declspec(property(get=get_DeploymentStatus)) DeploymentStatus::Enum DeployedCodePackageStatus;
        DeploymentStatus::Enum get_DeploymentStatus() const { return deployedCodePackageStatus_; }

        __declspec(property(get=get_RunFrequencyInterval)) std::uint32_t RunFrequencyInterval;
        std::uint32_t get_RunFrequencyInterval() const { return runFrequencyInterval_; }

        __declspec(property(get=get_EntryPoint)) CodePackageEntryPoint const &EntryPoint;
        CodePackageEntryPoint const& get_EntryPoint() const { return mainEntryPoint_; }

        __declspec(property(get=get_SetupEntryPoint)) CodePackageEntryPoint const &SetupEntryPoint;
        CodePackageEntryPoint const& get_SetupEntryPoint() const { return setupEntryPoint_; }        

        __declspec(property(get=get_HasSetupEntryPoint)) bool HasSetupEntryPoint;
        bool get_HasSetupEntryPoint() const { return hasSetupEntryPoint_; }        

        __declspec(property(get=get_NodeName, put=put_NodeName)) std::wstring const & NodeName;
        std::wstring const & get_NodeName() const { return nodeName_; }
        void put_NodeName(std::wstring const & value) { nodeName_ = value; }

        __declspec(property(get = get_ServiceNameInternalUseOnly)) std::wstring const &ServiceNameInternalUseOnly;
        std::wstring const& get_ServiceNameInternalUseOnly() const { return serviceNameInternalUseOnly_; }

        FABRIC_FIELDS_13(
            codePackageName_, 
            codePackageVersion_, 
            serviceManifestName_, 
            deployedCodePackageStatus_, 
            runFrequencyInterval_, 
            setupEntryPoint_, 
            mainEntryPoint_,
            hasSetupEntryPoint_, 
            servicePackageActivationId_, 
            hostType_, 
            hostIsolationMode_,
            nodeName_,
            serviceNameInternalUseOnly_);

    private:
        std::wstring codePackageName_;
        std::wstring codePackageVersion_;
        std::wstring serviceManifestName_;
        std::wstring servicePackageActivationId_;
        HostType::Enum hostType_;
        HostIsolationMode::Enum hostIsolationMode_;
        DeploymentStatus::Enum deployedCodePackageStatus_;
        std::uint32_t runFrequencyInterval_;
        CodePackageEntryPoint setupEntryPoint_;
        CodePackageEntryPoint mainEntryPoint_;
        bool hasSetupEntryPoint_;
        std::wstring nodeName_;

        std::wstring serviceNameInternalUseOnly_; // Do not include it in JSON serialization.

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &DeployedCodePackageQueryResult::codePackageName_,
            "Version", &DeployedCodePackageQueryResult::codePackageVersion_,
            "ServiceManifestName", &DeployedCodePackageQueryResult::serviceManifestName_,
            "Status", Common::JsonWireMember<&DeployedCodePackageQueryResult::deployedCodePackageStatus_>{},
            "RunFrequencyInterval", Common::JsonWireMember<&DeployedCodePackageQueryResult::runFrequencyInterval_>{},
            "SetupEntryPoint", &DeployedCodePackageQueryResult::setupEntryPoint_,
            "MainEntryPoint", &DeployedCodePackageQueryResult::mainEntryPoint_,
            "HasSetupEntryPoint", &DeployedCodePackageQueryResult::hasSetupEntryPoint_,
            "ServicePackageActivationId", &DeployedCodePackageQueryResult::servicePackageActivationId_,
            "HostType", Common::JsonWireMember<&DeployedCodePackageQueryResult::hostType_>{},
            "HostIsolationMode", Common::JsonWireMember<&DeployedCodePackageQueryResult::hostIsolationMode_>{}};
    };
}
