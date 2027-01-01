// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <opensf/once_callback.h>

namespace Federation
{
    typedef std::function<void(Transport::MessageUPtr &, OneWayReceiverContextUPtr &)> OneWayMessageHandler;
    typedef std::function<void(Transport::MessageUPtr &, RequestReceiverContextUPtr &)> RequestMessageHandler;

    class MessageHandlerPair
    {
    public:
        MessageHandlerPair()
        {
        }

        MessageHandlerPair(OneWayMessageHandler const & oneWay, RequestMessageHandler const & request, bool dispatchOnTransportThread)
            : oneWay_(oneWay), request_(request), dispatchOnTransportThread_(dispatchOnTransportThread)
        {
        }

        bool HandleOneWayMessage(/* [in][out] */ Transport::MessageUPtr & message, /* [in][out] */ OneWayReceiverContextUPtr & context)
        {
            if (!oneWay_)
            {
                return false;
            }

            if (dispatchOnTransportThread_)
            {
                oneWay_(message, context);
            }
            else
            {
                Common::Threadpool::Post(opensf::once_callback(
                    [handler = oneWay_, msg = std::move(message), ctx = std::move(context)]() mutable
                    {
                        handler(msg, ctx);
                    }));
            }

            return true;
        }

        bool HandleRequestMessage(/* [in][out] */ Transport::MessageUPtr & message, /* [in][out] */ RequestReceiverContextUPtr & context)
        {
            if (!request_)
            {
                return false;
            }

            if (dispatchOnTransportThread_)
            {
                request_(message, context);
            }
            else
            {
                Common::Threadpool::Post(opensf::once_callback(
                    [handler = request_, msg = std::move(message), ctx = std::move(context)]() mutable
                    {
                        handler(msg, ctx);
                    }));
            }

            return true;
        }

    private:
        OneWayMessageHandler oneWay_;
        RequestMessageHandler request_;
        bool dispatchOnTransportThread_;
    };
}
