// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ServiceGroup.AsyncOperations.h"

namespace ServiceGroup
{
    class COperationDataStream : 
        public IFabricOperationDataStream,
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
            DENY_COPY(COperationDataStream)
        
        public:
            //
            // Constructor/Destructor.
            //
            COperationDataStream(const Common::Guid& partitionId);
            virtual ~COperationDataStream(void);
            
            BEGIN_COM_INTERFACE_LIST(COperationDataStream)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationDataStream)
                COM_INTERFACE_ITEM(IID_IFabricOperationDataStream, IFabricOperationDataStream)
            END_COM_INTERFACE_LIST()
            
            //
            // IFabricOperationDataStream methods.
            //
            STDMETHOD(BeginGetNext)(/* [in] */ IFabricAsyncOperationCallback* callback, /* [out] */ IFabricAsyncOperationContext ** context);
            STDMETHOD(EndGetNext)(/* [in] */ IFabricAsyncOperationContext* context, /* [out] */ IFabricOperationData** operationData);
            //
            // Initialization.
            //
            HRESULT FinalConstruct(void);
            //
            // Additional methods.
            //
            HRESULT EnqueueOperationData(/* [in] */ HRESULT errorCode, /* [in][optional] */ IFabricOperationData* operationData);
            HRESULT ForceDrain(/* [in] */ HRESULT errorCode);
            static void CompleteWaiter(
                /* [in] */ HRESULT errorCode,
                /* [in] */ CGetOperationDataAsyncOperationContext* contextCompleted,
                /* [in] */ IFabricOperationData* operationCompleted
                );
            static void CompleteWaiterOnThreadPool(
                /* [in] */ HRESULT errorCode,
                /* [in] */ CGetOperationDataAsyncOperationContext* contextCompleted,
                /* [in] */ IFabricOperationData* operationCompleted
                );

        private:
            //
            // The service partition id..
            //
            Common::Guid partitionId_;
            //
            // Concurrency control for the operationData queue.
            //
            Common::RwLock operationDataLock_;
            //
            // Operation Data queue.
            //
            std::list<IFabricOperationData*> operationDataQueue_;
            //
            // Operation Data waiters.
            //
            std::list<CGetOperationDataAsyncOperationContext*> operationDataWaiters_;
            //
            // The last operationData has been seen.
            //
            BOOLEAN lastOperationDataSeen_;
            //
            // The last operationData has been dispatched.
            //
            BOOLEAN lastOperationDataDispatched_;
            //
            // Event set when the last operationData is dispatched.
            //
            Common::ManualResetEvent waitLastOperationDataDispatched_;
            //
            // Failure occured.
            //
            HRESULT errorCode_;
    };
}

