// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include "api/definitions/IServiceCommunicationListenerFactory.h"
#include "TcpClientServerPointers.h"

namespace Communication
{
    namespace TcpServiceCommunication
    {
        class ServiceCommunicationListenerFactory
            : public Api::IServiceCommunicationListenerFactory,
              public Common::TextTraceComponent<Common::TraceTaskCodes::FabricTransport>,
              public Common::ComponentRoot
        {

        public:
            static Api::IServiceCommunicationListenerFactory& GetServiceCommunicationListenerFactory();

            virtual Common::ErrorCode CreateServiceCommunicationListener(
                Communication::TcpServiceCommunication::ServiceCommunicationTransportSettingsUPtr && setting,
                std::wstring const& address,
                std::wstring const& path,
                Api::IServiceCommunicationMessageHandlerPtr const & clientRequestHandler,
                Api::IServiceConnectionHandlerPtr const & clientConnectionHandler,
                /* [out] */ Api::IServiceCommunicationListenerPtr & listener);

            ServiceCommunicationListenerFactory();
        private:
            Common::ErrorCode CreateServiceCommunicationTransportCallerHoldsLock(
                ServiceCommunicationTransportSettingsUPtr && setting,
                std::wstring const& address,
                /* [out] */ Api::IServiceCommunicationTransportSPtr &transport);

            Common::ErrorCode CreateServiceCommunicationListenerInternal(
                std::wstring const& path,
                Api::IServiceCommunicationMessageHandlerPtr const& clientRequestHandler,
                Api::IServiceConnectionHandlerPtr const& clientConnectionHandler,
                Api::IServiceCommunicationTransportSPtr const& transport,
                /* [out] */ Api::IServiceCommunicationListenerPtr & listener);

            std::map<std::wstring, Api::IServiceCommunicationTransportWPtr> knownTransports_;
            Common::RwLock knownTransportsMapLock_;
        };
    }
}

