module;

#include "query/SpecificationTypes.h"
#include "ServiceModel/HealthStateTypes.h"
#include "ServiceModel/FailoverQueryResultHelpers.h"
#include "ServiceModel/HostingQueryResultHelpers.h"
#include "ServiceModel/QueryListResultHelpers.h"
#include "ServiceModel/reliability/failover/ConsistencyUnitId.h"
#include "Reliability/Failover/common/Constants.h"

export module opensf.query.specifications;
import std;

// Parse the delayed merge and result wrapper templates before importing them.
template class Query::AggregateHealthParallelQuerySpecificationBase<ServiceModel::ApplicationQueryResult, std::wstring>;
template Common::ErrorCode ServiceModel::QueryResult::MoveList(std::vector<ServiceModel::ApplicationAggregatedHealthState> &);
template ServiceModel::QueryResult::QueryResult(std::vector<ServiceModel::DeployedCodePackageQueryResult> &&);
template std::shared_ptr<Query::QuerySpecification>::shared_ptr(
    std::shared_ptr<Query::ParallelQuerySpecification> &&) noexcept;
using NodeResults = std::map<Federation::NodeId, ServiceModel::NodeQueryResult>;
template NodeResults::iterator NodeResults::erase(NodeResults::const_iterator);

export namespace Common
{
    using ::Common::ActivityId;
    using ::Common::ErrorCode;
    using ::Common::Guid;
    using ::Common::StringLiteral;
    using ::Common::TimeSpan;
    using ::Common::operator==;
    using ::Common::operator!=;
}

export namespace Federation { using ::Federation::NodeId; }
export namespace Reliability { using ::Reliability::Constants; }

export namespace Transport
{
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationAggregatedHealthState;
    using ::ServiceModel::ApplicationQueryResult;
    using ::ServiceModel::Constants;
    using ::ServiceModel::DeployedApplicationAggregatedHealthState;
    using ::ServiceModel::DeployedApplicationQueryResult;
    using ::ServiceModel::DeployedCodePackageQueryResult;
    using ::ServiceModel::MergedQueryListPager;
    using ::ServiceModel::NodeAggregatedHealthState;
    using ::ServiceModel::NodeQueryResult;
    using ::ServiceModel::PartitionAggregatedHealthState;
    using ::ServiceModel::QueryArgumentMap;
    using ::ServiceModel::QueryResult;
    using ::ServiceModel::ReplicaAggregatedHealthState;
    using ::ServiceModel::ServiceAggregatedHealthState;
    using ::ServiceModel::ServicePartitionQueryResult;
    using ::ServiceModel::ServiceQueryResult;
    using ::ServiceModel::ServiceReplicaQueryResult;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
}

export namespace Query
{
    using ::Query::AggregateHealthParallelQuerySpecificationBase;
    using ::Query::ParallelQuerySpecification;
    using ::Query::QueryAddressGenerator;
    using ::Query::QueryAddresses;
    using ::Query::QueryArgument;
    using ::Query::QueryConfig;
    using ::Query::QuerySpecification;
    using ::Query::QuerySpecificationSPtr;
    using ::Query::QuerySpecificationStore;
}
