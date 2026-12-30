module;

#include "Common/ComContracts.h"
import opensf.fabricruntime.internal;
#include "Common/ComAsyncOperationContext.h"
#include "Common/ComStringResult.h"
#include "Common/ComUnknownBase.h"
#include "Common/Guid.h"
#include "Common/ScopedHeap.h"

namespace Common { class NamingUri; }
namespace Store { class RestoreSettings; }

#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IDataLossHandler.h"
#include "api/definitions/IStateProvider.h"
#include "api/definitions/IStatelessServiceFactory.h"
#include "api/definitions/IStatelessServiceInstance.h"
#include "api/definitions/IEseLocalStoreSettingsResult.h"
#include "api/definitions/IKeyValueStoreItemMetadataResult.h"
#include "api/definitions/IKeyValueStoreItemResult.h"
#include "api/definitions/IStatefulServiceReplica.h"
#include "api/definitions/IKeyValueStoreReplica.h"
#include "api/definitions/IKeyValueStoreReplicaFactory.h"
#include "api/definitions/IKeyValueStoreReplicaSettingsResult.h"
#include "api/definitions/IKeyValueStoreReplicaSettings_V2Result.h"
#include "api/definitions/ISharedLogSettingsResult.h"
#include "api/definitions/IStatefulServiceReplicaStatusResult.h"
#include "api/definitions/ISecondaryEventHandler.h"
#include "api/definitions/IStoreEventHandler.h"
#include "api/wrappers/ComEseLocalStoreSettingsResult.h"
#include "api/wrappers/ComKeyValueStoreItemMetadataResult.h"
#include "api/wrappers/ComKeyValueStoreItemResult.h"
#include "api/wrappers/ComKeyValueStoreReplicaFactory.h"
#include "api/wrappers/ComKeyValueStoreReplicaSettingsResult.h"
#include "api/wrappers/ComKeyValueStoreReplicaSettings_V2Result.h"
#include "api/wrappers/ComProxySecondaryEventHandler.h"
#include "api/wrappers/ComSharedLogSettingsResult.h"
#include "api/wrappers/ComStatefulServiceFactory.h"
#include "api/wrappers/ComStatefulServiceReplica.h"
#include "api/wrappers/ComStatefulServiceReplicaStatusResult.h"
#include "api/wrappers/ComStoreEventHandler.h"
#include "api/wrappers/ComDataLossHandler.h"
#include "api/wrappers/ComProxyStatelessServiceFactory.h"
#include "api/wrappers/ComStateProvider.h"
#include "api/wrappers/ComStatelessServiceFactory.h"
#include "api/wrappers/ComStatelessServiceInstance.h"

export module opensf.api.store;

export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricDataLossHandler;
export using ::IFabricKeyValueStoreItemMetadataResult;
export using ::IFabricKeyValueStoreItemResult;
export using ::IFabricKeyValueStoreReplica;
export using ::IFabricOperationDataStream;
export using ::IFabricReplicator;
export using ::IFabricSecondaryEventHandler;
export using ::IFabricStateProvider;
export using ::IFabricStatefulServiceFactory;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStatefulServiceReplica;
export using ::IFabricStatefulServiceReplicaStatusResult;
export using ::IFabricStatelessServiceFactory;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStatelessServicePartition;
export using ::IFabricStoreEventHandler;
export using ::IFabricStoreEventHandler2;
export using ::IFabricStringResult;
export using ::IID_IFabricOperationDataStream;
export using ::IID_IFabricReplicator;
export using ::IID_IFabricStatefulServiceReplica;
export using ::IID_IFabricStatelessServiceInstance;
export using ::IID_IFabricStoreEventHandler2;
export using ::IID_IFabricStringResult;

using ::IFabricKeyValueStoreEnumerator;
using ::IFabricKeyValueStoreEnumerator2;
using ::IFabricKeyValueStoreItemEnumerator;
using ::IFabricKeyValueStoreItemEnumerator2;
using ::IFabricKeyValueStoreItemMetadataEnumerator;
using ::IFabricKeyValueStoreItemMetadataEnumerator2;
using ::IFabricKeyValueStoreNotification;
using ::IFabricKeyValueStoreNotificationEnumerator;
using ::IFabricKeyValueStoreNotificationEnumerator2;
using ::IFabricKeyValueStoreReplica2;
using ::IFabricKeyValueStoreReplica3;
using ::IFabricKeyValueStoreReplica4;
using ::IFabricKeyValueStoreReplica5;
using ::IFabricKeyValueStoreReplica6;
using ::IFabricStorePostBackupHandler;
using ::IID_IFabricKeyValueStoreEnumerator;
using ::IID_IFabricKeyValueStoreEnumerator2;
using ::IID_IFabricKeyValueStoreItemEnumerator;
using ::IID_IFabricKeyValueStoreItemEnumerator2;
using ::IID_IFabricKeyValueStoreItemMetadataEnumerator;
using ::IID_IFabricKeyValueStoreItemMetadataEnumerator2;
using ::IID_IFabricKeyValueStoreNotification;
using ::IID_IFabricKeyValueStoreNotificationEnumerator;
using ::IID_IFabricKeyValueStoreNotificationEnumerator2;
using ::IID_IFabricKeyValueStoreReplica;
using ::IID_IFabricKeyValueStoreReplica2;
using ::IID_IFabricKeyValueStoreReplica3;
using ::IID_IFabricKeyValueStoreReplica4;
using ::IID_IFabricKeyValueStoreReplica5;
using ::IID_IFabricKeyValueStoreReplica6;

export namespace Common
{
    using ::Common::ComAsyncOperationContext;
    using ::Common::ComStringResult;
}

export namespace Api
{
    using ::Api::ComDataLossHandler;
    using ::Api::ComProxyStatelessServiceFactory;
    using ::Api::ComStateProvider;
    using ::Api::ComStatelessServiceFactory;
    using ::Api::ComStatelessServiceInstance;
    using ::Api::IStatelessServiceFactory;
    using ::Api::ComEseLocalStoreSettingsResult;
    using ::Api::ComKeyValueStoreItemMetadataResult;
    using ::Api::ComKeyValueStoreItemResult;
    using ::Api::ComKeyValueStoreReplicaFactory;
    using ::Api::ComKeyValueStoreReplicaSettingsResult;
    using ::Api::ComKeyValueStoreReplicaSettings_V2Result;
    using ::Api::ComProxySecondaryEventHandler;
    using ::Api::ComSharedLogSettingsResult;
    using ::Api::ComStatefulServiceFactory;
    using ::Api::ComStatefulServiceReplica;
    using ::Api::ComStatefulServiceReplicaStatusResult;
    using ::Api::ComStoreEventHandler;
    using ::Api::IEseLocalStoreSettingsResultPtr;
    using ::Api::IKeyValueStoreItemMetadataResultPtr;
    using ::Api::IKeyValueStoreItemResultPtr;
    using ::Api::IKeyValueStoreReplicaSettingsResultPtr;
    using ::Api::IKeyValueStoreReplicaSettings_V2ResultPtr;
    using ::Api::ISecondaryEventHandler;
    using ::Api::ISharedLogSettingsResultPtr;
    using ::Api::IStatefulServiceReplica;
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
    inline const auto StoreEventHandlerId = CLSID_ComStoreEventHandler;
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
