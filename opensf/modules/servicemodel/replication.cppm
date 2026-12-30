module;

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/ComUtility.h"
#include "Common/CommonConfig.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricEnvironment.h"
#include "Common/Path.h"
#include "Common/RootedObjectPointer.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/reliability/replication/REPointers.h"
#include "ServiceModel/reliability/replication/REConfigMacros.h"
#include "ServiceModel/reliability/replication/REConfigBase.h"
#include "ServiceModel/reliability/replication/REConfigValues.h"
#include "ServiceModel/reliability/replication/ReplicatorSettings.h"
#include "ServiceModel/reliability/replication/ComReplicatorSettingsResult.h"
#include "ServiceModel/data/txnreplicator/TRConfigPointers.h"
#include "ServiceModel/data/txnreplicator/TRConfigMacros.h"
#include "ServiceModel/data/txnreplicator/TRConfigBase.h"
#include "ServiceModel/data/txnreplicator/TRConfigValues.h"
#include "ServiceModel/data/txnreplicator/TransactionalReplicatorSettings.h"
#include "ServiceModel/data/txnreplicator/ComTransactionalReplicatorSettingsResult.h"
#include "ServiceModel/data/txnreplicator/SLConfigPointers.h"
#include "ServiceModel/data/txnreplicator/SLConfigMacros.h"
#include "ServiceModel/data/txnreplicator/SLConfigBase.h"
#include "ServiceModel/data/txnreplicator/SLConfigValues.h"
#include "ServiceModel/data/txnreplicator/KvsSystemServiceConfig.h"
#include "ServiceModel/data/txnreplicator/KtlLoggerSharedLogSettings.h"
#include "api/wrappers/ComSharedLogSettingsResult.h"

export module opensf.servicemodel.replication;

// Keep COM construction in the provider where the interfaces and their UUIDs are visible.
template Common::ComPointer<IFabricConfigurationPackage>::ComPointer(
    Common::ComPointer<IFabricConfigurationPackage> const &) noexcept;
template IFabricReplicatorSettingsResult *
    Common::ComPointer<IFabricReplicatorSettingsResult>::DetachNoRelease() noexcept;
template Common::RootedObjectPointer<Api::ISharedLogSettingsResult>::RootedObjectPointer(
    Api::ISharedLogSettingsResult *, Common::ComponentRootSPtr const &);
template std::shared_ptr<TxnReplicator::KtlLoggerSharedLogSettings>::shared_ptr(
    TxnReplicator::KtlLoggerSharedLogSettings *);
template Common::ComPointer<IFabricReplicatorSettingsResult>
    Common::make_com<Reliability::ReplicationComponent::ComReplicatorSettingsResult, IFabricReplicatorSettingsResult>(
        Reliability::ReplicationComponent::ReplicatorSettingsUPtr &);

export using ::IFabricReplicatorSettingsResult;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricSharedLogSettingsResult;
export using ::IFabricTransactionalReplicatorSettingsResult;
export using ::IFabricConfigurationPackage;
export using ::IFabricConfigurationPackage2;

export namespace Common
{
    using ::Common::ComPointer;
    using ::Common::ComUnknownBase;
    using ::Common::ComUtility;
    using ::Common::ComponentRoot;
    using ::Common::FabricEnvironment;
    using ::Common::Guid;
    using ::Common::Path;
    using ::Common::RootedObjectPointer;
    using ::Common::TimeSpan;
    using ::Common::make_com;
}

export namespace ServiceModel
{
    using ::ServiceModel::Parser;
}

export namespace Api
{
    using ::Api::ComSharedLogSettingsResult;
    using ::Api::ISharedLogSettingsResult;
    using ::Api::ISharedLogSettingsResultPtr;
}

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::ComReplicatorSettingsResult;
    using ::Reliability::ReplicationComponent::REConfigBase;
    using ::Reliability::ReplicationComponent::REConfigValues;
    using ::Reliability::ReplicationComponent::ReplicatorSettings;
    using ::Reliability::ReplicationComponent::ReplicatorSettingsUPtr;
}

export namespace TxnReplicator
{
    using ::TxnReplicator::ComTransactionalReplicatorSettingsResult;
    using ::TxnReplicator::KtlLoggerSharedLogSettings;
    using ::TxnReplicator::KtlLoggerSharedLogSettingsUPtr;
    using ::TxnReplicator::KvsSystemServiceConfig;
    using ::TxnReplicator::SLConfigBase;
    using ::TxnReplicator::SLConfigValues;
    using ::TxnReplicator::TRConfigBase;
    using ::TxnReplicator::TRConfigValues;
    using ::TxnReplicator::TransactionalReplicatorSettings;
    using ::TxnReplicator::TransactionalReplicatorSettingsUPtr;
}
