// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <list>
#include <map>
#include <string>
#include "Common/Guid.h"
#include "Common/StringLiteral.h"
#include "Common/TextTraceWriter.h"
#include "Common/TraceTaskCodes.h"
#include "Common/WaitHandle.h"
#include "ServiceGroup.Public.h"

namespace ServiceGroup
{
    //
    // Base class for COM-based async operations.
    //
    class COperationContext : 
        public IFabricAsyncOperationContext, 
        public IFabricAsyncOperationCallback,
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupCommon>
    {
        DENY_COPY(COperationContext)
    
    public:
        //
        // Constructor/Destructor.
        //
        COperationContext(void);
        virtual ~COperationContext(void);
    
        BEGIN_COM_INTERFACE_LIST(COperationContext)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricAsyncOperationContext)
            COM_INTERFACE_ITEM(IID_IFabricAsyncOperationContext, IFabricAsyncOperationContext)
            COM_INTERFACE_ITEM(IID_IFabricAsyncOperationCallback, IFabricAsyncOperationCallback)
        END_COM_INTERFACE_LIST()
        //
        // IFabricAsyncOperationContext methods.
        //
        BOOLEAN STDMETHODCALLTYPE IsCompleted(void);
        BOOLEAN STDMETHODCALLTYPE CompletedSynchronously(void);
        STDMETHOD(get_Callback)(IFabricAsyncOperationCallback** state);
        STDMETHOD(Cancel)(void);
        //
        // IFabricAsyncOperationCallback methods.
        //
        void STDMETHODCALLTYPE Invoke(IFabricAsyncOperationContext* context);
        //
        // Extra routines.
        //
        STDMETHOD(set_IsCompleted)(void);
        STDMETHOD(set_CompletedSynchronously)(BOOLEAN completedSynchronously);
        STDMETHOD(set_Callback)(IFabricAsyncOperationCallback* state);
        STDMETHOD(Wait)(DWORD dwMilliseconds);
        //
        // Initialize/Cleanup of the operation context.
        //
        STDMETHOD(FinalConstruct)(void);
        STDMETHOD(FinalDestruct)(void);
    
