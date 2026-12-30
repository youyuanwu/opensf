module;

#include "Common/ComContracts.h"
import opensf.fabricruntime.internal;
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"
#include "api/definitions/InterfacePointers.h"
#include "api/wrappers/ComEseLocalStoreSettingsResult.h"
#include "api/wrappers/ComKeyValueStoreReplicaSettingsResult.h"
#include "api/wrappers/ComKeyValueStoreReplicaSettings_V2Result.h"
#include "api/wrappers/ComSharedLogSettingsResult.h"

export module opensf.fabricruntime.settings;

export namespace Api
{
    Common::ComPointer<IFabricEseLocalStoreSettingsResult> CreateSettingsResult(
        IEseLocalStoreSettingsResultPtr const & impl)
    {
        return Common::make_com<ComEseLocalStoreSettingsResult, IFabricEseLocalStoreSettingsResult>(impl);
    }

    Common::ComPointer<IFabricKeyValueStoreReplicaSettingsResult> CreateSettingsResult(
        IKeyValueStoreReplicaSettingsResultPtr const & impl)
    {
        return Common::make_com<ComKeyValueStoreReplicaSettingsResult, IFabricKeyValueStoreReplicaSettingsResult>(impl);
    }

    Common::ComPointer<IFabricKeyValueStoreReplicaSettings_V2Result> CreateSettingsResult(
        IKeyValueStoreReplicaSettings_V2ResultPtr const & impl)
    {
        return Common::make_com<ComKeyValueStoreReplicaSettings_V2Result, IFabricKeyValueStoreReplicaSettings_V2Result>(impl);
    }

    Common::ComPointer<IFabricSharedLogSettingsResult> CreateSettingsResult(
        ISharedLogSettingsResultPtr const & impl)
    {
        return Common::make_com<ComSharedLogSettingsResult, IFabricSharedLogSettingsResult>(impl);
    }
}
