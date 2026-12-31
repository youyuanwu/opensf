// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ResourceOperationTypes.h"
#include "ResourceManagerService.h"
#include "Store/StoreConfig.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Store;
using namespace Naming;
using namespace Transport;
using namespace ClientServerTransport;
using namespace Management::ResourceManager;

StringLiteral const TraceComponent("ResourceManagerService");

template<typename TReceiverContext, typename TAsyncOperation>
RequestHandler<TReceiverContext> CreateHandler()
{
    return RequestHandler<TReceiverContext>(&ResourceManagerAsyncOperation<TReceiverContext>::CreateAndStart<TAsyncOperation>);
}

template<typename TReceiverContext>
void AddHandler(
    std::unordered_map<std::wstring, RequestHandler<TReceiverContext>> & map,
    std::wstring const & action,
    RequestHandler<TReceiverContext> const & handler)
{
    map.insert(std::make_pair(action, handler));
}

template<typename TReceiverContext>
std::shared_ptr<ResourceManagerService<TReceiverContext>> ResourceManagerService<TReceiverContext>::Create(
    Store::PartitionedReplicaId const & partitionedReplicaId,
    IReplicatedStore * replicatedStore,
    std::wstring const & resourceTypeName,
    QueryMetadataFunction const & queryResourceMetadataFunction,
    TimeSpan const & maxRetryDelay)
{
    return std::make_shared<ResourceManagerService<TReceiverContext>>(
        partitionedReplicaId,
        replicatedStore,
        resourceTypeName,
        queryResourceMetadataFunction,
        maxRetryDelay);
}

template<typename TReceiverContext>
ResourceManagerService<TReceiverContext>::ResourceManagerService(
    Store::PartitionedReplicaId const & partitionedReplicaId,
    IReplicatedStore * replicatedStore,
    std::wstring const & resourceTypeName,
    QueryMetadataFunction const & queryResourceMetadataFunction,
    TimeSpan const & maxRetryDelay)
    : ComponentRoot(StoreConfig::GetConfig().EnableReferenceTracking)
    , PartitionedReplicaTraceComponent(partitionedReplicaId)
    , context_(
        *this,
        partitionedReplicaId,
        replicatedStore,
        resourceTypeName,
        Constants::RequestTrackerSubComponent,
        queryResourceMetadataFunction,
        maxRetryDelay)
    , requestHandlerMap_()
{
    this->InitializeRequestHandlers();
}

template<typename TReceiverContext>
void ResourceManagerService<TReceiverContext>::InitializeRequestHandlers()
{
    std::unordered_map<std::wstring, RequestHandler<TReceiverContext>> handlerMap;

    AddHandler<TReceiverContext>(handlerMap, ResourceManagerMessage::ClaimResourceAction, CreateHandler<TReceiverContext, ClaimResourceAsyncOperation<TReceiverContext>>());
    AddHandler<TReceiverContext>(handlerMap, ResourceManagerMessage::ReleaseResourceAction, CreateHandler<TReceiverContext, ReleaseResourceAsyncOperation<TReceiverContext>>());

    this->requestHandlerMap_.swap(handlerMap);
}

template<typename TReceiverContext>
AsyncOperationSPtr ResourceManagerService<TReceiverContext>::Handle(
    /* [in] */ MessageUPtr request,
    /* [in] */ std::unique_ptr<TReceiverContext> requestContext,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    auto handlerRecord = this->requestHandlerMap_.find(request->Action);

    if (handlerRecord == this->requestHandlerMap_.end())
    {
        return CompletedResourceManagerAsyncOperation<TReceiverContext>::CreateAndStart(
            this->context_,
            ErrorCode(
                ErrorCodeValue::InvalidMessage,
                wformatString("Action {0} is not supported by ResourceManager. MessageId: {1}",
                    request->Action,
                    request->MessageId)),
            callback,
            parent);
    }

    return (handlerRecord->second)(
        this->context_,
        std::move(request),
        std::move(requestContext),
        timeout,
        callback,
        parent);
}

template<typename TReceiverContext>
void ResourceManagerService<TReceiverContext>::GetSupportedActions(std::vector<std::wstring> & actions)
{
    std::transform(
        this->requestHandlerMap_.begin(),
        this->requestHandlerMap_.end(),
        std::back_inserter(actions),
        [](std::pair<std::wstring, RequestHandler<TReceiverContext>> const & pair)->std::wstring
        {
            return std::wstring(pair.first);
        });
}

template<typename TReceiverContext>
AsyncOperationSPtr ResourceManagerService<TReceiverContext>::RegisterResource(
    /* [in] */ std::wstring const & resourceName,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent,
    ActivityId const & activityId)
{
    return this->context_.ResourceManager.RegisterResource(resourceName, timeout, callback, parent, activityId);
}

template<typename TReceiverContext>
AsyncOperationSPtr ResourceManagerService<TReceiverContext>::RegisterResources(
    /* [in] */ std::vector<std::wstring> const & resourceNames,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent,
    ActivityId const & activityId)
{
    return this->context_.ResourceManager.RegisterResources(resourceNames, timeout, callback, parent, activityId);
}


template<typename TReceiverContext>
AsyncOperationSPtr ResourceManagerService<TReceiverContext>::UnregisterResource(
    /* [in] */ std::wstring const & resourceName,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent,
    ActivityId const & activityId)
{
    return this->context_.ResourceManager.UnregisterResource(resourceName, timeout, callback, parent, activityId);
}

template<typename TReceiverContext>
AsyncOperationSPtr ResourceManagerService<TReceiverContext>::UnregisterResources(
    /* [in] */ std::vector<std::wstring> const & resourceNames,
    TimeSpan const & timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent,
    ActivityId const & activityId)
{
    return this->context_.ResourceManager.UnregisterResources(resourceNames, timeout, callback, parent, activityId);
}

template class Management::ResourceManager::ResourceManagerService<Transport::IpcReceiverContext>;
template class Management::ResourceManager::ResourceManagerService<Federation::RequestReceiverContext>;
