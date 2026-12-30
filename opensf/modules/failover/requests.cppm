module;

#include "Common/AsyncOperationFwd.h"
#include "Common/Global.h"
#include "Common/Random.h"
#include "Common/Guid.h"
#include "Common/RwLock.h"
#include "Common/TextTraceComponent.h"
#include "Common/TimeSpan.h"
import opensf.fabrictypes;
#include "Transport/TransportFwd.h"

namespace Common { class Uri; }
namespace ServiceModel
{
    class ServicePackageIdentifier;
    class ServicePackageVersionInstance;
}
namespace Reliability
{
    struct ConsistencyUnitId;
    struct FailoverUnitId;
    class IReliabilitySubsystem;
    class ServicePackageInfo;
}

#include "Reliability/Failover/common/Constants.h"
#include "Reliability/Failover/common/FailoverManagerId.h"
#include "Reliability/Failover/common/NodeUpOperationFactory.h"
#include "Reliability/Failover/common/SendReceiveToFMOperation.h"

export module opensf.failover.requests;

export namespace Reliability
{
    using ::Reliability::Constants;
    using ::Reliability::FailoverManagerId;
    using ::Reliability::NodeUpOperationFactory;
    using ::Reliability::SendReceiveToFMOperation;
}
