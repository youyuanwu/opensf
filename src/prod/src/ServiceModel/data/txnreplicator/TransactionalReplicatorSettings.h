// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/ComPointerFwd.h"
#include "Common/Win32Types.h"

struct IFabricCodePackageActivationContext;
struct IFabricConfigurationPackage;
struct IFabricTransactionalReplicatorSettingsResult;

namespace TxnReplicator
{
    class TransactionalReplicatorSettings;
    typedef std::unique_ptr<TransactionalReplicatorSettings> TransactionalReplicatorSettingsUPtr;

    class TransactionalReplicatorSettings
    {
    public:

        static const std::int64_t DefaultMinLogSizeInMBDivider;
        static const std::int64_t SmallestMinLogSizeInMB;
        static const std::int64_t SpareMaxStreamSizeInMB;

        // Gets the min log size in MB.
        // 0 MinLogSizeInMB indicates that CheckpointThresholdInMB / DefaultMinLogDivider needs to be used.
        static Common::ErrorCode GetMinLogSizeInMB(
            /* [in] */ Common::StringWriter & messageWriter,
            /* [in] */ std::int64_t checkpointThresholdinMB,
            /* [out] */ std::int64_t & minLogSizeInMB);

        // Load settings from public API
        static Common::ErrorCode FromPublicApi(
            /* [in] */ TRANSACTIONAL_REPLICATOR_SETTINGS const & transactionalReplicatorSettings2,
            /* [out] */ TransactionalReplicatorSettingsUPtr & output);

        // Load settings from config object
        static Common::ErrorCode FromConfig(
            /* [in] */ TRConfigBase const & trConfig,
            /* [out] */ TransactionalReplicatorSettingsUPtr & output);

        // Factory method that loads the settings from configuration package.
        static Common::SfResult FromConfig(
            /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            /* [in] */ std::wstring const & configurationPackageName,
            /* [in] */ std::wstring const & sectionName,
            /* [out] */ IFabricTransactionalReplicatorSettingsResult ** replicatorSettings);

        __declspec(property(get = get_Flags)) std::uint64_t Flags;
        std::uint64_t get_Flags() const
        {
            return flags_;
        }

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        // Define config properties
        DEFINE_TR_OVERRIDEABLE_CONFIG_PROPERTIES();

        void ToPublicApi(/* [out] */ TRANSACTIONAL_REPLICATOR_SETTINGS & transactionalReplicatorSettings);

    private:

        TransactionalReplicatorSettings();
        TransactionalReplicatorSettings(TransactionalReplicatorSettings const&);

        static Common::ErrorCode ReadFromConfigurationPackage(
            /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [out] */ TransactionalReplicatorSettingsUPtr & output);

        static Common::ErrorCode MoveIfValid(
            /* [in] */ TransactionalReplicatorSettingsUPtr && toBeValidated,
            /* [out] */ TransactionalReplicatorSettingsUPtr & output);

        static std::int64_t GetThrottleThresholdInMB(
            /* [in] */ std::int64_t throttleThresholdFactor,
            /* [in] */ std::int64_t checkpointThresholdInMB,
            /* [in] */ std::int64_t minLogSizeInMb);

        static Common::ErrorCode ValidateMinLogSize(
            /* [in] */ Common::StringWriter & messageWriter,
            /* [in] */ TransactionalReplicatorSettingsUPtr & toBeValidated,
            /* [in] */ std::shared_ptr<TRConfigValues> & defaultValues);

        static Common::ErrorCode ValidateLoggerSettings(
            /* [in] */ Common::StringWriter & messageWriter,
            /* [in] */ TransactionalReplicatorSettingsUPtr & toBeValidated);

        static Common::ErrorCode ValidateLogIOHealthReportSettings(
            /* [in] */ Common::StringWriter & messageWriter,
            /* [in] */ TransactionalReplicatorSettingsUPtr & toBeValidated,
            /* [in] */ std::shared_ptr<TRConfigValues> & defaultValues);

        static bool IsMultipleOf4(/* [in] */ std::int64_t value);

        static bool IsTRSettingsEx1FlagsUsed(/* [in] */ std::uint64_t const & flags);

        std::uint64_t flags_;

        DEFINE_TR_PRIVATE_CONFIG_MEMBERS();
    };
}
