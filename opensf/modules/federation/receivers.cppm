module;

#include "Federation/FederationPointers.h"
#include "Federation/Types.h"

namespace Transport { class MessageId; }
namespace Federation
{
    struct NodeInstance;
    class BroadcastManager;
    class MulticastManager;
}

export module opensf.federation.receivers;

export namespace Federation
{
    RequestReceiverContextUPtr CreateRoutedRequestReceiverContext(
        SiteNodeSPtr const & siteNode,
        PartnerNodeSPtr const & from,
        NodeInstance const & fromInstance,
        Transport::MessageId const & relatesToId,
        RequestReceiverContextUPtr && requestContext,
        bool sendAckToPreviousHop,
        bool isIdempotent);

    OneWayReceiverContextUPtr CreateRoutedOneWayReceiverContext(
        SiteNodeSPtr const & siteNode,
        PartnerNodeSPtr const & from,
        NodeInstance const & fromInstance,
        Transport::MessageId const & relatesToId,
        RequestReceiverContextUPtr && requestContext,
        bool sendAckToPreviousHop,
        bool isIdempotent);

    RequestReceiverContextUPtr CreateBroadcastRequestReceiverContext(
        SiteNodeSPtr const & siteNode,
        RequestReceiverContextUPtr && routedRequestContext,
        PartnerNodeSPtr const & from,
        NodeInstance const & fromInstance,
        Transport::MessageId const & relatesToId);

    OneWayReceiverContextUPtr CreateBroadcastAckReceiverContext(
        BroadcastManager & manager,
        Transport::MessageId const & broadcastId,
        PartnerNodeSPtr const & from,
        NodeInstance const & fromInstance);

    OneWayReceiverContextUPtr CreateMulticastAckReceiverContext(
        MulticastManager & manager,
        Transport::MessageId const & multicastId,
        PartnerNodeSPtr const & from,
        NodeInstance const & fromInstance);
}
