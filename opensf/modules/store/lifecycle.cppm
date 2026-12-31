module;

#include "Store/ReplicatedStoreTypes.h"
#include "Store/ReplicatedStore.ChangeRoleAsyncOperation.h"
#include "Store/ReplicatedStore.OnDataLossAsyncOperation.h"
#include "Store/ReplicatedStore.OpenAsyncOperation.h"
#include "Store/ReplicatedStore.RestoreAsyncOperation.h"

export module opensf.store.lifecycle;
import std;

// Instantiate the trace and callback constructors before delayed-parsing importers use them.
template class Store::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::ReplicatedStore>;
using Completion = void (*)(Common::AsyncOperationSPtr const &);
template std::function<void(Common::AsyncOperationSPtr const &)>::function(Completion);

export namespace Common
{
    using ::Common::AsyncOperation;
}

export namespace Store
{
    using ::Store::ReplicatedStore;
}
