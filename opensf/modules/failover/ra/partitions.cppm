module;

#include "Reliability/Failover/ra/ProxyTypes.h"
#include "Common/FabricComponent.h"
#include "ServiceModel/HealthReportTypes.h"
#include "Reliability/LoadBalancing/Constants.h"
#include "Reliability/LoadBalancing/LoadMetric.h"
#include "Reliability/Failover/common/PLBLoadUtility.h"

namespace Common { template<typename T> class ReaderQueue; }
namespace Data::Log { class LogManager; }
#include "Reliability/Replication/ReplicationPointers.h"
#include "Reliability/Replication/IReplicatorFactory.h"
#include "data/txnreplicator/ITransactionalReplicatorFactory.h"

export module opensf.failover.ra.partitions;

export using ::KtlSystem;

export namespace ServiceModel
{
    using ::ServiceModel::HealthInformation;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::HealthReportSendOptions;
    using ::ServiceModel::HealthReportSendOptionsUPtr;
}
export namespace Reliability
{
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::PLBLoadUtility;
    namespace LoadBalancingComponent
    {
        using ::Reliability::LoadBalancingComponent::Constants;
        using ::Reliability::LoadBalancingComponent::LoadMetric;
    }
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::ComServicePartitionBase;
        using ::Reliability::ReconfigurationAgentComponent::ComStatefulServicePartition;
        using ::Reliability::ReconfigurationAgentComponent::ComStatelessServicePartition;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxy;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxySPtr;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxyWPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReadWriteStatusValue;
    }
}
