#pragma once

#include "Common/FabricComponent.h"
#include "Common/RootedObject.h"
#include "Common/TextTraceComponent.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/QueryResultTypes.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/LoadMetricInformation.h"
#include "ServiceModel/ClusterLoadInformationQueryResult.h"
#include "ServiceModel/NodeLoadMetricInformation.h"
#include "ServiceModel/NodeLoadInformationQueryResult.h"
#include "ServiceModel/ApplicationLoadMetricInformation.h"
#include "ServiceModel/ApplicationLoadInformationQueryResult.h"
#include "ServiceModel/UnplacedReplicaInformationQueryResult.h"
#include "ServiceModel/PartitionLoadInformationQueryResult.h"
#include "ServiceModel/ReplicaLoadInformationQueryResult.h"
#include "ServiceModel/QueryResultHelpersEnum.h"
#include "ServiceModel/QueryResultListWrapperBase.h"
#include "ServiceModel/QueryResultListWrapper.h"
#include "ServiceModel/FailoverQueryResultHelpers.h"
#include "ServiceModel/QueryResultWrapperString.h"
#include "ServiceModel/ListPager.h"
#include "ServiceModel/QueryResult.h"

namespace Query
{
    class QuerySpecification;
    using QuerySpecificationSPtr = std::shared_ptr<QuerySpecification>;
}

#include "query/QueryMessageHandler.h"
#include "QueryHelper.h"
