// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/RootedObject.h"
#include "Common/TextTraceComponent.h"
#include "Common/TimeSpan.h"
#include "Common/TraceTaskCodes.h"
#endif
#include "Transport/TransportFwd.h"
#include "api/definitions/InterfacePointers.h"
#include "TcpClientServerPointers.h"

namespace Common { template <class R> class CommonTimedJobQueue; }

namespace Communication
{
    namespace TcpServiceCommunication
    {
        class ServiceMethodCallDispatcher
            : public Common::TextTraceComponent<Common::TraceTaskCodes::FabricTransport>,
            public Common::RootedObject
        {
            DENY_COPY(ServiceMethodCallDispatcher)
        public:
            ServiceMethodCallDispatcher(
                Common::ComponentRoot const & root,
                ServiceCommunicationListener    &  queueRoot,
                std::wstring const &location,
                Api::IServiceCommunicationMessageHandlerPtr const &rootedServicePtr,
                Api::IServiceConnectionHandlerPtr const & connectionHandler,
                int maxConcurrentCalls,
                int maxQueueSize,
                Common::TimeSpan const & timeout);

            ~ServiceMethodCallDispatcher();
   
            __declspec(property(get = get_ConnectionHandler)) Api::IServiceConnectionHandlerPtr const & ConnectionHandler;
            Api::IServiceConnectionHandlerPtr const & get_ConnectionHandler() const
            {
                return connectionHandler_;
            };


            __declspec(property(get = get_ServiceInfo)) std::wstring const & ServiceInfo;
            std::wstring const & get_ServiceInfo() const
            {
                return serviceInfo_;
            };

            Common::TimeSpan const & get_Timeout() const
            {
                return timeout_;
            };


           void AddToQueue(Transport::MessageUPtr & message, Transport::ReceiverContextUPtr & context);

            void Close();

           
        private:
            
            std::unique_ptr<Common::CommonTimedJobQueue<ServiceCommunicationListener>> requestQueue_;
            Api::IServiceCommunicationMessageHandlerPtr rootedServicePtr_;
            Api::IServiceConnectionHandlerPtr connectionHandler_;


            std::wstring serviceInfo_;
            Common::TimeSpan timeout_;
            class DispatchMessageAsyncOperation;
            class ServiceMethodCallWorkItem;
        };
    }
}
