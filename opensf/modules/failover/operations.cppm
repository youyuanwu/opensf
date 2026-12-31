module;

#include "../common/AsyncCallback.h"
#include "Reliability/Failover/common/ReplicaTypes.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricComponent.h"
#include "Common/FabricNodeConfig.h"
#include "Common/ProcessTerminationService.h"
#include "Common/Random.h"
#include "Common/RootedObject.h"
#include "Common/TextTraceComponent.h"
#include "Transport/MessageTypes.h"
#include "Transport/TransportFwd.h"
#include "Federation/FederationPointers.h"
#include "Hosting2/HostingPointerTypes.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Store/StorePointers.h"
#include "ktllogger/KtlLoggerPointers.h"
#include "client/ClientPointers.h"
#include "api/definitions/InterfacePointers.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/common/GenerationHeader.h"
#include "Reliability/Failover/common/NodeDescription.h"
#include "Reliability/Failover/common/NodeUpMessageBody.h"
#include "Reliability/Failover/common/LFUMMessageBody.h"
#include "Reliability/Failover/common/SendReceiveToFMOperation.h"
#include "Reliability/Failover/common/RALFUMUploadOperation.h"
#include "Reliability/Failover/IFederationWrapper.h"
namespace Transport { class IpcServer; }
#include "Reliability/Failover/IReliabilitySubsystem.h"

export module opensf.failover.operations;
import std;

export namespace ServiceModel
{
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServicePackageVersionInstance;
}

export namespace Reliability
{
    using ::Reliability::FailoverUnitId;
    using ::Reliability::FailoverUnitInfo;
    using ::Reliability::GenerationHeader;
    using ::Reliability::GenerationNumber;
    using ::Reliability::IReliabilitySubsystem;
    using ::Reliability::NodeDescription;
    using ::Reliability::NodeUpMessageBody;
    using ::Reliability::SendReceiveToFMOperation;
    using ::Reliability::ServicePackageInfo;

    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::LFUMUploadOperation;
    }
}

namespace Reliability
{
    class NodeUpOperation final : public SendReceiveToFMOperation
    {
    public:
        NodeUpOperation(
            IReliabilitySubsystem & reliabilitySubsystem,
            std::vector<ServicePackageInfo> && packages,
            bool isToFMM,
            bool anyReplicaFound);

    private:
        Transport::MessageUPtr CreateRequestMessage() const override;
        void OnAckReceived() override;

        std::vector<ServicePackageInfo> packages_;
        bool anyReplicaFound_;
    };

    export void SendNodeUp(
        IReliabilitySubsystem & reliability,
        std::vector<ServicePackageInfo> && packages,
        bool isToFMM,
        bool anyReplicaFound)
    {
        std::make_shared<NodeUpOperation>(reliability, std::move(packages), isToFMM, anyReplicaFound)->Send();
    }
}
