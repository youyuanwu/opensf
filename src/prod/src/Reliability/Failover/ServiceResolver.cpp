// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ResolverTypes.h"
#include "ResolverCacheTypes.h"
#include "Common/Atomics.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/Timer.h"
#include "LookupVersionStoreProvider.h"
#include "ServiceResolverImpl.h"

import std;
import opensf.common.tracing;
import opensf.failover.config;
import opensf.failover.requests;

using namespace Common;
using namespace Transport;

namespace Reliability
{
    class FMTransport : public ServiceResolverTransport
    {
    public:
        FMTransport(FederationWrapper & transport) : ServiceResolverTransport(transport) {}

        AsyncOperationSPtr BeginRequest(
            MessageUPtr && message,
            TimeSpan const timeout,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent)
        {
            return federation_.BeginRequestToFM(std::move(message), FailoverConfig::GetConfig().RoutingRetryTimeout, timeout, callback, parent);
        }

        ErrorCode EndRequest(AsyncOperationSPtr const & operation, MessageUPtr & reply)
        {
            return federation_.EndRequestToFM(operation, reply);
        }
    };

    class FMMTransport : public ServiceResolverTransport
    {
    public:
        FMMTransport(FederationWrapper & transport) : ServiceResolverTransport(transport) {}

        AsyncOperationSPtr BeginRequest(
            MessageUPtr && message,
            TimeSpan const timeout,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent)
        {
            return federation_.BeginRequestToFMM(std::move(message), FailoverConfig::GetConfig().RoutingRetryTimeout, timeout, callback, parent);
        }

        ErrorCode EndRequest(AsyncOperationSPtr const & operation, MessageUPtr & reply)
        {
            return federation_.EndRequestToFMM(operation, reply);
        }
    };

    ServiceResolver::ServiceResolver(/* [in] */ FederationWrapper & transport, ComponentRoot const & root)
        : traceId_(root.TraceId),
        broadcastProcessedEvent_(),
        transportToFMM_(new FMMTransport(transport)),
        transportToFM_(new FMTransport(transport)),
        resolveWithFMM_(std::make_unique<ServiceResolverImpl>(*Constants::FMMServiceResolverTag, *transportToFMM_, broadcastProcessedEvent_, root)),
        resolveWithFM_(std::make_unique<ServiceResolverImpl>(*Constants::FMServiceResolverTag, *transportToFM_, broadcastProcessedEvent_, root)),
        lookupVersionStateProvider_(std::make_shared<LookupVersionStoreProvider>(root.TraceId))
    {
        transport.Federation.Register(lookupVersionStateProvider_);
    }

    IServiceTableEntryCache & ServiceResolver::get_Cache()
    {
        return resolveWithFM_->Cache;
    }

    // Define this to let compiler generate code to call ~ServiceResolverImpl for destructing unique_ptr<ServiceResolverImpl>,
    // so that we do not have to expose the declaration of ServiceResolverImpl to anything but this file 
    ServiceResolver::~ServiceResolver()
    {
    }

    AsyncOperationSPtr ServiceResolver::BeginResolveServicePartition(
        ConsistencyUnitId const & initialNamingServiceCuid,
        FabricActivityHeader const & activityHeader,
        Common::TimeSpan const timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        std::vector<VersionedCuid> partition;
        partition.push_back(VersionedCuid(initialNamingServiceCuid));
        return BeginResolveServicePartition(partition, CacheMode::Refresh, activityHeader, timeout, callback, parent);
    }

    AsyncOperationSPtr ServiceResolver::BeginResolveServicePartition(
        std::vector<VersionedCuid> const & partitions,
        CacheMode::Enum refreshMode,
        FabricActivityHeader const & activityHeader,
        Common::TimeSpan const timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        ASSERT_IF(
            (partitions.size() == 1) && (partitions[0].Cuid == Constants::FMServiceConsistencyUnitId),
            "{0}:{1}: Should call BeginResolveFMService instead",
            traceId_,
            activityHeader);

        return this->resolveWithFM_->BeginResolveServicePartition(partitions, refreshMode, activityHeader, timeout, callback, parent);
    }

    ErrorCode ServiceResolver::EndResolveServicePartition(
        AsyncOperationSPtr const & operation,
        /* [out] */ std::vector<ServiceTableEntry> & serviceLocations,
        /* [out] */ GenerationNumber & generation)
    {
        return resolveWithFM_->EndResolveServicePartition(operation, serviceLocations, generation);
    }

