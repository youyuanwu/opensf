// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MockFabricClientImpl.h"
#include "Common/TimedAsyncOperation.h"

import std;

using namespace std;
using namespace ClientTest;
using namespace Common;
using namespace Api;
using namespace Naming;
using namespace ServiceModel;

//
// NOTE: Currently the methods of MockFabricClient just timeout after the time given in the api.
//

MockFabricClientImpl::MockFabricClientImpl(Common::FabricNodeConfigSPtr const& config)
    : config_(config)
{
}

#pragma region IServiceManagementClient Methods

//
// IServiceManagementClient methods
//

AsyncOperationSPtr MockFabricClientImpl::BeginCreateService(
    PartitionedServiceDescWrapper const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndCreateService(AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginInternalCreateService(
    PartitionedServiceDescriptor const &,
    ServicePackageVersion const &,
    std::uint64_t ,
    TimeSpan const timeout,
    AsyncCallback const &callback,
    AsyncOperationSPtr const &parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);}

ErrorCode MockFabricClientImpl::EndInternalCreateService(Common::AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginCreateServiceFromTemplate(
    ServiceFromTemplateDescription const &,
    TimeSpan timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndCreateServiceFromTemplate(
    AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginUpdateService(
    NamingUri const &,
    ServiceUpdateDescription const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndUpdateService(AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginDeleteService(
    DeleteServiceDescription const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndDeleteService(AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginGetServiceDescription(
    NamingUri const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndGetServiceDescription(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ Naming::PartitionedServiceDescriptor & )
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginGetCachedServiceDescription(
    NamingUri const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndGetCachedServiceDescription(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ Naming::PartitionedServiceDescriptor &)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginInternalGetServiceDescription(
    NamingUri const &,
    ActivityId const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndInternalGetServiceDescription(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ Naming::PartitionedServiceDescriptor & )
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginResolveServicePartition(
    NamingUri const & ,
    ServiceResolutionRequestData const & ,
    Api::IResolvedServicePartitionResultPtr & ,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

AsyncOperationSPtr MockFabricClientImpl::BeginResolveServicePartition(
    NamingUri const &,
    PartitionKey const &,
    ResolvedServicePartitionMetadataSPtr const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndResolveServicePartition(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ Api::IResolvedServicePartitionResultPtr &)
{
    return TimedAsyncOperation::End(operation);
}

ErrorCode MockFabricClientImpl::EndResolveServicePartition(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ ResolvedServicePartitionSPtr &)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginResolveSystemServicePartition(
    NamingUri const &,
    PartitionKey const &,
    Guid const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndResolveSystemServicePartition(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ ResolvedServicePartitionSPtr &)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginPrefixResolveServicePartition(
    NamingUri const & ,
    ServiceResolutionRequestData const & ,
    Api::IResolvedServicePartitionResultPtr & ,
    bool,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndPrefixResolveServicePartition(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ ResolvedServicePartitionSPtr &)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginPrefixResolveServicePartitionInternal(
    NamingUri const &,
    ServiceResolutionRequestData const &,
    Api::IResolvedServicePartitionResultPtr &,
    bool,
    Guid const &,
    bool,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndPrefixResolveServicePartitionInternal(
    AsyncOperationSPtr const & operation,
    bool,
    /* [in][out] */ ResolvedServicePartitionSPtr &)
{
    return TimedAsyncOperation::End(operation);
}

ErrorCode MockFabricClientImpl::RegisterServicePartitionResolutionChangeHandler(
    NamingUri const&,
    PartitionKey const& ,
    Api::ServicePartitionResolutionChangeCallback const &,
    /* [in][out] */ std::int64_t * )
{
    return ErrorCodeValue::NotImplemented;
}

ErrorCode MockFabricClientImpl::UnRegisterServicePartitionResolutionChangeHandler(
    std::int64_t )
{
    return ErrorCodeValue::NotImplemented;
}

AsyncOperationSPtr MockFabricClientImpl::BeginGetServiceManifest(
    wstring const &,
    wstring const &,
    wstring const &,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const &parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndGetServiceManifest(
    AsyncOperationSPtr const &operation,
    /* [in][out] */ wstring &)
{
    return TimedAsyncOperation::End(operation);
}

Common::AsyncOperationSPtr MockFabricClientImpl::BeginReportFault(
    std::wstring const & ,
    Common::Guid const & ,
    std::int64_t ,
    Reliability::FaultType::Enum ,
    bool,
    Common::TimeSpan const timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

Common::ErrorCode MockFabricClientImpl::EndReportFault(
    Common::AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

Common::AsyncOperationSPtr MockFabricClientImpl::BeginRegisterServiceNotificationFilter(
    Reliability::ServiceNotificationFilterSPtr const &,
    Common::TimeSpan const timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

Common::ErrorCode MockFabricClientImpl::EndRegisterServiceNotificationFilter(
    Common::AsyncOperationSPtr const & operation,
    /* [out] */ std::uint64_t &)
{
    return TimedAsyncOperation::End(operation);
}

Common::AsyncOperationSPtr MockFabricClientImpl::BeginUnregisterServiceNotificationFilter(
    std::uint64_t,
    Common::TimeSpan const timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

Common::ErrorCode MockFabricClientImpl::EndUnregisterServiceNotificationFilter(
    Common::AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

AsyncOperationSPtr MockFabricClientImpl::BeginInternalDeleteService(
    DeleteServiceDescription const &,
    ActivityId const&,
    Common::TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

ErrorCode MockFabricClientImpl::EndInternalDeleteService(
    AsyncOperationSPtr const & operation,
    /* [in][out] */ bool & )
{
    return TimedAsyncOperation::End(operation);
}

Common::AsyncOperationSPtr MockFabricClientImpl::BeginMovePrimary(
    std::wstring const &,
    Common::Guid const &,
    bool,
    Common::TimeSpan const timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const &parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

Common::ErrorCode MockFabricClientImpl::EndMovePrimary(
    Common::AsyncOperationSPtr const & operation)
{
    return TimedAsyncOperation::End(operation);
}

Common::AsyncOperationSPtr MockFabricClientImpl::BeginMoveSecondary(
    std::wstring const &,
    std::wstring const &,
    Common::Guid const &,
    bool,
    Common::TimeSpan const timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const &parent)
{
    return AsyncOperation::CreateAndStart<TimedAsyncOperation>(timeout, callback, parent);
}

Common::ErrorCode MockFabricClientImpl::EndMoveSecondary(
    Common::AsyncOperationSPtr const & operation){
    return TimedAsyncOperation::End(operation);
}

#pragma endregion
