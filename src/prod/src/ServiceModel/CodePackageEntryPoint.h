// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace ServiceModel
{
    class CodePackageEntryPoint 
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        CodePackageEntryPoint();

        CodePackageEntryPoint(
            std::wstring const & entryPointLocation, 
            std::int64_t processId,
            std::wstring const & runAsUserName, 
            Common::DateTime const & nextActivationTime,        
            EntryPointStatus::Enum entryPointStatus,
            CodePackageEntryPointStatistics const & statistics,
            std::int64_t instanceId);

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_CODE_PACKAGE_ENTRY_POINT & publicCodePackageEntryPoint) const;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_CODE_PACKAGE_ENTRY_POINT const & publicCodePackageEntryPoint);

        __declspec(property(get=get_EntryPointLocation)) std::wstring const & EntryPointLocation;
        std::wstring const& get_EntryPointLocation() const { return entryPointLocation_; }

        __declspec(property(get=get_ProcessId)) std::int64_t ProcessId;
        std::int64_t get_ProcessId() const { return processId_; }

         __declspec(property(get=get_RunAsUserName)) std::wstring const & RunAsUserName;
        std::wstring const& get_RunAsUserName() const { return runAsUserName_; }

        __declspec(property(get=get_NextActivationTime)) Common::DateTime const & NextActivationTime;
        Common::DateTime const & get_NextActivationTime() const { return nextActivationTime_; }

        __declspec(property(get=get_EntryPointStatus)) EntryPointStatus::Enum EntryPointStatus;
        EntryPointStatus::Enum get_EntryPointStatus() const { return entryPointStatus_; }

        __declspec(property(get=get_Statistics)) CodePackageEntryPointStatistics const & Statistics;
        CodePackageEntryPointStatistics const & get_Statistics() const { return statistics_; }

        __declspec(property(get=get_InstanceId)) std::uint64_t InstanceId;
        std::uint64_t get_InstanceId() const { return instanceId_; }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::EntryPointLocation, entryPointLocation_);
            fields.Field(Constants::ProcessId, processId_);
            fields.Field(Constants::RunAsUserName, runAsUserName_);
            fields.Field(Constants::NextActivationTime, nextActivationTime_);
            fields.Enum(Constants::Status, entryPointStatus_);
            fields.Field(Constants::CodePackageEntryPointStatistics, statistics_);
            fields.Field(Constants::InstanceId, instanceId_);
        }

        FABRIC_FIELDS_07(entryPointLocation_, processId_, runAsUserName_, nextActivationTime_, entryPointStatus_, statistics_, instanceId_)

    private:
        std::wstring entryPointLocation_;
        std::int64_t processId_;
        std::wstring runAsUserName_;        
        Common::DateTime nextActivationTime_;        
        EntryPointStatus::Enum entryPointStatus_;
        CodePackageEntryPointStatistics statistics_;
        std::int64_t instanceId_;
    };
}
