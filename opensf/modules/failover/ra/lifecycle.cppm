module;

#include "Common/AssertWF.h"
#include "Common/EnumTrace.h"
#include "ServiceModel/PublicFabricTypes.h"
#include "Common/ErrorCode.h"
#include "Common/FormatHandler.h"
#include "Reliability/Failover/ra/AccessStatus.h"
#include "Reliability/Failover/ra/AccessStatusType.h"
#include "Reliability/Failover/ra/ReadWriteStatusValue.h"
#include "Reliability/Failover/ra/ReadWriteStatusState.h"
#include "Reliability/Failover/ra/ProxyMessageFlags.h"
#include "Reliability/Failover/ra/ReplicaCloseModeName.h"
#include "Reliability/Failover/ra/ReplicaCloseMode.h"
namespace Common { class FabricCodeVersion; }
#include "Reliability/Failover/ra/Upgrade.FabricCodeVersionProperties.h"
#include "Reliability/Failover/ra/Upgrade.FabricCodeVersionClassifier.h"

export module opensf.failover.ra.lifecycle;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReadWriteStatusState;
    using ::Reliability::ReconfigurationAgentComponent::ReadWriteStatusValue;
    using ::Reliability::ReconfigurationAgentComponent::ReplicaCloseMode;

    namespace Upgrade
    {
        using ::Reliability::ReconfigurationAgentComponent::Upgrade::FabricCodeVersionClassifier;
        using ::Reliability::ReconfigurationAgentComponent::Upgrade::FabricCodeVersionProperties;
    }
}
