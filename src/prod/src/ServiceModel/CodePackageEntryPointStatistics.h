// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace ServiceModel
{
    class CodePackageEntryPointStatistics 
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        CodePackageEntryPointStatistics();

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_CODE_PACKAGE_ENTRY_POINT_STATISTICS & publicCodePackageEntryPointStatistics) const;

        
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_CODE_PACKAGE_ENTRY_POINT_STATISTICS const & publicCodePackageEntryPointStatistics);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(Constants::LastExitCode, LastExitCode);
            fields.Field(Constants::LastActivationTime, LastExitTime);
            fields.Field(Constants::LastExitTime, LastActivationTime);
            fields.Field(Constants::LastSuccessfulActivationTime, LastSuccessfulActivationTime);
            fields.Field(Constants::LastSuccessfulExitTime, LastSuccessfulExitTime);
            fields.Field(Constants::ActivationFailureCount, ActivationFailureCount);
            fields.Field(Constants::ContinuousActivationFailureCount, ContinuousActivationFailureCount);
            fields.Field(Constants::ExitFailureCount, ExitFailureCount);
            fields.Field(Constants::ContinuousExitFailureCount, ContinuousExitFailureCount);
            fields.Field(Constants::ActivationCount, ActivationCount);
            fields.Field(Constants::ExitCount, ExitCount);
        }

        FABRIC_FIELDS_11(LastExitCode, LastActivationTime, LastExitTime, LastSuccessfulActivationTime, LastSuccessfulExitTime, ActivationFailureCount, ContinuousActivationFailureCount, ExitFailureCount, ContinuousExitFailureCount, ActivationCount, ExitCount)

    public:
        std::uint32_t LastExitCode;
        Common::DateTime LastActivationTime;
        Common::DateTime LastExitTime;
        Common::DateTime LastSuccessfulActivationTime;
        Common::DateTime LastSuccessfulExitTime;
        std::uint32_t ActivationFailureCount;
        std::uint32_t ContinuousActivationFailureCount;
        std::uint32_t ExitFailureCount;
        std::uint32_t ContinuousExitFailureCount;
        std::uint32_t ActivationCount;
        std::uint32_t ExitCount;

    };
}
