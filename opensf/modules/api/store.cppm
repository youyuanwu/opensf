module;

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IEseLocalStoreSettingsResult.h"
#include "api/definitions/IKeyValueStoreItemMetadataResult.h"
#include "api/definitions/IKeyValueStoreItemResult.h"
#include "api/definitions/IKeyValueStoreReplicaSettingsResult.h"
#include "api/definitions/IKeyValueStoreReplicaSettings_V2Result.h"
#include "api/definitions/ISharedLogSettingsResult.h"
#include "api/definitions/IStatefulServiceReplicaStatusResult.h"
#include "api/wrappers/ComKeyValueStoreItemMetadataResult.h"
#include "api/wrappers/ComKeyValueStoreItemResult.h"

export module opensf.api.store;

export namespace Api
{
    using ::Api::IEseLocalStoreSettingsResultPtr;
    using ::Api::IKeyValueStoreItemMetadataResultPtr;
    using ::Api::IKeyValueStoreItemResultPtr;
    using ::Api::IKeyValueStoreReplicaSettingsResultPtr;
    using ::Api::IKeyValueStoreReplicaSettings_V2ResultPtr;
    using ::Api::ISharedLogSettingsResultPtr;
    using ::Api::IStatefulServiceReplicaStatusResultPtr;

    Common::ComPointer<IFabricKeyValueStoreItemResult> CreateItemResult(
        IKeyValueStoreItemResultPtr const & impl)
    {
        return Common::make_com<ComKeyValueStoreItemResult, IFabricKeyValueStoreItemResult>(impl);
    }

    Common::ComPointer<IFabricKeyValueStoreItemMetadataResult> CreateItemResult(
        IKeyValueStoreItemMetadataResultPtr const & impl)
    {
        return Common::make_com<ComKeyValueStoreItemMetadataResult, IFabricKeyValueStoreItemMetadataResult>(impl);
    }

    Common::ComPointer<IFabricKeyValueStoreEnumerator> CreateCopyEnumerator(
        IStoreEnumeratorPtr const & impl);
    Common::ComPointer<IFabricKeyValueStoreNotificationEnumerator> CreateNotificationEnumerator(
        IStoreNotificationEnumeratorPtr const & impl);
    Common::ComPointer<IFabricKeyValueStoreReplica> CreateStoreReplica(IKeyValueStoreReplicaPtr const & impl);
    IStoreEventHandlerPtr GetStoreEventHandler(IFabricStoreEventHandler * handler);
    IStoreEventHandlerPtr GetStoreEventHandler(IFabricStoreEventHandler2 * handler);
}

namespace Api
{
    Common::ComPointer<IFabricKeyValueStoreItemEnumerator> CreateItemEnumerator(
        IStoreItemEnumeratorPtr const & impl);
    Common::ComPointer<IFabricKeyValueStoreItemMetadataEnumerator> CreateItemEnumerator(
        IStoreItemMetadataEnumeratorPtr const & impl);
    Common::ComPointer<IFabricKeyValueStoreNotification> CreateNotification(
        IStoreItemPtr const & impl);
    Common::ComPointer<IFabricKeyValueStoreItemEnumerator> CreateItemEnumerator(
        IKeyValueStoreItemEnumeratorPtr const & impl);
    Common::ComPointer<IFabricKeyValueStoreItemMetadataEnumerator> CreateItemEnumerator(
        IKeyValueStoreItemMetadataEnumeratorPtr const & impl);
    IStorePostBackupHandlerPtr CreatePostBackupHandler(IFabricStorePostBackupHandler * handler);
}
