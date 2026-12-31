// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Transport/TransportFwd.h"
#include "Federation/IRouter.h"
#include "Federation/FederationConfig.h"

import std;

namespace Federation
{
    using namespace Common;

    AsyncOperationSPtr IRouter::BeginRoute(
        Transport::MessageUPtr && message,
        NodeId nodeId,
        std::uint64_t instance,
        bool useExactRouting,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return OnBeginRoute(std::move(message), nodeId, instance, L"", useExactRouting, FederationConfig::GetConfig().RoutingRetryTimeout, timeout, callback, parent);
    }

    AsyncOperationSPtr IRouter::BeginRoute(
        Transport::MessageUPtr && message,
        NodeId nodeId,
        std::uint64_t instance,
        bool useExactRouting,
        TimeSpan retryTimeout,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return OnBeginRoute(std::move(message), nodeId, instance, L"", useExactRouting, retryTimeout, timeout, callback, parent);
    }

    AsyncOperationSPtr IRouter::BeginRoute(
        Transport::MessageUPtr && message,
        NodeId nodeId,
        std::uint64_t instance,
        std::wstring const & toRing,
        bool useExactRouting,
        TimeSpan retryTimeout,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return OnBeginRoute(std::move(message), nodeId, instance, toRing, useExactRouting, retryTimeout, timeout, callback, parent);
    }

    AsyncOperationSPtr IRouter::BeginRouteRequest(
        Transport::MessageUPtr && request,
        NodeId nodeId,
        std::uint64_t instance,
        bool useExactRouting,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return OnBeginRouteRequest(std::move(request), nodeId, instance, L"", useExactRouting, FederationConfig::GetConfig().RoutingRetryTimeout, timeout, callback, parent);
    }

    AsyncOperationSPtr IRouter::BeginRouteRequest(
        Transport::MessageUPtr && request,
        NodeId nodeId,
        std::uint64_t instance,
        bool useExactRouting,
        TimeSpan retryTimeout,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return OnBeginRouteRequest(std::move(request), nodeId, instance, L"", useExactRouting, retryTimeout, timeout, callback, parent);
    }
    AsyncOperationSPtr IRouter::BeginRouteRequest(
        Transport::MessageUPtr && request,
        NodeId nodeId,
        std::uint64_t instance,
        std::wstring const & toRing,
        bool useExactRouting,
        TimeSpan retryTimeout,
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        return OnBeginRouteRequest(std::move(request), nodeId, instance, toRing, useExactRouting, retryTimeout, timeout, callback, parent);
    }

}
