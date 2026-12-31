// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/definitions/InterfacePointers.h"
#include "Common/ActivityId.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/reliability/failover/FaultType.h"
#include "ServiceModel/naming/partitionkey.h"
#include "api/wrappers/ComInternalClientResultTypes.h"

namespace Naming
{
    class PartitionedServiceDescriptor;
    class ResolvedServicePartition;
    using ResolvedServicePartitionSPtr = std::shared_ptr<ResolvedServicePartition>;
    class ResolvedServicePartitionMetadata;
    class ServiceResolutionRequestData;
    class ServiceUpdateDescription;
}
namespace Reliability
{
    class ServiceNotificationFilter;
    using ServiceNotificationFilterSPtr = std::shared_ptr<ServiceNotificationFilter>;
}

namespace ServiceModel
{
    class DeleteServiceDescription;
    class PartitionedServiceDescWrapper;
    class ServiceFromTemplateDescription;
    class ServicePackageVersion;
}

#include "api/definitions/IServiceManagementClient.h"
#include "api/wrappers/Constants.h"
#include "api/wrappers/ComResolvedServicePartitionResult.h"
#include "api/wrappers/LocationChangeCallbackAdapter.h"

import std;

using namespace Common;
using namespace Api;

LocationChangeCallbackAdapter::LocationChangeCallbackAdapter(
    ComFabricClient &owner,
    NamingUri &&name,
    Naming::PartitionKey &&partitionKey,
    ComPointer<IFabricServicePartitionResolutionChangeHandler> &&comCallback)
    : handle_(-1)
    , lock_()
    , name_(std::move(name))
    , key_(partitionKey)
    , comSourceWPtr_(ReferencePointer<ITentativeFabricServiceClient>(&owner))
    , isCancelled_(false)
    , comCallback_(std::move(comCallback))
    , owner_(owner)
{
}

ErrorCode LocationChangeCallbackAdapter::Register(LONGLONG *handle)
{
    auto thisSPtr = this->shared_from_this();

    auto error = owner_.ServiceMgmtClient->RegisterServicePartitionResolutionChangeHandler(
        name_,
        key_,
        [thisSPtr](LONGLONG handlerId, IResolvedServicePartitionResultPtr const& result, Common::ErrorCode error)
        {
            thisSPtr->OnServiceLocationChanged(handlerId, result, error);
        },
        &handle_);

    *handle = handle_;
    return error;
}

ErrorCode LocationChangeCallbackAdapter::Unregister()
{
    return owner_.ServiceMgmtClient->UnRegisterServicePartitionResolutionChangeHandler(handle_);
}

void LocationChangeCallbackAdapter::Cancel()
{
    {
        AcquireWriteLock lock(lock_);
        isCancelled_ = true;
    }
    Unregister();
}

void LocationChangeCallbackAdapter::OnServiceLocationChanged(LONGLONG id, IResolvedServicePartitionResultPtr result, Common::ErrorCode error)
{
    //
    // owner_ member cannot be accessed here directly, since this method is called when the location
    // change event gets fired. We need to ensure that the owner is not getting destructed concurrently
    // before issueing the callback to the user.
    //

    ComPointer<IFabricServiceManagementClient> comSource;
    {
        AcquireWriteLock lock(lock_);
        if (isCancelled_ || comSourceWPtr_->TryAddRef() == 0)
        {
            return;
        }
        comSource.SetNoAddRef(comSourceWPtr_.GetRawPointer());
    }

    if (error.IsSuccess())
    {
        auto comResult = make_com<ComResolvedServicePartitionResult, IFabricResolvedServicePartitionResult>(result);
        comCallback_->OnChange(
            comSourceWPtr_.GetRawPointer(),
            id,
            comResult.GetRawPointer(),
            error.ToHResult());
    }
    else
    {
        comCallback_->OnChange(
            comSourceWPtr_.GetRawPointer(),
            id,
            NULL,
            error.ToHResult());
    }
}

HRESULT ComFabricClient::RegisterServicePartitionResolutionChangeHandler(
    /* [in] */ FABRIC_URI name,
    /* [in] */ FABRIC_PARTITION_KEY_TYPE keyType,
    /* [in] */ const void *partitionKey,
    /* [in] */ IFabricServicePartitionResolutionChangeHandler *callback,
    /* [retval][out] */ LONGLONG *callbackHandle)
{
    if ((name == NULL) || (callback == NULL))
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    NamingUri uri;
    HRESULT hr = NamingUri::TryParse(name, Constants::FabricClientTrace, uri);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    Naming::PartitionKey key;
    auto error = key.FromPublicApi(keyType, partitionKey);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(error));
    }

    ComPointer<IFabricServicePartitionResolutionChangeHandler> comCallback;
    comCallback.SetAndAddRef(callback);

    LocationChangeCallbackAdapterSPtr callbackAdapter = std::make_shared<LocationChangeCallbackAdapter>(
        *this,
        std::move(uri),
        std::move(key),
        std::move(comCallback));

    error = callbackAdapter->Register(callbackHandle);
    if (error.IsSuccess())
    {
        AcquireWriteLock lock(serviceLocationChangeTrackerLock_);
        serviceLocationChangeHandlers_.insert(std::make_pair(*callbackHandle, callbackAdapter));
    }

    return ComUtility::OnPublicApiReturn(std::move(error));
}

HRESULT ComFabricClient::UnregisterServicePartitionResolutionChangeHandler(
    /* [in] */ LONGLONG callbackHandle)
{
    LocationChangeCallbackAdapterSPtr adapter;
    ErrorCode error = ErrorCodeValue::NotFound;
    {
        AcquireWriteLock lock(serviceLocationChangeTrackerLock_);
        if (serviceLocationChangeHandlers_.find(callbackHandle) != serviceLocationChangeHandlers_.end())
        {
            adapter = std::move(serviceLocationChangeHandlers_[callbackHandle]);
            serviceLocationChangeHandlers_.erase(callbackHandle);
        }
    }

    if (adapter)
    {
        error = adapter->Unregister();
    }

    return ComUtility::OnPublicApiReturn(std::move(error));
}
