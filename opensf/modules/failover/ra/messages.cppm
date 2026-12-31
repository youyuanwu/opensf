module;

#include "Common/ActivityDescription.h"
#include "Common/ApiMonitoring.ApiNameDescription.h"
#include "Common/ApiMonitoring.Pointers.h"
#include "Common/AsyncOperation.h"
#include "Common/DateTime.h"
#include "Reliability/Failover/common/ReplicaTypes.h"
#include "ServiceModel/reliability/failover/FaultType.h"
#include "Reliability/Failover/ra/ProxyErrorCode.h"
#include "Reliability/Failover/ra/ProxyMessageFlags.h"
#include "Reliability/Failover/ra/ProxyRequestMessageBody.h"
#include "Reliability/Failover/ra/ProxyReplyMessageBody.h"
#include "Reliability/Failover/ra/ProxyUpdateServiceDescriptionReplyMessageBody.h"
#include "Reliability/Failover/ra/ReportFaultMessageBody.h"
#include "Reliability/Failover/ra/ExecutingOperation.h"
#include "Reliability/Failover/ra/ReplicaProxyStates.h"
#include "Reliability/Failover/ra/ReplicaProxy.h"
#include "Reliability/Failover/ra/Node.NodeDeactivationInfo.h"

export module opensf.failover.ra.messages;
import std;

template std::wstring Common::detail::wformat_handler::operator()(
    Reliability::ReconfigurationAgentComponent::ProxyMessageFlags::Enum const &) const;

export namespace Reliability
{
    using ::Reliability::ReplicaDescription;
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::ProxyErrorCode;
        using ::Reliability::ReconfigurationAgentComponent::ProxyRequestMessageBody;
        using ::Reliability::ReconfigurationAgentComponent::ProxyReplyMessageBody;
        using ::Reliability::ReconfigurationAgentComponent::ProxyUpdateServiceDescriptionReplyMessageBody;
        using ::Reliability::ReconfigurationAgentComponent::ReportFaultMessageBody;
        using ::Reliability::ReconfigurationAgentComponent::ReplicaProxy;
        namespace Node
        {
            using ::Reliability::ReconfigurationAgentComponent::Node::NodeDeactivationInfo;
        }
    }
}
