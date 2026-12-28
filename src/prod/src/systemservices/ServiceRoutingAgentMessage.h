// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <memory>

namespace SystemServices
{
    class ServiceRoutingAgentMessage
    {
    public:
        // There is one common IPC failure reply for the IPC client
        // to recognize failures in a generic way
        //
        static Common::GlobalWString IpcFailureAction;

        // For services using the Routing Agent
        //
        static Common::GlobalWString ServiceRouteRequestAction;

        // For services registered directly with federation
        //
        static Common::GlobalWString ForwardMessageAction;

        // For services registered directly with federation
        //
        static Common::GlobalWString ForwardToFileStoreMessageAction;

        // For services registered with Routing Agent
        //
        static Common::GlobalWString ForwardToTvsMessageAction;

        static Transport::MessageUPtr CreateIpcFailureMessage(IpcFailureBody const & body, Common::ActivityId const & activityId)
        { 
            return CreateMessage(IpcFailureAction, body, activityId);
        }

        static void WrapForIpc(Transport::Message &);

        static void WrapForIpc(Transport::Message &, Transport::Actor::Enum const, std::wstring const & action);

        static Common::ErrorCode UnwrapFromIpc(Transport::Message &);
        
        static void WrapForRoutingAgent(Transport::Message &, ServiceModel::ServiceTypeIdentifier const & typeId);

        static void WrapForRoutingAgent(Client::ClientServerRequestMessage &, ServiceModel::ServiceTypeIdentifier const & typeId);

        static Common::ErrorCode RewrapForRoutingAgentProxy(Transport::Message &, ServiceRoutingAgentHeader const &);

        static void WrapForForwarding(Transport::Message &);

        static void WrapForForwardingToFileStoreService(Transport::Message &);

        static void WrapForForwardingToTokenValidationService(Transport::Message &);

        static void WrapForForwarding(Client::ClientServerRequestMessage &);

        static void WrapForForwardingToFileStoreService(Client::ClientServerRequestMessage &);

        static void WrapForForwardingToTokenValidationService(Client::ClientServerRequestMessage &);

        static Common::ErrorCode ValidateIpcReply(Transport::Message & );

        // Sets ServiceRoutingAgentHeader and ForwardMessageHeader, to prepare to route a message to a
        // service via the ServiceRoutingAgent by way of ForwardToServiceOperation.
        static void SetForwardingHeaders(
            Transport::Message &,
            Transport::Actor::Enum const,
            std::wstring const &,
            ServiceModel::ServiceTypeIdentifier const &);

    private:

        template <class TBody>
        static Transport::MessageUPtr CreateMessage(std::wstring const & action, TBody const & body, Common::ActivityId const & activityId)
        {
            Transport::MessageUPtr message(std::make_unique<Transport::Message>(body));

            SetRoutingAgentHeaders(*message, action);

            if(activityId.Guid != Common::Guid::Empty())
            {
                message->Headers.Add(Transport::FabricActivityHeader(activityId));
            }

            return message;
        }

        static Transport::MessageUPtr CreateMessage(std::wstring const & action);

        static void SetRoutingAgentHeaders(Transport::Message &, std::wstring const &);
        static void SetRoutingAgentHeaders(Client::ClientServerRequestMessage &, std::wstring const &);
    };
}
