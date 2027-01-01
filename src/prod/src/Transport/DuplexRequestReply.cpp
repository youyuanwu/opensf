// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include <opensf/once_callback.h>
#include "Transport/DatagramDeclarations.h"
#include "Transport/Message.h"
#include "Transport/ReceiverContext.h"
#include "Transport/RequestReply.h"
#include "Transport/DuplexRequestReply.h"

import std;

using namespace Common;
using namespace Transport;

DuplexRequestReply::DuplexRequestReply(ComponentRoot const & root, IDatagramTransportSPtr const & datagramTransport)
    : RequestReply(root, datagramTransport)
    , notificationHandler_(nullptr)
    , notificationHandlerLock_()
    , dispatchOnTransportThread_(false)
{
}

void DuplexRequestReply::SetNotificationHandler(NotificationHandler const & handler, bool dispatchOnTransportThread)
{
    AcquireWriteLock lock(notificationHandlerLock_);

    notificationHandler_ = handler;
    dispatchOnTransportThread_ = dispatchOnTransportThread;
}

void DuplexRequestReply::RemoveNotificationHandler()
{
    AcquireWriteLock lock(notificationHandlerLock_);

    notificationHandler_ = nullptr;
}

bool DuplexRequestReply::OnReplyMessage(Message & reply, ISendTarget::SPtr const & sendTarget)
{
    if (reply.IsUncorrelatedReply)
    {
        NotificationHandler handler;
        {
            AcquireReadLock lock(notificationHandlerLock_);

            handler = notificationHandler_;
        }

        if (handler)
        {
            auto receiverContext = std::make_unique<ReceiverContext>(
                reply.MessageId, 
                sendTarget, 
                this->GetDatagramTransport());

            if (!dispatchOnTransportThread_)
            {
                Threadpool::Post(opensf::once_callback(
                    [handler, reply = reply.Clone(), context = std::move(receiverContext)]() mutable
                    {
                        handler(*reply, context);
                    }));
            }
            else
            {
                handler(reply, receiverContext);
            }
        }

        return handler != nullptr;
    }
    else
    {
        return RequestReply::OnReplyMessage(reply, sendTarget);
    }
}
