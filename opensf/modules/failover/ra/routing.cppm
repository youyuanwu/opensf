module;

#include "Common/ComponentRoot.h"
#include "Common/RootedObject.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/HealthManager/ReportHealthMessageBody.h"
#include "ServiceModel/management/HealthManager/GetSequenceStreamProgressMessageBody.h"
#include "Transport/DatagramTypes.h"
#include "Transport/MessageTypes.h"
#include "Transport/UnreliableTransport.h"
#include "client/ClientServerTransport/ClientServerRequestMessage.h"
#include "client/ClientServerTransport/HealthManagerTcpMessage.h"
#include "Reliability/Failover/common/RSMessage.h"
#include "Reliability/Failover/common/IMessageMetadata.h"
#include "Reliability/Failover/ra/Message.h"
#include "Reliability/Failover/ra/Communication.MessageTarget.h"
#include "Reliability/Failover/ra/Communication.StalenessCheckType.h"
#include "Reliability/Failover/ra/Communication.MessageMetadata.h"
#include "Reliability/Failover/ra/Communication.MessageMetadataTable.h"

export module opensf.failover.ra.routing;

export namespace ClientServerTransport { using ::ClientServerTransport::HealthManagerTcpMessage; }
export namespace Transport
{
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    using ::Transport::ActorHeader;
}
export namespace Reliability
{
    using ::Reliability::RSMessage;
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::RAMessage;
        namespace Communication
        {
            using ::Reliability::ReconfigurationAgentComponent::Communication::MessageMetadata;
            using ::Reliability::ReconfigurationAgentComponent::Communication::MessageMetadataTable;
        }
    }
}
