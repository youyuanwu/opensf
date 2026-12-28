// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Federation/ComponentImports.h"
#include "Federation/MulticastTypes.h"

module opensf.federation.receivers;

import std;

namespace Federation
{
    class MulticastAckReceiverContext : public OneWayReceiverContext
    {
    public:
        MulticastAckReceiverContext(
            MulticastManager & manager,
            Transport::MessageId const & multicastId,
            PartnerNodeSPtr const & from,
            NodeInstance const & fromInstance);

        ~MulticastAckReceiverContext();

        virtual void Accept();

        virtual void Reject(Common::ErrorCode const & error);

        virtual void Ignore();

    private:
        MulticastManager & manager_;
        Transport::MessageId multicastId_;
    };
}

using namespace Transport;
using namespace Common;
using namespace Federation;

MulticastAckReceiverContext::MulticastAckReceiverContext(
    MulticastManager & manager,
    MessageId const & multicastId,
    PartnerNodeSPtr const & from,
    NodeInstance const & fromInstance)
    :   OneWayReceiverContext(from, fromInstance, multicastId),
        manager_(manager),
        multicastId_(multicastId)
{
}

MulticastAckReceiverContext::~MulticastAckReceiverContext()
{
}

void MulticastAckReceiverContext::Accept()
{
    manager_.ProcessMulticastLocalAck(multicastId_, ErrorCode::Success());
}

void MulticastAckReceiverContext::Reject(ErrorCode const & error)
{
    manager_.ProcessMulticastLocalAck(multicastId_, error);
}

void MulticastAckReceiverContext::Ignore()
{
    Reject(ErrorCodeValue::NotReady);
}

OneWayReceiverContextUPtr Federation::CreateMulticastAckReceiverContext(
    MulticastManager & manager,
    Transport::MessageId const & multicastId,
    PartnerNodeSPtr const & from,
    NodeInstance const & fromInstance)
{
    return std::make_unique<MulticastAckReceiverContext>(
        manager, multicastId, from, fromInstance);
}
