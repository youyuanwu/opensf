// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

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

        static const int64 DefaultMinLogSizeInMBDivider;
        static const int64 SmallestMinLogSizeInMB;
        static const int64 SpareMaxStreamSizeInMB;

        // Gets the min log size in MB.
        // 0 MinLogSizeInMB indicates that CheckpointThresholdInMB / DefaultMinLogDivider needs to be used.
        static Common::ErrorCode GetMinLogSizeInMB(
            Common::StringWriter & messageWriter,
            int64 checkpointThresholdinMB,
            int64 & minLogSizeInMB);

        // Load settings from public API
        static Common::ErrorCode FromPublicApi(
            TRANSACTIONAL_REPLICATOR_SETTINGS const & transactionalReplicatorSettings2,
            TransactionalReplicatorSettingsUPtr & output);

        // Load settings from config object
        static Common::ErrorCode FromConfig(
            TRConfigBase const & trConfig,
            TransactionalReplicatorSettingsUPtr & output);

        // Factory method that loads the settings from configuration package.
        static Common::SfResult FromConfig(
            Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            std::wstring const & configurationPackageName,
            std::wstring const & sectionName,
            IFabricTransactionalReplicatorSettingsResult ** replicatorSettings);

        __declspec(property(get = get_Flags)) uint64 Flags;
        uint64 get_Flags() const
        {
            return flags_;
        }

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        // Define config properties
        DEFINE_TR_OVERRIDEABLE_CONFIG_PROPERTIES();

        void ToPublicApi(TRANSACTIONAL_REPLICATOR_SETTINGS & transactionalReplicatorSettings);

    private:

        TransactionalReplicatorSettings();
        TransactionalReplicatorSettings(TransactionalReplicatorSettings const&);

        static Common::ErrorCode ReadFromConfigurationPackage(
            Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            TransactionalReplicatorSettingsUPtr & output);

        static Common::ErrorCode MoveIfValid(
            TransactionalReplicatorSettingsUPtr && toBeValidated,
            TransactionalReplicatorSettingsUPtr & output);

        static int64 GetThrottleThresholdInMB(
            int64 throttleThresholdFactor,
            int64 checkpointThresholdInMB,
            int64 minLogSizeInMb);

        static Common::ErrorCode ValidateMinLogSize(
            Common::StringWriter & messageWriter,
            TransactionalReplicatorSettingsUPtr & toBeValidated,
            std::shared_ptr<TRConfigValues> & defaultValues);

        static Common::ErrorCode ValidateLoggerSettings(
            Common::StringWriter & messageWriter,
            TransactionalReplicatorSettingsUPtr & toBeValidated);

        static Common::ErrorCode ValidateLogIOHealthReportSettings(
            Common::StringWriter & messageWriter,
            TransactionalReplicatorSettingsUPtr & toBeValidated,
            std::shared_ptr<TRConfigValues> & defaultValues);

        static bool IsMultipleOf4(int64 value);

        static bool IsTRSettingsEx1FlagsUsed(uint64 const & flags);

        uint64 flags_;

        DEFINE_TR_PRIVATE_CONFIG_MEMBERS();
    };
}
