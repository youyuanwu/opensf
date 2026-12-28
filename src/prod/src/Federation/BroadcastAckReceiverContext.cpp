// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Federation/ComponentImports.h"
#include "Federation/BroadcastTypes.h"

module opensf.federation.receivers;

import std;

namespace Federation
{
    class BroadcastAckReceiverContext : public OneWayReceiverContext
    {
    public:
        BroadcastAckReceiverContext(
            BroadcastManager & manager,
            Transport::MessageId const & broadcastId,
            PartnerNodeSPtr const & from,
            NodeInstance const & fromInstance);

        ~BroadcastAckReceiverContext();

        virtual void Accept();

        virtual void Reject(Common::ErrorCode const & error, Common::ActivityId const & activityId = Common::ActivityId::Empty);

        virtual void Ignore();

    private:
        BroadcastManager & manager_;
        Transport::MessageId broadcastId_;
    };
}

using namespace Transport;
using namespace Common;
using namespace Federation;

BroadcastAckReceiverContext::BroadcastAckReceiverContext(
    BroadcastManager & manager,
    MessageId const & broadcastId,
    PartnerNodeSPtr const & from,
    NodeInstance const & fromInstance)
    :   OneWayReceiverContext(from, fromInstance, broadcastId),
        manager_(manager),
        broadcastId_(broadcastId)
{
}

BroadcastAckReceiverContext::~BroadcastAckReceiverContext()
{
}

void BroadcastAckReceiverContext::Accept()
{
    manager_.ProcessBroadcastLocalAck(broadcastId_, ErrorCode::Success());
}

void BroadcastAckReceiverContext::Reject(ErrorCode const & error, ActivityId const & activityId)
{
    static_cast<void>(activityId);
    manager_.ProcessBroadcastLocalAck(broadcastId_, error);
}

void BroadcastAckReceiverContext::Ignore()
{
    Reject(ErrorCodeValue::NotReady);
}

OneWayReceiverContextUPtr Federation::CreateBroadcastAckReceiverContext(
    BroadcastManager & manager,
    Transport::MessageId const & broadcastId,
    PartnerNodeSPtr const & from,
    NodeInstance const & fromInstance)
{
    return std::make_unique<BroadcastAckReceiverContext>(
        manager, broadcastId, from, fromInstance);
}
