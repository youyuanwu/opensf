module;

#include <cstdint>
#include "../common/AsyncCallback.h"
#include "Common/RwLock.h"
#include "Common/TextTraceWriter.h"
#include "Management/ClusterManager/RolloutOperationTypes.h"
#include "Management/ClusterManager/ProcessProvisionContextAsyncOperationBase.h"

export module opensf.clustermanager.operations;
import std;

// ReadPrefix relies on unqualified Common names. Parse both templates here
// while their parameters are visible to Clang's delayed parser.
using namespace Common;
template void Common::TextTraceWriter::operator()(Common::StringLiteral, Common::StringLiteral, std::uint64_t const &) const;
template Management::ClusterManager::ProcessRolloutContextAsyncOperationBase *
    Common::AsyncOperation::End<Management::ClusterManager::ProcessRolloutContextAsyncOperationBase>(
        Common::AsyncOperationSPtr const &);
template Common::ErrorCode Store::StoreTransaction::ReadPrefix(
    std::wstring const &, std::wstring const &,
    std::vector<Management::ClusterManager::ApplicationTypeContext> &) const;

export namespace Common
{
    using ::Common::AcquireExclusiveLock;
    using ::Common::ActivityId;
    using ::Common::AsyncCallback;
    using ::Common::AsyncOperation;
    using ::Common::AsyncOperationSPtr;
    using ::Common::ByteBuffer;
    using ::Common::ErrorCode;
    using ::Common::ExclusiveLock;
    using ::Common::NamingUri;
    using ::Common::StringLiteral;
    using ::Common::TimedAsyncOperation;
    using ::Common::TimeSpan;
}

export namespace Store
{
    using ::Store::ReplicaActivityId;
    using ::Store::StoreTransaction;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::DeleteServiceDescription;
}

export namespace Management
{
    using ::Management::ManagementConfig;
}

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::ApplicationContext;
    using ::Management::ClusterManager::ApplicationTypeContext;
    using ::Management::ClusterManager::ApplicationUpgradeContext;
    using ::Management::ClusterManager::ComposeDeploymentContext;
    using ::Management::ClusterManager::ComposeDeploymentUpgradeContext;
    using ::Management::ClusterManager::Constants;
    using ::Management::ClusterManager::FabricProvisionContext;
    using ::Management::ClusterManager::ImageBuilderAsyncOperationExecutor;
    using ::Management::ClusterManager::ImageBuilderAsyncOperationExecutorUPtr;
    using ::Management::ClusterManager::ProcessProvisionContextAsyncOperationBase;
    using ::Management::ClusterManager::ProcessRolloutContextAsyncOperationBase;
    using ::Management::ClusterManager::RolloutManager;
    using ::Management::ClusterManager::ServiceContext;
    using ::Management::ClusterManager::ServiceModelApplicationId;
    using ::Management::ClusterManager::ServiceModelServiceManifestDescription;
    using ::Management::ClusterManager::ServiceModelServiceNameEx;
    using ::Management::ClusterManager::ServiceModelVersion;
    using ::Management::ClusterManager::SingleInstanceDeploymentContext;
    using ::Management::ClusterManager::SingleInstanceDeploymentUpgradeContext;
    using ::Management::ClusterManager::StoreDataApplicationManifest;
    using ::Management::ClusterManager::StoreDataComposeDeploymentInstance;
    using ::Management::ClusterManager::StoreDataGlobalInstanceCounter;
    using ::Management::ClusterManager::StoreDataServiceManifest;
    using ::Management::ClusterManager::StoreDataSingleInstanceApplicationInstance;
}