    AsyncOperationSPtr ServiceResolver::BeginResolveFMService(
        std::int64_t lookupVersion,
        GenerationNumber const & generation,
        CacheMode::Enum refreshMode,
        FabricActivityHeader const & activityHeader,
        TimeSpan const timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
    {
        std::vector<VersionedCuid> partitions;
        partitions.push_back(VersionedCuid(Constants::FMServiceConsistencyUnitId, lookupVersion, generation));
        return this->resolveWithFMM_->BeginResolveServicePartition(partitions, refreshMode, activityHeader, timeout, callback, parent);
    }

    ErrorCode ServiceResolver::EndResolveFMService(
        AsyncOperationSPtr const & operation, 
        /* [out] */ ServiceTableEntry & fmServiceLocation,
        /* [out] */ GenerationNumber & generation)
    {
        std::vector<ServiceTableEntry> serviceLocations;
        auto errorCode = resolveWithFMM_->EndResolveServicePartition(operation, serviceLocations, generation);
        if (!errorCode.IsSuccess())
        {
            return errorCode;
        }

        ASSERT_IFNOT(
            (serviceLocations.size() == 1) &&
                (serviceLocations[0].ConsistencyUnitId == Constants::FMServiceConsistencyUnitId),
            "ServiceTableUpdate from FMM should contain exactly one entry of FM service");

        fmServiceLocation = serviceLocations[0];
        return errorCode;
    }

    bool ServiceResolver::TryGetCachedFMEntry(
        /* [out] */ ServiceTableEntry & entry,
        /* [out] */ GenerationNumber & generation)
    {
        return resolveWithFMM_->TryGetCachedEntry(Constants::FMServiceConsistencyUnitId, entry, generation);
    }

    bool ServiceResolver::TryGetCachedEntry(
        ConsistencyUnitId const & cuid, 
        /* [out] */ ServiceTableEntry & entry,
        /* [out] */ GenerationNumber & generation)
    {
        ASSERT_IF(cuid == Constants::FMServiceConsistencyUnitId, "should call TryGetCachedFMEntry instead");
        return resolveWithFM_->TryGetCachedEntry(cuid, entry, generation);
    }

    void ServiceResolver::ProcessServiceTableUpdateBroadcast(/* [in] */ Message & message, ComponentRootSPtr const & root)
    {
        ServiceTableUpdateMessageBody body;
        if (!message.GetBody(body))
        {
            WriteWarning(
                Constants::ServiceResolverSource,
                traceId_,
                "Received invalid message id = {0}. Error={1:x}", 
                message.MessageId, 
                message.Status);
            return;
        }

        FabricActivityHeader activityHeader;
        WriteNoise(
            Constants::ServiceResolverSource,
            traceId_,
            "{0}: Storing broadcasted updates: IsFromFMM={1}, Generation={2}, VersionRangeCollection={3}, entry number={4}",
            activityHeader,
            body.IsFromFMM,
            body.Generation,
            body.VersionRangeCollection,
            body.ServiceTableEntries.size());

        if (body.IsFromFMM)
        {
            ASSERT_IFNOT(
                (body.ServiceTableEntries.size() == 0) ||
                ((body.ServiceTableEntries.size() == 1) &&
                    (body.ServiceTableEntries[0].ConsistencyUnitId == Constants::FMServiceConsistencyUnitId)),
                    "{0}: ServiceTableUpdate from FMM should contain exactly one entry of FM service",
                    activityHeader);

            this->resolveWithFMM_->ProcessServiceTableUpdate(body, activityHeader, root);
            this->lookupVersionStateProvider_->UpdateFMMState(body.Generation, body.EndVersion);
        }
        else
        {
            this->resolveWithFM_->ProcessServiceTableUpdate(body, activityHeader, root);
            this->lookupVersionStateProvider_->UpdateFMState(body.Generation, body.EndVersion);
        }
    }

    HHandler ServiceResolver::RegisterBroadcastProcessedEvent(EventHandler handler)
    {
        return broadcastProcessedEvent_.Add(handler);
    }

    bool ServiceResolver::UnRegisterBroadcastProcessedEventEvent(HHandler hHandler)
    {
        return broadcastProcessedEvent_.Remove(hHandler);
    }

    EventT<ServiceTableEntry>::HHandler ServiceResolver::RegisterFMChangeEvent(ServiceUpdateEvent::EventHandler const & handler)
    {
        return resolveWithFMM_->RegisterFMChangeEvent(handler);
    }

    bool ServiceResolver::UnRegisterFMChangeEvent(ServiceUpdateEvent::HHandler hhandler)
    {
        return resolveWithFMM_->UnRegisterFMChangeEvent(hhandler);
    }

    void ServiceResolver::Dispose()
    {
        resolveWithFMM_->Dispose();
        resolveWithFM_->Dispose();
    }
}
