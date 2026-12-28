// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Federation/ComponentImports.h"
#include "Federation/SiteNodeTypes.h"
#include "Federation/RoutingHeader.h"
#include "Federation/RoutingManager.h"

module opensf.federation.receivers;

import std;

namespace Federation
{
    class RoutedRequestReceiverContext : public RequestReceiverContext
    {
    public:
        RoutedRequestReceiverContext(
            SiteNodeSPtr siteNode,
            PartnerNodeSPtr const & from,
            NodeInstance const & fromInstance,
            Transport::MessageId const & relatesToId,
            RequestReceiverContextUPtr && requestContext,
            bool sendAckToPreviousHop,
            bool isIdempotent);

        ~RoutedRequestReceiverContext();

        virtual void Reply(Transport::MessageUPtr && reply);

        virtual void Ignore();

    private:
        RequestReceiverContextUPtr requestContext_;
        bool sendAckToPreviousHop_;
        bool isIdempotent_;
    };
}

using namespace Transport;
using namespace Common;
using namespace Federation;
using namespace std;

RoutedRequestReceiverContext::RoutedRequestReceiverContext(
    SiteNodeSPtr siteNode,
    PartnerNodeSPtr const & from,
    NodeInstance const & fromInstance, 
    Transport::MessageId const & relatesToId,
    RequestReceiverContextUPtr && requestContext,
    bool sendAckToPreviousHop,
    bool isIdempotent)
    :   RequestReceiverContext(siteNode, from, fromInstance, relatesToId),
        requestContext_(move(requestContext)),
        sendAckToPreviousHop_(sendAckToPreviousHop),
        isIdempotent_(isIdempotent)
{
}

RoutedRequestReceiverContext::~RoutedRequestReceiverContext()
{
}

void RoutedRequestReceiverContext::Reply(MessageUPtr && reply)
{
    reply->Headers.Add(RelatesToHeader(this->RelatesToId));
    this->siteNode_->GetRoutingManager().SendReply(move(reply), this->From, this->RelatesToId, requestContext_, sendAckToPreviousHop_, isIdempotent_);
}

void RoutedRequestReceiverContext::Ignore()
{
    siteNode_->GetRoutingManager().TryRemoveMessageIdFromProcessingSet(this->RelatesToId);
}

RequestReceiverContextUPtr Federation::CreateRoutedRequestReceiverContext(
    SiteNodeSPtr const & siteNode,
    PartnerNodeSPtr const & from,
    NodeInstance const & fromInstance,
    Transport::MessageId const & relatesToId,
    RequestReceiverContextUPtr && requestContext,
    bool sendAckToPreviousHop,
    bool isIdempotent)
{
    return std::make_unique<RoutedRequestReceiverContext>(
        siteNode, from, fromInstance, relatesToId, std::move(requestContext), sendAckToPreviousHop, isIdempotent);
}
