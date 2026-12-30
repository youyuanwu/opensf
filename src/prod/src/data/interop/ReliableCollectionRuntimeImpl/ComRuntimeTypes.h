#pragma once

#include "RuntimeTypes.h"
#include "Common/ComBaseImports.h"
import opensf.fabricruntime.internal;
#include <KUnknown.h>
#include "Common/ScopedHeap.h"
#include "ComStateProviderFactory.h"
#include "ConfigurationPackageChangeHandler.h"

namespace Data::Interop
{
    struct ReplicatorConfigSettingsResult
    {
        Common::ComPointer<IFabricReplicatorSettingsResult> v1ReplicatorSettingsResult;
        Common::ComPointer<IFabricTransactionalReplicatorSettingsResult> txnReplicatorSettingsResult;
        Common::ComPointer<IFabricSharedLogSettingsResult> sharedLogSettingsResult;
        Common::ComPointer<IFabricSecurityCredentialsResult> replicatorSecurityCredentialsResult;
    };

    HRESULT LoadReplicatorSettingsFromConfigPackage(
        /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
        /* [in] */ Common::ScopedHeap & heap,
        /* [in] */ ReplicatorConfigSettingsResult & configSettingsResult,
        /* [in] */ std::wstring & configPackageName,
        /* [in] */ std::wstring & replicatorSettingsSectionName,
        /* [in] */ std::wstring & replicatorSecuritySectionName,
        /* [out] */ FABRIC_REPLICATOR_SETTINGS const ** fabricReplicatorSettings,
        /* [out] */ TRANSACTIONAL_REPLICATOR_SETTINGS const ** txnReplicatorSettings,
        /* [out] */ KTLLOGGER_SHARED_LOG_SETTINGS const ** ktlLoggerSharedLogSettings);
}
