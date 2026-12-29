#pragma once

#include "IStateProvider.h"
#include <FabricAsyncContextBase.h>

namespace Data::LoggingReplicator
{
    class IStateProvider::AsyncOnDataLossContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncOnDataLossContext)

    public:
        virtual HRESULT StartOnDataLoss(
            KAsyncContextBase * const parentAsyncContext,
            KAsyncContextBase::CompletionCallback callback) = 0;
        virtual HRESULT GetResult(BOOLEAN & isStateChanged) = 0;
    };

    class IStateProvider::AsyncUpdateEpochContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncUpdateEpochContext)

    public:
        virtual HRESULT StartUpdateEpoch(
            FABRIC_EPOCH const & epoch,
            FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
            KAsyncContextBase * const parentAsyncContext,
            KAsyncContextBase::CompletionCallback callback) = 0;
    };
}
