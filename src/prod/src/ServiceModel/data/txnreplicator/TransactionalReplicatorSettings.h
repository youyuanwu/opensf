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
            /* [in] */ Common::StringWriter & messageWriter,
            /* [in] */ int64 checkpointThresholdinMB,
            /* [out] */ int64 & minLogSizeInMB);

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

        __declspec(property(get = get_Flags)) uint64 Flags;
        uint64 get_Flags() const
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

        static int64 GetThrottleThresholdInMB(
            /* [in] */ int64 throttleThresholdFactor,
            /* [in] */ int64 checkpointThresholdInMB,
            /* [in] */ int64 minLogSizeInMb);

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

        static bool IsMultipleOf4(/* [in] */ int64 value);

        static bool IsTRSettingsEx1FlagsUsed(/* [in] */ uint64 const & flags);

        uint64 flags_;

        DEFINE_TR_PRIVATE_CONFIG_MEMBERS();
    };
}
