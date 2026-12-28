// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ServiceCommunicationClient.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/TimedAsyncOperation.h"
#endif

namespace Communication
{
    namespace TcpServiceCommunication
    {
        class ServiceCommunicationClient::DisconnectAsyncOperation
            : public Common::TimedAsyncOperation
        {
            DENY_COPY(DisconnectAsyncOperation);

        public:
            DisconnectAsyncOperation(
                ServiceCommunicationClient  & client,
                Common::TimeSpan const & timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);

            virtual ~DisconnectAsyncOperation() {}

            static Common::ErrorCode End(Common::AsyncOperationSPtr const & operation);

        protected:

            void OnStart(Common::AsyncOperationSPtr const & thisSPtr);

        private:
            ServiceCommunicationClient  &  owner_;
         
        };

    }
}