    protected:
        Common::ManualResetEvent wait_;
        BOOLEAN completedSynchronously_;
        IFabricAsyncOperationCallback* state_;
        HRESULT errorCode_;
    };
    
    class CGetOperationAsyncOperationContext : public COperationContext
    {
        DENY_COPY(CGetOperationAsyncOperationContext)
    
    public:
        //
        // Constructor/Destructor.
        //
        CGetOperationAsyncOperationContext(void);
        virtual ~CGetOperationAsyncOperationContext(void);
        //
        // Overrides.
        //
        STDMETHOD(set_Callback)(IFabricAsyncOperationCallback* state);
        STDMETHOD(get_Callback)(IFabricAsyncOperationCallback** state);
        //
        // Additional methods.
        //
        STDMETHOD(set_Operation)(HRESULT errorCode, IFabricOperation* operation);
        STDMETHOD(get_Operation)(IFabricOperation** operation);
        //
        // Cleanup of the operation context.
        //
        STDMETHOD(FinalDestruct)(void);

    protected:
        IFabricOperation* operation_;
    };
    
    class CGetOperationDataAsyncOperationContext : public COperationContext
    {
        DENY_COPY(CGetOperationDataAsyncOperationContext)
    
    public:
        //
        // Constructor/Destructor.
        //
        CGetOperationDataAsyncOperationContext(void);
        virtual ~CGetOperationDataAsyncOperationContext(void);
        //
        // Overrides.
        //
        STDMETHOD(set_Callback)(IFabricAsyncOperationCallback* state);
        STDMETHOD(get_Callback)(IFabricAsyncOperationCallback** state);
        //
        // Additional methods.
        //
        STDMETHOD(set_OperationData)(HRESULT errorCode, IFabricOperationData* operationData);
        STDMETHOD(get_OperationData)(IFabricOperationData** operationData);
        //
        // Cleanup of the operation context.
        //
        STDMETHOD(FinalDestruct)(void);

    protected:
        IFabricOperationData* operationData_;
    };
    
    class CBaseAsyncOperation : public COperationContext
    {
        DENY_COPY(CBaseAsyncOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CBaseAsyncOperation(CBaseAsyncOperation* parent);
        virtual ~CBaseAsyncOperation(void);
        //
        // Overrides from CAsyncOperationContext.
        //
        STDMETHOD(set_IsCompleted)(void);
        //
        // Additional methods.
        //
        STDMETHOD(Begin)(void) = 0;
        STDMETHOD(End)(void);
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        BOOLEAN HasStartedSuccessfully(void);
    
    protected:
        HRESULT errorCode_;
        CBaseAsyncOperation* parentOperation_;
        BOOLEAN startedSuccessfully_;
    };
    
    //
    // Common typedefs.
    //
    typedef std::list<CBaseAsyncOperation*>::iterator BaseAsyncOperation_Iterator;
    
    class CCompositeAsyncOperation : public CBaseAsyncOperation 
    {
        DENY_COPY(CCompositeAsyncOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCompositeAsyncOperation(CBaseAsyncOperation* parent);
        virtual ~CCompositeAsyncOperation(void);
        //
        // Overrides from CBaseAsyncOperation/CAsyncOperationContext.
        //
        STDMETHOD(set_IsCompleted)(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(End)(void);
        //
        // Additional methods.
        //
        STDMETHOD(Compose)(CBaseAsyncOperation* operation);
    
    protected:
        std::atomic<LONGLONG> count_;
        std::list<CBaseAsyncOperation*> asyncOperations_;
    };
    
    class CCompositeAsyncOperationAsync : public CCompositeAsyncOperation 
    {
        DENY_COPY(CCompositeAsyncOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCompositeAsyncOperationAsync(CBaseAsyncOperation* parent, FABRIC_PARTITION_ID partitionId);
        virtual ~CCompositeAsyncOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(End)(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(set_IsCompleted)(void);

    protected:
        Common::Guid partitionId_;
    };

    class CSingleAsyncOperation : public CBaseAsyncOperation
    {
        DENY_COPY(CSingleAsyncOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CSingleAsyncOperation(CBaseAsyncOperation* parent);
        virtual ~CSingleAsyncOperation(void);
        //
        // Overrides from CAsyncOperationContext.
        //
        void STDMETHODCALLTYPE Invoke(IFabricAsyncOperationContext* context);
    };
    
    class CStatefulAsyncOperation : public CSingleAsyncOperation
    {
        DENY_COPY(CStatefulAsyncOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulAsyncOperation(
            CBaseAsyncOperation* parent,
            IFabricStatefulServiceReplica* serviceReplica
            );
        virtual ~CStatefulAsyncOperation(void);
    
    protected:
        IFabricStatefulServiceReplica* serviceReplica_; //
    };

    class CStatefulAsyncOperationAsync : public CStatefulAsyncOperation
    {
        DENY_COPY(CStatefulAsyncOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulAsyncOperationAsync(
            CBaseAsyncOperation* parent,
            IFabricStatefulServiceReplica* serviceReplica
            );
        virtual ~CStatefulAsyncOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
    };
    
    class CStatefulOpenOperation : public CStatefulAsyncOperationAsync
    {
        DENY_COPY(CStatefulOpenOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulOpenOperation(
            CBaseAsyncOperation* parent,
            FABRIC_REPLICA_OPEN_MODE openMode,
            IFabricStatefulServiceReplica* serviceReplica,
            IFabricStatefulServicePartition* servicePartition
            );
        virtual ~CStatefulOpenOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_Replicator)(IFabricReplicator** replicator);
    
    protected:
        FABRIC_REPLICA_OPEN_MODE openMode_; //
        IFabricStatefulServicePartition* servicePartition_; //
        IFabricReplicator* replicator_; //
    };
    
    class CStatefulCloseOperation : public CStatefulAsyncOperationAsync
    {
        DENY_COPY(CStatefulCloseOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCloseOperation(
            CBaseAsyncOperation* parent,
            IFabricStatefulServiceReplica* serviceReplica
            );
        virtual ~CStatefulCloseOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
    };
    
    class CStatefulChangeRoleOperation : public CStatefulAsyncOperationAsync
    {
        DENY_COPY(CStatefulChangeRoleOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulChangeRoleOperation(
            CBaseAsyncOperation* parent,
            std::wstring const & serviceName,
            IFabricStatefulServiceReplica* serviceReplica,
            FABRIC_REPLICA_ROLE newReplicaRole
            );
        virtual ~CStatefulChangeRoleOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(IFabricStringResult** serviceEndpoint);
        //
        // Properties.
        //
        __declspec(property(get=get_ServiceName)) std::wstring const & ServiceName;
        inline std::wstring const & get_ServiceName() { return serviceName_; }

    protected:
        std::wstring const & serviceName_; //
        FABRIC_REPLICA_ROLE newReplicaRole_; //
        IFabricStringResult* serviceEndpoint_; //
    };
    
    class CStatelessAsyncOperation : public CSingleAsyncOperation
    {
        DENY_COPY(CStatelessAsyncOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessAsyncOperation(
            CBaseAsyncOperation* parent,
            IFabricStatelessServiceInstance* serviceInstance
            );
        virtual ~CStatelessAsyncOperation(void);
    
    protected:
        IFabricStatelessServiceInstance* serviceInstance_; //
    };

    class CStatelessAsyncOperationAsync : public CStatelessAsyncOperation
    {
        DENY_COPY(CStatelessAsyncOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessAsyncOperationAsync(
            CBaseAsyncOperation* parent,
            IFabricStatelessServiceInstance* serviceInstance
            );
        virtual ~CStatelessAsyncOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
    };
    
    class CStatelessOpenOperation : public CStatelessAsyncOperationAsync
    {
        DENY_COPY(CStatelessOpenOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessOpenOperation(
            CBaseAsyncOperation* parent,
            std::wstring const & serviceName,
            IFabricStatelessServiceInstance* serviceInstance,
            IFabricStatelessServicePartition* servicePartition
            );
        virtual ~CStatelessOpenOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(IFabricStringResult** serviceEndpoint);
        //
        // Properties.
        //
        __declspec(property(get=get_ServiceName)) std::wstring const & ServiceName;
        inline std::wstring const & get_ServiceName() { return serviceName_; }
    
    protected:
        std::wstring const & serviceName_; //
        IFabricStatelessServicePartition* servicePartition_; //
        IFabricStringResult* serviceEndpoint_; //
    };

    class CStatelessCloseOperation : public CStatelessAsyncOperationAsync
    {
        DENY_COPY(CStatelessCloseOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessCloseOperation(
            CBaseAsyncOperation* parent,
            IFabricStatelessServiceInstance* serviceInstance
            );
        virtual ~CStatelessCloseOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
    };
    
    class CStatefulCompositeChangeRoleOperation : public CCompositeAsyncOperationAsync
    {
        DENY_COPY(CStatefulCompositeChangeRoleOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeChangeRoleOperation(CBaseAsyncOperation* parent, FABRIC_PARTITION_ID partitionId, FABRIC_REPLICA_ROLE newReplicaRole);
        virtual ~CStatefulCompositeChangeRoleOperation(void);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(IFabricStringResult** serviceEndpoint);
        STDMETHOD(get_ReplicaRole)(FABRIC_REPLICA_ROLE* newReplicaRole);
    private:
        FABRIC_REPLICA_ROLE newReplicaRole_;
    };
    
    class CStatelessCompositeOpenOperation : public CCompositeAsyncOperationAsync
    {
        DENY_COPY(CStatelessCompositeOpenOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessCompositeOpenOperation(CBaseAsyncOperation* parent, FABRIC_PARTITION_ID partitionId);
        virtual ~CStatelessCompositeOpenOperation(void);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(IFabricStringResult** serviceEndpoint);
    };
    
    class CCompositeServiceEndpoint : 
        public IFabricStringResult, 
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupCommon>
    {
        DENY_COPY(CCompositeServiceEndpoint)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCompositeServiceEndpoint(void);
        virtual ~CCompositeServiceEndpoint(void);
    
        BEGIN_COM_INTERFACE_LIST(CCompositeServiceEndpoint)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStringResult)
            COM_INTERFACE_ITEM(IID_IFabricStringResult, IFabricStringResult)
        END_COM_INTERFACE_LIST()
        //
        // IFabricStringResult methods.
        //
        LPCWSTR STDMETHODCALLTYPE get_String(void);
        //
        // Additional methods.
        //
        STDMETHOD(Compose)(IFabricStringResult* serviceEndpoint, std::wstring const & serviceName);
    
    protected:
        std::wstring serviceEndpoint_;
    };
    
    class CStateProviderAsyncOperationAsync : public CSingleAsyncOperation
    {
        DENY_COPY(CStateProviderAsyncOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStateProviderAsyncOperationAsync(
            CBaseAsyncOperation* parent,
            IFabricStateProvider* stateProvider
            );
        virtual ~CStateProviderAsyncOperationAsync(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
    
    protected:
        IFabricStateProvider* stateProvider_; //
    };
    
    class CStatefulOnDataLossOperation : public CStateProviderAsyncOperationAsync
    {
        DENY_COPY(CStatefulOnDataLossOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulOnDataLossOperation(
            CBaseAsyncOperation* parent,
            IFabricStateProvider* stateProvider
            );
        virtual ~CStatefulOnDataLossOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_IsStateChanged)(BOOLEAN* isStateChanged);
    
    protected:
        BOOLEAN isStateChanged_; //
    };
    
    class CStatefulCompositeOnDataLossOperation : public CCompositeAsyncOperationAsync
    {
        DENY_COPY(CStatefulCompositeOnDataLossOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeOnDataLossOperation( CBaseAsyncOperation* parent, FABRIC_PARTITION_ID partitionId);
        virtual ~CStatefulCompositeOnDataLossOperation(void);
        //
        // Additional methods.
        //
        STDMETHOD(get_IsStateChanged)(BOOLEAN* isStateChanged);
    };

    class CEmptyOperationDataAsyncEnumerator : 
        public IFabricOperationDataStream, 
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(CEmptyOperationDataAsyncEnumerator)

    public:
        //
        // Constructor/Destructor.
        //
        CEmptyOperationDataAsyncEnumerator(void);
        virtual ~CEmptyOperationDataAsyncEnumerator(void);
    
        BEGIN_COM_INTERFACE_LIST(CEmptyOperationDataAsyncEnumerator)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationDataStream)
            COM_INTERFACE_ITEM(IID_IFabricOperationDataStream, IFabricOperationDataStream)
        END_COM_INTERFACE_LIST()
        //
        // IFabricOperationDataStream methods.
        //
        STDMETHOD(BeginGetNext)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndGetNext)( 
            IFabricAsyncOperationContext* context,
            IFabricOperationData** operationData
            );
    };

    class CCompositeAtomicGroupCommitRollbackOperation : public CCompositeAsyncOperation 
    {
        DENY_COPY(CCompositeAtomicGroupCommitRollbackOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCompositeAtomicGroupCommitRollbackOperation(void);
        virtual ~CCompositeAtomicGroupCommitRollbackOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
    };

    class CAtomicGroupCommitRollbackOperation : public CSingleAsyncOperation
    {
        DENY_COPY(CAtomicGroupCommitRollbackOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CAtomicGroupCommitRollbackOperation(
            CBaseAsyncOperation* parent,
            IFabricAtomicGroupStateProvider* atomicGroupStateProvider,
            BOOLEAN isCommit,
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        virtual ~CAtomicGroupCommitRollbackOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        
    private:
        IFabricAtomicGroupStateProvider* atomicGroupStateProvider_;
        BOOLEAN isCommit_;
        FABRIC_ATOMIC_GROUP_ID atomicGroupId_;
        FABRIC_SEQUENCE_NUMBER sequenceNumber_;
    };

    class CAtomicGroupCommitRollbackOperationAsync : public CStateProviderAsyncOperationAsync
    {
        DENY_COPY(CAtomicGroupCommitRollbackOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CAtomicGroupCommitRollbackOperationAsync(
            CBaseAsyncOperation* parent,
            IFabricAtomicGroupStateProvider* atomicGroupStateProvider,
            BOOLEAN isCommit,
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        virtual ~CAtomicGroupCommitRollbackOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        
    private:
        IFabricAtomicGroupStateProvider* atomicGroupStateProvider_;
        BOOLEAN isCommit_;
        FABRIC_ATOMIC_GROUP_ID atomicGroupId_;
        FABRIC_SEQUENCE_NUMBER sequenceNumber_;
    };

    class CAtomicGroupUndoProgressOperation : public CStateProviderAsyncOperationAsync
    {
        DENY_COPY(CAtomicGroupUndoProgressOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CAtomicGroupUndoProgressOperation(
            CBaseAsyncOperation* parent,
            IFabricAtomicGroupStateProvider* atomicGroupStateProvider,
            FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        virtual ~CAtomicGroupUndoProgressOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        
    private:
        IFabricAtomicGroupStateProvider* atomicGroupStateProvider_;
        FABRIC_SEQUENCE_NUMBER fromCommitSequenceNumber_;
    };

    class CUpdateEpochOperationAsync : public CStateProviderAsyncOperationAsync
    {
        DENY_COPY(CUpdateEpochOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CUpdateEpochOperationAsync(
            CBaseAsyncOperation* parent,
            IFabricStateProvider* stateProvider,
            FABRIC_EPOCH const & epoch,
            FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber
            );
        virtual ~CUpdateEpochOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(IFabricAsyncOperationContext* context);
        
    private:
        
        FABRIC_EPOCH epoch_;
        FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber_;
    };

    class CCopyOperationCallbackContext : public COperationContext
    {
        DENY_COPY(CCopyOperationCallbackContext)
    
    public:
    //
    // Constructor/Destructor.
    //
        CCopyOperationCallbackContext();
        virtual ~CCopyOperationCallbackContext(void);

        //
        // Override from COperationContext.
        //
        void STDMETHODCALLTYPE Invoke(IFabricAsyncOperationContext* context);

        //
        // Additional methods.
        //
        HRESULT set_OperationContext(IFabricAsyncOperationContext* context)
        {
            if (NULL != context)
            {
                ASSERT_IF(NULL != serviceContext_, "non-NULL context");
                context->AddRef();
            }
            serviceContext_ = context;
            return S_OK;
        }
        HRESULT get_OperationContext(IFabricAsyncOperationContext** context)
        {
            if (NULL == context)
            {
                return E_POINTER;
            }
            if (NULL != serviceContext_)
            {
                serviceContext_->AddRef();
            }
            *context = serviceContext_;
            return S_OK;
        }
        HRESULT remove_OperationContext(void)
        {
            if (NULL != serviceContext_)
            {
                serviceContext_->Release();
                serviceContext_ = NULL;
            }
            return S_OK;
        }
    
    private:
         IFabricAsyncOperationContext* serviceContext_;
    };
    
    class CCopyOperationDataAsyncEnumerator : 
        public IFabricOperationDataStream,
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(CCopyOperationDataAsyncEnumerator)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCopyOperationDataAsyncEnumerator();
        virtual ~CCopyOperationDataAsyncEnumerator();
        //
        // Initialization.
        //
        HRESULT FinalConstruct(
            Common::Guid const & serviceGroupGuid,
            std::map<Common::Guid, IFabricOperationDataStream*> & copyOperationEnumerators
            );
                
        BEGIN_COM_INTERFACE_LIST(CCopyOperationDataAsyncEnumerator)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationDataStream)
            COM_INTERFACE_ITEM(IID_IFabricOperationDataStream, IFabricOperationDataStream)
        END_COM_INTERFACE_LIST()

        //
        // IFabricOperationDataStream methods.
        //
        STDMETHOD(BeginGetNext)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndGetNext)(
            IFabricAsyncOperationContext* context,
            IFabricOperationData** operationData
            );

    protected:
        //
        // Additional methods
        //    
        BOOLEAN IsEmptyOperationData(
            IFabricOperationData* operationData
            );
        
        HRESULT GetExtendedOperationDataBuffer(
            IFabricOperationData* operationData,
            Common::Guid const & partitionId,
            IFabricOperationData** extendedOperationData
            );
    
    protected:
        Common::Guid serviceGroupGuid_;
        std::map<Common::Guid, IFabricOperationDataStream*> copyOperationEnumerators_;
        std::map<Common::Guid, IFabricOperationDataStream*>::iterator enumeratorIterator_;
    };
    
    class CCopyContextOperationData :
        public IFabricOperationData,
        public Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupReplication>
    {
        DENY_COPY(CCopyContextOperationData)
        
    public:
        //
        // Constructor/Destructor.
        //
        CCopyContextOperationData(IFabricOperationData* operationData);
        virtual ~CCopyContextOperationData();        
    
        BEGIN_COM_INTERFACE_LIST(CCopyContextOperationData)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationData)
            COM_INTERFACE_ITEM(IID_IFabricOperationData, IFabricOperationData)
        END_COM_INTERFACE_LIST()
        //
        // IFabricOperationData methods.
        //
        STDMETHOD(GetData)(
            ULONG * count,
            const FABRIC_OPERATION_DATA_BUFFER ** buffers
            );            

    private:
        IFabricOperationData* operationData_;
        
        FABRIC_OPERATION_DATA_BUFFER replicaBuffer_;
    };

    class CStatefulCompositeOpenUndoCloseAsyncOperationAsync : public CCompositeAsyncOperationAsync 
    {
        DENY_COPY(CStatefulCompositeOpenUndoCloseAsyncOperationAsync)

        enum Phase
        {
            Open,
            Undo,
            Close,
            Done
        };
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeOpenUndoCloseAsyncOperationAsync(
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId
            );
        virtual ~CStatefulCompositeOpenUndoCloseAsyncOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(End)(void);
        STDMETHOD(set_IsCompleted)(void);
        //
        // Addtional methods.
        //
        HRESULT Register(
            CCompositeAsyncOperationAsync* openOperationAsync,
            CCompositeAsyncOperationAsync* undoOperationAsync,
            CCompositeAsyncOperationAsync* closeOperationAsync
            );

    private:
        CCompositeAsyncOperationAsync* openOperationAsync_;
        CCompositeAsyncOperationAsync* undoOperationAsync_;
        CCompositeAsyncOperationAsync* closeOperationAsync_;
        Phase phase_;
    };

    class CStatefulCompositeOnDataLossUndoAsyncOperationAsync : public CCompositeAsyncOperationAsync 
    {
        DENY_COPY(CStatefulCompositeOnDataLossUndoAsyncOperationAsync)

        enum Phase
        {
            DataLoss,
            Undo,
            Done
        };
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeOnDataLossUndoAsyncOperationAsync(
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId
            );
        virtual ~CStatefulCompositeOnDataLossUndoAsyncOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(End)(void);
        STDMETHOD(set_IsCompleted)(void);
        //
        // Addtional methods.
        //
        HRESULT Register(
            CStatefulCompositeOnDataLossOperation* dataLossOperationAsync,
            CCompositeAsyncOperationAsync* undoOperationAsync
            );
        STDMETHOD(get_IsStateChanged)(BOOLEAN* isStateChanged);

    private:
        CStatefulCompositeOnDataLossOperation* dataLossOperationAsync_;
        CCompositeAsyncOperationAsync* undoOperationAsync_;
        Phase phase_;
    };

    //
    // forward declaration
    //
    class CStatefulServiceGroup;

    class CStatefulCompositeRollbackWithPostProcessingOperationAsync : public CCompositeAsyncOperationAsync
    {
        DENY_COPY(CStatefulCompositeRollbackWithPostProcessingOperationAsync)

        enum Phase
        {
            Rollback,
            PostProcessing,
            Done
        };

    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeRollbackWithPostProcessingOperationAsync(
            CStatefulServiceGroup* owner,
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId,
            Common::StringLiteral const & traceType, // must be passed const reference to global constant
            std::wstring const & operationName       // must be passed const reference to global constant
            );
        virtual ~CStatefulCompositeRollbackWithPostProcessingOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(End)(void);
        STDMETHOD(set_IsCompleted)(void);
        //
        // Addtional methods.
        //
        HRESULT Register(
            CCompositeAsyncOperationAsync* rollbackOperationAsync,
            CCompositeAsyncOperationAsync* postProcessingOperationAsync
            );

    protected:

        virtual void OnRollbackCompleted() = 0;

        CStatefulServiceGroup* owner_;
        CCompositeAsyncOperationAsync* postProcessingOperationAsync_;

    private:

        HRESULT BeginRollback(void);
        HRESULT BeginPostProcessing(void);

        CCompositeAsyncOperationAsync* rollbackOperationAsync_;
        Phase phase_;

        Common::StringLiteral const & traceType_;
        std::wstring const & operationName_;
    };

    class CStatefulCompositeRollbackUpdateEpochOperationAsync : public CStatefulCompositeRollbackWithPostProcessingOperationAsync
    {
        DENY_COPY(CStatefulCompositeRollbackUpdateEpochOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeRollbackUpdateEpochOperationAsync(
            CStatefulServiceGroup* owner,
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId,
            FABRIC_EPOCH const & epoch,
            FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber
            );
        virtual ~CStatefulCompositeRollbackUpdateEpochOperationAsync(void);
        
        
        FABRIC_EPOCH const & get_Epoch() { return epoch_; }
        FABRIC_SEQUENCE_NUMBER get_PreviousEpochLastSequenceNumber() { return previousEpochLastSequenceNumber_; }

    protected:
        //
        // Cleanup
        //
        void OnRollbackCompleted();

    private:

        FABRIC_EPOCH epoch_;
        FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber_;
    };

    class CStatefulCompositeRollbackCloseOperationAsync : public CStatefulCompositeRollbackWithPostProcessingOperationAsync
    {
        DENY_COPY(CStatefulCompositeRollbackCloseOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeRollbackCloseOperationAsync(
            CStatefulServiceGroup* owner,
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId
            );
        virtual ~CStatefulCompositeRollbackCloseOperationAsync(void);

    protected:
        //
        // Cleanup
        //
        void OnRollbackCompleted();
    };

    class CStatefulCompositeRollbackChangeRoleOperationAsync : public CStatefulCompositeRollbackWithPostProcessingOperationAsync
    {
        DENY_COPY(CStatefulCompositeRollbackChangeRoleOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeRollbackChangeRoleOperationAsync(
            CStatefulServiceGroup* owner,
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId
            );
        virtual ~CStatefulCompositeRollbackChangeRoleOperationAsync(void);

        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(IFabricStringResult** serviceEndpoint);
        STDMETHOD(get_ReplicaRole)(FABRIC_REPLICA_ROLE* newReplicaRole);

    protected:
        //
        // Cleanup
        //
        void OnRollbackCompleted();
    };

    class CStatelessCompositeOpenCloseAsyncOperationAsync : public CCompositeAsyncOperationAsync 
    {
        DENY_COPY(CStatelessCompositeOpenCloseAsyncOperationAsync)

        enum Phase
        {
            Open,
            Close,
            Done
        };
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessCompositeOpenCloseAsyncOperationAsync(
            CBaseAsyncOperation* parent,
            FABRIC_PARTITION_ID partitionId
            );
        virtual ~CStatelessCompositeOpenCloseAsyncOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(End)(void);
        STDMETHOD(set_IsCompleted)(void);
        //
        // Addtional methods.
        //
        HRESULT get_ServiceEndpoint(IFabricStringResult** serviceEndpoint);
        HRESULT Register(
            CStatelessCompositeOpenOperation* openOperationAsync,
            CCompositeAsyncOperationAsync* closeOperationAsync
            );

    private:
        CStatelessCompositeOpenOperation* openOperationAsync_;
        CCompositeAsyncOperationAsync* closeOperationAsync_;
        Phase phase_;
    };

    class CCompositeAtomicGroupCommitRollbackOperationAsync : public CCompositeAsyncOperationAsync 
    {
        DENY_COPY(CCompositeAtomicGroupCommitRollbackOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCompositeAtomicGroupCommitRollbackOperationAsync(
            CStatefulServiceGroup* owner,
            FABRIC_PARTITION_ID partitionId,
            FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            BOOLEAN isCommit
            );
        virtual ~CCompositeAtomicGroupCommitRollbackOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(set_IsCompleted)(void);
    
    private:
        FABRIC_ATOMIC_GROUP_ID atomicGroupId_;
        BOOLEAN isCommit_;
        CStatefulServiceGroup* owner_;
    };
}

