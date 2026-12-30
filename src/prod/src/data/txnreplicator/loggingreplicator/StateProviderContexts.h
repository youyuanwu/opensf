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
            /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback callback) = 0;
        virtual HRESULT GetResult(/* [out] */ BOOLEAN & isStateChanged) = 0;
    };

    class IStateProvider::AsyncUpdateEpochContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncUpdateEpochContext)

    public:
        virtual HRESULT StartUpdateEpoch(
            /* [in] */ FABRIC_EPOCH const & epoch,
            /* [in] */ FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
            /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback callback) = 0;
    };
}
