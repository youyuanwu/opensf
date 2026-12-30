// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include "Common/AsyncOperationFwd.h"
#include "Transport/SendTargetTypes.h"

namespace Common
{
    class ActivityId;
    class ComponentRoot;
}

namespace SystemServices
{
    class SystemServiceLocation;
    class SystemServiceResolver;
    class ServiceDirectMessagingClient;
    typedef std::shared_ptr<ServiceDirectMessagingClient> ServiceDirectMessagingClientSPtr;

    class ServiceDirectMessagingClient
    {
    public:
        static ServiceDirectMessagingClientSPtr Create(
            /* [in] */ Transport::IDatagramTransport &,
            /* [in] */ SystemServiceResolver &,
            Common::ComponentRoot const &);

        Common::AsyncOperationSPtr BeginResolve(
            std::wstring const & serviceName,
            Common::ActivityId const &,
            Common::TimeSpan const,
            Common::AsyncCallback const &,
            Common::AsyncOperationSPtr const &);

        Common::ErrorCode EndResolve(
            Common::AsyncOperationSPtr const &, 
            /* [out] */ SystemServiceLocation & primaryLocation,
            /* [out] */ Transport::ISendTarget::SPtr & primaryTarget);

    private:
        ServiceDirectMessagingClient(
            /* [in] */ Transport::IDatagramTransport &,
            /* [in] */ SystemServiceResolver &,
            Common::ComponentRoot const &);

        class Impl;
        std::unique_ptr<ServiceDirectMessagingClient::Impl> implUPtr_;
    };
}
