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

        static void WrapServiceRequest(Transport::Message &, SystemServiceLocation const &);
        static void WrapServiceRequest(Client::ClientServerRequestMessage &, SystemServiceLocation const &);

        static Common::ErrorCode UnwrapFromTransport(Transport::Message &);

        static Common::ErrorCode UnwrapServiceReply(Transport::Message &);
        static Common::ErrorCode UnwrapServiceReply(Client::ClientServerReplyMessage &);
    };
}
