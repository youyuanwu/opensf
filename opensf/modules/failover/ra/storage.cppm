module;

#include "Common/CompletedAsyncOperation.h"
#include "Common/EnumTrace.h"
#include "Common/FabricComponent.h"
#include "Common/FormatHandler.h"
#include "Common/RwLock.h"
#include "Common/TimeSpan.h"
#include "ServiceModel/PublicFabricTypes.h"
#include "Store/StorePointers.h"
#include "Store/IStoreBase.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/ra/Storage.Api.RowType.h"
#include "Reliability/Failover/ra/Storage.Api.OperationType.h"
#include "Reliability/Failover/ra/Storage.Api.RowIdentifier.h"
#include "Reliability/Failover/ra/Storage.Api.RowData.h"
#include "Reliability/Failover/ra/Storage.Api.Row.h"
#include "Reliability/Failover/ra/Storage.Api.IKeyValueStore.h"
#include "Reliability/Failover/ra/Storage.InMemoryKeyValueStoreState.h"
#include "Reliability/Failover/ra/Storage.InMemoryKeyValueStore.h"
#include "Reliability/Failover/ra/Storage.FaultInjectionAdapter.h"
#include "Reliability/Failover/ra/Storage.LocalStoreAdapter.h"
#include "Reliability/Failover/ra/Storage.KeyValueStoreFactory.h"

export module opensf.failover.ra.storage;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;

    namespace Storage
    {
        using ::Reliability::ReconfigurationAgentComponent::Storage::FaultInjectionAdapter;
        using ::Reliability::ReconfigurationAgentComponent::Storage::InMemoryKeyValueStore;
        using ::Reliability::ReconfigurationAgentComponent::Storage::InMemoryKeyValueStoreState;
        using ::Reliability::ReconfigurationAgentComponent::Storage::KeyValueStoreFactory;
        using ::Reliability::ReconfigurationAgentComponent::Storage::LocalStoreAdapter;

        namespace Api
        {
            using ::Reliability::ReconfigurationAgentComponent::Storage::Api::IKeyValueStore;
            using ::Reliability::ReconfigurationAgentComponent::Storage::Api::IKeyValueStoreSPtr;
            using ::Reliability::ReconfigurationAgentComponent::Storage::Api::Row;
            using ::Reliability::ReconfigurationAgentComponent::Storage::Api::RowData;
            using ::Reliability::ReconfigurationAgentComponent::Storage::Api::RowIdentifier;
        }
    }
}
