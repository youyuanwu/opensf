// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/ComponentRoot.h"
#include "Common/FabricComponentState.h"
#include "Common/FabricComponent.h"
#include "Common/Threadpool.h"
#include "Common/Utility.h"
#endif
#include "Common/MoveUPtr.h"
#include "Common/TracePointer.h"
#include "Transport/Message.h"
#include "Transport/Constants.h"
#include "Transport/RequestReply.h"
#include "Transport/ReceiverContext.h"
#include "Transport/DemuxerT.h"

namespace Transport
{
    class Demuxer : public DemuxerT<Actor::Enum, ReceiverContext>
    {
        DENY_COPY(Demuxer);
    public:
        Demuxer(Common::ComponentRoot const & root, IDatagramTransportSPtr const & datagramTransport);

    protected:
        virtual ReceiverContextUPtr CreateReceiverContext(Message & message, ISendTarget::SPtr const & replyTargetSPtr);

        virtual Actor::Enum GetActor(Message & message);
    };

    typedef std::shared_ptr<Transport::Demuxer> DemuxerSPtr;
    typedef Demuxer::MessageHandler DemuxerMessageHandler;
}
