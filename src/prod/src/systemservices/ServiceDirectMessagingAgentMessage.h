// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/GlobalFwd.h"
#include "Transport/TransportFwd.h"

namespace Client
{
    class ClientServerReplyMessage;
    class ClientServerRequestMessage;
}

namespace Common
{
    class ActivityId;
    class ErrorCode;
}

namespace SystemServices
{
    class SystemServiceLocation;

    class ServiceDirectMessagingAgentMessage
    {
    public:
        static Common::GlobalWString DirectMessagingFailureAction;
        static Common::GlobalWString DirectMessagingAction;

        static Transport::MessageUPtr CreateFailureMessage(Common::ErrorCode const & error, Common::ActivityId const & activityId);

        static void WrapServiceRequest(/* [in][out] */ Transport::Message &, SystemServiceLocation const &);
        static void WrapServiceRequest(/* [in][out] */ Client::ClientServerRequestMessage &, SystemServiceLocation const &);

        static Common::ErrorCode UnwrapFromTransport(/* [in][out] */ Transport::Message &);

        static Common::ErrorCode UnwrapServiceReply(/* [in][out] */ Transport::Message &);
        static Common::ErrorCode UnwrapServiceReply(/* [in][out] */ Client::ClientServerReplyMessage &);
    };
}
