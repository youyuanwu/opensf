module;

#include "Reliability/Failover/common/ReplicaTypes.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricVersionInstance.h"
#include "Common/RootedObject.h"
#include "Transport/DatagramTypes.h"
#include "Transport/MessageTypes.h"
#include "Transport/UnreliableTransport.h"
#include "Reliability/Failover/common/RSMessage.h"
#include "Reliability/Failover/common/NodeDescription.h"
#include "Reliability/Failover/common/NodeUpMessageBody.h"
#include "Reliability/Failover/common/LFUMMessageBody.h"

export module opensf.failover.messages;

// Parse the delayed message constructors with the serializers visible.
template Transport::MessageUPtr Reliability::RSMessage::CreateMessage(Reliability::NodeUpMessageBody const &, bool) const;
template Transport::MessageUPtr Reliability::RSMessage::CreateMessage(Reliability::LFUMMessageBody const &, bool) const;
template Common::SfStatus Transport::MessageHeaders::Add(Transport::FabricActivityHeader const &);
template bool Transport::MessageHeaders::TryReadFirst(Transport::FabricActivityHeader &);

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::FabricActivityHeader;
    using ::Transport::HighPriorityHeader;
    using ::Transport::Message;
}

export namespace Reliability { using ::Reliability::RSMessage; }
