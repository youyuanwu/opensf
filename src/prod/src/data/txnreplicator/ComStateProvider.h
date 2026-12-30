// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    //
    // The loggingreplicator is a state provider to the V1 replicator
    // This com based KTL state provider converts the com API calls from the V1 replicator to KTL based async operations
    //
    // The KTL based async operations are further converted to awaitables in the implementation of the state provider
    //
    class ComStateProvider final
        : public KObject<ComStateProvider>
        , public KShared<ComStateProvider>
        , public IFabricStateProvider
        , public IFabricStateProviderSupportsCopyUntilLatestLsn
        , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TR>
    {
        K_FORCE_SHARED(ComStateProvider)

        K_BEGIN_COM_INTERFACE_LIST(ComStateProvider)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStateProvider)
            COM_INTERFACE_ITEM(IID_IFabricStateProvider, IFabricStateProvider)
            COM_INTERFACE_ITEM(IID_IFabricStateProviderSupportsCopyUntilLatestLsn, IFabricStateProviderSupportsCopyUntilLatestLsn)
        K_END_COM_INTERFACE_LIST()

    public:

        static NTSTATUS Create(
            KAllocator & allocator,
            Data::Utilities::PartitionedReplicaId const & prId,
            ComStateProvider::SPtr & object);

        void Initialize(Data::LoggingReplicator::IStateProvider & innerStateProvider);

        STDMETHOD_(HRESULT, BeginUpdateEpoch)(
            FABRIC_EPOCH const * epoch,
            FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndUpdateEpoch)(
            IFabricAsyncOperationContext * context) override;

        STDMETHOD_(HRESULT, GetLastCommittedSequenceNumber)(
            FABRIC_SEQUENCE_NUMBER * sequenceNumber) override;

        STDMETHOD_(HRESULT, BeginOnDataLoss)(
            IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override;

        STDMETHOD_(HRESULT, EndOnDataLoss)(
            IFabricAsyncOperationContext * context,
            BOOLEAN * isStateChanged) override;

        STDMETHOD_(HRESULT, GetCopyContext)(
            IFabricOperationDataStream ** copyContextStream) override;

        STDMETHOD_(HRESULT, GetCopyState)(
            FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
            IFabricOperationDataStream * copyContextStream,
            IFabricOperationDataStream ** copyStateStream) override;

    private:

        ComStateProvider(Data::Utilities::PartitionedReplicaId const & traceId);

        Data::LoggingReplicator::IStateProvider::SPtr innerStateProvider_;
    };
}
