// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

// *************
// For CITs only
// *************

namespace Naming
{
    class MockReplicator :
        public IFabricStateReplicator,
        public IFabricInternalStateReplicator,
        public IFabricReplicator,
        public Common::ComUnknownBase
    {
        BEGIN_COM_INTERFACE_LIST(MockReplicator)
        COM_INTERFACE_ITEM(IID_IUnknown,IFabricStateReplicator)
        COM_INTERFACE_ITEM(IID_IFabricStateReplicator,IFabricStateReplicator)
        COM_INTERFACE_ITEM(IID_IFabricInternalStateReplicator,IFabricInternalStateReplicator)
        COM_INTERFACE_ITEM(IID_IFabricReplicator,IFabricReplicator)
        END_COM_INTERFACE_LIST()

    public:
        MockReplicator() : sequenceNumber_(0) { }

        void InitializeSequenceNumber(::FABRIC_SEQUENCE_NUMBER sequenceNumber)
        {
            sequenceNumber_ = sequenceNumber;
        }

        // IFabricReplicator
        
        HRESULT STDMETHODCALLTYPE BeginOpen(
            /* [in] */ IFabricAsyncOperationCallback *,
            /* [out] */ IFabricAsyncOperationContext **)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE EndOpen(
            /* [in] */ IFabricAsyncOperationContext *,
            /* [out] */ IFabricStringResult **)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE BeginChangeRole(
            ::FABRIC_EPOCH const *,
            ::FABRIC_REPLICA_ROLE,
            /* [in] */ IFabricAsyncOperationCallback *,
            /* [out] */ IFabricAsyncOperationContext **)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE EndChangeRole(
            /* [in] */ IFabricAsyncOperationContext *)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE BeginUpdateEpoch(
            ::FABRIC_EPOCH const *,
            /* [in] */ IFabricAsyncOperationCallback *,
            /* [out] */ IFabricAsyncOperationContext **)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE EndUpdateEpoch(
            /* [in] */ IFabricAsyncOperationContext *)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE BeginClose(
            /* [in] */ IFabricAsyncOperationCallback *,
            /* [out] */ IFabricAsyncOperationContext **)
        { 
            return E_NOTIMPL; 
        }

        HRESULT STDMETHODCALLTYPE EndClose(
            /* [in] */ IFabricAsyncOperationContext *)
        { 
            return E_NOTIMPL; 
        }

        void STDMETHODCALLTYPE Abort() 
        { 
        }

        HRESULT STDMETHODCALLTYPE GetCurrentProgress(/* [out] */ ::FABRIC_SEQUENCE_NUMBER *)
        {
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetCatchUpCapability(/* [out] */ ::FABRIC_SEQUENCE_NUMBER *)
        {
            return E_NOTIMPL;
        }

        // IFabricStateReplicator
        
        HRESULT STDMETHODCALLTYPE BeginReplicate(
            /* [in] */ IFabricOperationData *,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out] */ ::FABRIC_SEQUENCE_NUMBER * sequenceNumber,
            /* [out] */ IFabricAsyncOperationContext ** context)
        {
            if (callback == NULL || sequenceNumber == NULL || context == NULL)
            {
                return E_FAIL;
            }

            *sequenceNumber = ++sequenceNumber_;
            Common::ComPointer<MockOperationContext> operationContext = Common::make_com<MockOperationContext>();
            HRESULT hr = operationContext->QueryInterface(IID_IFabricAsyncOperationContext, reinterpret_cast<void**>(context));
            ASSERT_IFNOT(SUCCEEDED(hr), "MockOperationContext does not support IFabricAsyncOperationContext: hr = {0}", hr);

            callback->Invoke(operationContext.GetRawPointer());

            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE EndReplicate(
            /* [in] */ IFabricAsyncOperationContext *,
            /* [out] */ ::FABRIC_SEQUENCE_NUMBER *)
        {
            return S_OK;
        }
        
        HRESULT STDMETHODCALLTYPE GetReplicationStream(
            /* [out] */ IFabricOperationStream **)
        {
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetCopyStream(
            /* [out] */ IFabricOperationStream **)
        {
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE UpdateReplicatorSettings(
            /* [in] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings)
        {
            (void)replicatorSettings;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE BeginReplicateBatch(
            /* [in] */ IFabricBatchOperationData * operationData,
            /* [in] */ IFabricAsyncOperationCallback * callback,
            /* [out, retval] */ IFabricAsyncOperationContext ** context)
        {
            (void)operationData;
            (void)callback;
            (void)context;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EndReplicateBatch(
            /* [in] */ IFabricAsyncOperationContext * context)
        {
            (void)context;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE ReserveSequenceNumber(
            /* [in] */ BOOLEAN alwaysReserveWhenPrimary,
            /* [out, retval] */ FABRIC_SEQUENCE_NUMBER * sequenceNumber)
        {
            (void)alwaysReserveWhenPrimary;
            (void)sequenceNumber;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetBatchReplicationStream(
            /* [out, retval] */ IFabricBatchOperationStream **batchStream)
        {
            (void)batchStream;
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE GetReplicationQueueCounters(
            /* [out] */ FABRIC_INTERNAL_REPLICATION_QUEUE_COUNTERS * counters)
        {
            counters->operationCount = 0;
            counters->queueSizeBytes = 0;
            return S_OK;
        }

    private:
        ::FABRIC_SEQUENCE_NUMBER sequenceNumber_;
    };
}
