// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <sal.h>

#define BEGIN_DECLARE_CLIENT_ASYNCOPERATION( Operation ) \
namespace Management \
{ \
    namespace ClusterManager \
    { \
        class Operation##AsyncOperation : public ClientRequestAsyncOperation \
        { \
        public: \
            Operation##AsyncOperation( \
                __in ClusterManagerReplica & owner, \
                Transport::MessageUPtr && request, \
                Federation::RequestReceiverContextUPtr && requestContext, \
                Common::TimeSpan const timeout, \
                Common::AsyncCallback const & callback, \
                Common::AsyncOperationSPtr const & parent) \
                : ClientRequestAsyncOperation( \
                    owner, \
                    move(request), \
                    move(requestContext), \
                    timeout, \
                    callback, \
                    parent) \
            { \
            } \
        protected: \
            Common::AsyncOperationSPtr BeginAcceptRequest( \
                ClientRequestSPtr &&, \
                Common::TimeSpan const, \
                Common::AsyncCallback const &, \
                Common::AsyncOperationSPtr const &) override; \
            Common::ErrorCode EndAcceptRequest(Common::AsyncOperationSPtr const &) override;

#define END_DECLARE_CLIENT_ASYNCOPERATION \
        }; \
    } \
}

#define DECLARE_CLIENT_ASYNCOPERATION( Operation ) \
    BEGIN_DECLARE_CLIENT_ASYNCOPERATION( Operation ) \
    END_DECLARE_CLIENT_ASYNCOPERATION
