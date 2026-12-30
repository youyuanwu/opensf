#pragma once

#include "RuntimeTypes.h"
#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricruntime.internal;
#else
#include <FabricRuntime_.h>
#endif
#include <KUnknown.h>
#include "Common/ComUnknownBase.h"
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
        Data::Utilities::PartitionedReplicaId const & prId,
        Common::ScopedHeap & heap,
        ReplicatorConfigSettingsResult & configSettingsResult,
        std::wstring & configPackageName,
        std::wstring & replicatorSettingsSectionName,
        std::wstring & replicatorSecuritySectionName,
        FABRIC_REPLICATOR_SETTINGS const ** fabricReplicatorSettings,
        TRANSACTIONAL_REPLICATOR_SETTINGS const ** txnReplicatorSettings,
        KTLLOGGER_SHARED_LOG_SETTINGS const ** ktlLoggerSharedLogSettings);
}
