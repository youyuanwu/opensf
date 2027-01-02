// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class CodePackageEntryPointStatistics 
        : public Serialization::FabricSerializable
    {
    public:
        CodePackageEntryPointStatistics();

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_CODE_PACKAGE_ENTRY_POINT_STATISTICS & publicCodePackageEntryPointStatistics) const;

        
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_CODE_PACKAGE_ENTRY_POINT_STATISTICS const & publicCodePackageEntryPointStatistics);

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

        static constexpr auto json_fields = std::tuple{
            "LastExitCode", Common::JsonWireMember<&CodePackageEntryPointStatistics::LastExitCode>{},
            // The SF JSON contract swaps these two timestamps; the binary record does not.
            "LastActivationTime", Common::JsonWireMember<&CodePackageEntryPointStatistics::LastExitTime>{},
            "LastExitTime", Common::JsonWireMember<&CodePackageEntryPointStatistics::LastActivationTime>{},
            "LastSuccessfulActivationTime", Common::JsonWireMember<&CodePackageEntryPointStatistics::LastSuccessfulActivationTime>{},
            "LastSuccessfulExitTime", Common::JsonWireMember<&CodePackageEntryPointStatistics::LastSuccessfulExitTime>{},
            "ActivationFailureCount", Common::JsonWireMember<&CodePackageEntryPointStatistics::ActivationFailureCount>{},
            "ContinuousActivationFailureCount", Common::JsonWireMember<&CodePackageEntryPointStatistics::ContinuousActivationFailureCount>{},
            "ExitFailureCount", Common::JsonWireMember<&CodePackageEntryPointStatistics::ExitFailureCount>{},
            "ContinuousExitFailureCount", Common::JsonWireMember<&CodePackageEntryPointStatistics::ContinuousExitFailureCount>{},
            "ActivationCount", Common::JsonWireMember<&CodePackageEntryPointStatistics::ActivationCount>{},
            "ExitCount", Common::JsonWireMember<&CodePackageEntryPointStatistics::ExitCount>{}};
    };
}
