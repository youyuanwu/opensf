// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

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
        STDMETHOD(get_Callback)(/* [out] */ IFabricAsyncOperationCallback** state);
        STDMETHOD(Cancel)(void);
        //
        // IFabricAsyncOperationCallback methods.
        //
        void STDMETHODCALLTYPE Invoke(/* [in] */ IFabricAsyncOperationContext* context);
        //
        // Extra routines.
        //
        STDMETHOD(set_IsCompleted)(void);
        STDMETHOD(set_CompletedSynchronously)(/* [in] */ BOOLEAN completedSynchronously);
        STDMETHOD(set_Callback)(/* [in] */ IFabricAsyncOperationCallback* state);
        STDMETHOD(Wait)(/* [in] */ DWORD dwMilliseconds);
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
        STDMETHOD(set_Callback)(/* [in] */ IFabricAsyncOperationCallback* state);
        STDMETHOD(get_Callback)(/* [out] */ IFabricAsyncOperationCallback** state);
        //
        // Additional methods.
        //
        STDMETHOD(set_Operation)(/* [in] */ HRESULT errorCode, /* [in][optional] */ IFabricOperation* operation);
        STDMETHOD(get_Operation)(/* [out] */ IFabricOperation** operation);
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
        STDMETHOD(set_Callback)(/* [in] */ IFabricAsyncOperationCallback* state);
        STDMETHOD(get_Callback)(/* [out] */ IFabricAsyncOperationCallback** state);
        //
        // Additional methods.
        //
        STDMETHOD(set_OperationData)(/* [in] */ HRESULT errorCode, /* [in][optional] */ IFabricOperationData* operationData);
        STDMETHOD(get_OperationData)(/* [out] */ IFabricOperationData** operationData);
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
        CBaseAsyncOperation(/* [in][optional] */ CBaseAsyncOperation* parent);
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
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        BOOLEAN HasStartedSuccessfully(void);
    
    protected:
        HRESULT errorCode_;
        CBaseAsyncOperation* parentOperation_;
        bool startedSuccessfully_;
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
        CCompositeAsyncOperation(/* [in][optional] */ CBaseAsyncOperation* parent);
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
        STDMETHOD(Compose)(/* [in] */ CBaseAsyncOperation* operation);
    
    protected:
        std::atomic<std::int64_t> count_;
        std::list<CBaseAsyncOperation*> asyncOperations_;
    };
    
    class CCompositeAsyncOperationAsync : public CCompositeAsyncOperation 
    {
        DENY_COPY(CCompositeAsyncOperationAsync)
    
    public:
        //
        // Constructor/Destructor.
        //
        CCompositeAsyncOperationAsync(/* [in][optional] */ CBaseAsyncOperation* parent, /* [in] */ FABRIC_PARTITION_ID partitionId);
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
        CSingleAsyncOperation(/* [in][optional] */ CBaseAsyncOperation* parent);
        virtual ~CSingleAsyncOperation(void);
        //
        // Overrides from CAsyncOperationContext.
        //
        void STDMETHODCALLTYPE Invoke(/* [in] */ IFabricAsyncOperationContext* context);
    };
    
    class CStatefulAsyncOperation : public CSingleAsyncOperation
    {
        DENY_COPY(CStatefulAsyncOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulAsyncOperation(
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStatefulServiceReplica* serviceReplica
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStatefulServiceReplica* serviceReplica
            );
        virtual ~CStatefulAsyncOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
    };
    
    class CStatefulOpenOperation : public CStatefulAsyncOperationAsync
    {
        DENY_COPY(CStatefulOpenOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulOpenOperation(
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_REPLICA_OPEN_MODE openMode,
            /* [in] */ IFabricStatefulServiceReplica* serviceReplica,
            /* [in] */ IFabricStatefulServicePartition* servicePartition
            );
        virtual ~CStatefulOpenOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_Replicator)(/* [out] */ IFabricReplicator** replicator);
    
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStatefulServiceReplica* serviceReplica
            );
        virtual ~CStatefulCloseOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
    };
    
    class CStatefulChangeRoleOperation : public CStatefulAsyncOperationAsync
    {
        DENY_COPY(CStatefulChangeRoleOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulChangeRoleOperation(
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ std::wstring const & serviceName,
            /* [in] */ IFabricStatefulServiceReplica* serviceReplica,
            /* [in] */ FABRIC_REPLICA_ROLE newReplicaRole
            );
        virtual ~CStatefulChangeRoleOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(/* [out] */ IFabricStringResult** serviceEndpoint);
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStatelessServiceInstance* serviceInstance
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStatelessServiceInstance* serviceInstance
            );
        virtual ~CStatelessAsyncOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
    };
    
    class CStatelessOpenOperation : public CStatelessAsyncOperationAsync
    {
        DENY_COPY(CStatelessOpenOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessOpenOperation(
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ std::wstring const & serviceName,
            /* [in] */ IFabricStatelessServiceInstance* serviceInstance,
            /* [in] */ IFabricStatelessServicePartition* servicePartition
            );
        virtual ~CStatelessOpenOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(/* [out] */ IFabricStringResult** serviceEndpoint);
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStatelessServiceInstance* serviceInstance
            );
        virtual ~CStatelessCloseOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
    };
    
    class CStatefulCompositeChangeRoleOperation : public CCompositeAsyncOperationAsync
    {
        DENY_COPY(CStatefulCompositeChangeRoleOperation)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulCompositeChangeRoleOperation(/* [in][optional] */ CBaseAsyncOperation* parent, /* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ FABRIC_REPLICA_ROLE newReplicaRole);
        virtual ~CStatefulCompositeChangeRoleOperation(void);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(/* [out] */ IFabricStringResult** serviceEndpoint);
        STDMETHOD(get_ReplicaRole)(/* [out] */ FABRIC_REPLICA_ROLE* newReplicaRole);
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
        CStatelessCompositeOpenOperation(/* [in][optional] */ CBaseAsyncOperation* parent, /* [in] */ FABRIC_PARTITION_ID partitionId);
        virtual ~CStatelessCompositeOpenOperation(void);
        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(/* [out] */ IFabricStringResult** serviceEndpoint);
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
        STDMETHOD(Compose)(/* [in] */ IFabricStringResult* serviceEndpoint, /* [in] */ std::wstring const & serviceName);
    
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStateProvider* stateProvider
            );
        virtual ~CStateProviderAsyncOperationAsync(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
    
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStateProvider* stateProvider
            );
        virtual ~CStatefulOnDataLossOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        //
        // Additional methods.
        //
        STDMETHOD(get_IsStateChanged)(/* [out] */ BOOLEAN* isStateChanged);
    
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
        CStatefulCompositeOnDataLossOperation( /* [in][optional] */ CBaseAsyncOperation* parent, /* [in] */ FABRIC_PARTITION_ID partitionId);
        virtual ~CStatefulCompositeOnDataLossOperation(void);
        //
        // Additional methods.
        //
        STDMETHOD(get_IsStateChanged)(/* [out] */ BOOLEAN* isStateChanged);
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
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndGetNext)( 
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricOperationData** operationData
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricAtomicGroupStateProvider* atomicGroupStateProvider,
            /* [in] */ BOOLEAN isCommit,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        virtual ~CAtomicGroupCommitRollbackOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        
    private:
        IFabricAtomicGroupStateProvider* atomicGroupStateProvider_;
        bool isCommit_;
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricAtomicGroupStateProvider* atomicGroupStateProvider,
            /* [in] */ BOOLEAN isCommit,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        virtual ~CAtomicGroupCommitRollbackOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        
    private:
        IFabricAtomicGroupStateProvider* atomicGroupStateProvider_;
        bool isCommit_;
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricAtomicGroupStateProvider* atomicGroupStateProvider,
            /* [in] */ FABRIC_SEQUENCE_NUMBER sequenceNumber
            );
        virtual ~CAtomicGroupUndoProgressOperation(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ IFabricStateProvider* stateProvider,
            /* [in] */ FABRIC_EPOCH const & epoch,
            /* [in] */ FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber
            );
        virtual ~CUpdateEpochOperationAsync(void);
        //
        // Overrides from CBaseAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        //
        // Overrides from CSingleAsyncOperation.
        //
        STDMETHOD(Complete)(/* [in][optional] */ IFabricAsyncOperationContext* context);
        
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
        void STDMETHODCALLTYPE Invoke(/* [in] */ IFabricAsyncOperationContext* context);

        //
        // Additional methods.
        //
        HRESULT set_OperationContext(/* [in] */ IFabricAsyncOperationContext* context)
        {
            if (NULL != context)
            {
                ASSERT_IF(NULL != serviceContext_, "non-NULL context");
                context->AddRef();
            }
            serviceContext_ = context;
            return S_OK;
        }
        HRESULT get_OperationContext(/* [out] */ IFabricAsyncOperationContext** context)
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
            /* [in] */ Common::Guid const & serviceGroupGuid,
            /* [in] */ std::map<Common::Guid, IFabricOperationDataStream*> & copyOperationEnumerators
            );
                
        BEGIN_COM_INTERFACE_LIST(CCopyOperationDataAsyncEnumerator)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationDataStream)
            COM_INTERFACE_ITEM(IID_IFabricOperationDataStream, IFabricOperationDataStream)
        END_COM_INTERFACE_LIST()

        //
        // IFabricOperationDataStream methods.
        //
        STDMETHOD(BeginGetNext)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndGetNext)(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricOperationData** operationData
            );

    protected:
        //
        // Additional methods
        //    
        BOOLEAN IsEmptyOperationData(
            /* [in] */ IFabricOperationData* operationData
            );
        
        HRESULT GetExtendedOperationDataBuffer(
            /* [in] */ IFabricOperationData* operationData,
            /* [in] */ Common::Guid const & partitionId,
            /* [out] */ IFabricOperationData** extendedOperationData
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
        CCopyContextOperationData(/* [in] */ IFabricOperationData* operationData);
        virtual ~CCopyContextOperationData();        
    
        BEGIN_COM_INTERFACE_LIST(CCopyContextOperationData)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricOperationData)
            COM_INTERFACE_ITEM(IID_IFabricOperationData, IFabricOperationData)
        END_COM_INTERFACE_LIST()
        //
        // IFabricOperationData methods.
        //
        STDMETHOD(GetData)(
            /* [out] */ ULONG * count,
            /* [out] */ const FABRIC_OPERATION_DATA_BUFFER ** buffers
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId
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
            /* [in] */ CCompositeAsyncOperationAsync* openOperationAsync,
            /* [in][optional] */ CCompositeAsyncOperationAsync* undoOperationAsync,
            /* [in] */ CCompositeAsyncOperationAsync* closeOperationAsync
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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId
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
            /* [in] */ CStatefulCompositeOnDataLossOperation* dataLossOperationAsync,
            /* [in][optional] */ CCompositeAsyncOperationAsync* undoOperationAsync
            );
        STDMETHOD(get_IsStateChanged)(/* [out] */ BOOLEAN* isStateChanged);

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
            /* [in] */ CStatefulServiceGroup* owner,
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ Common::StringLiteral const & traceType, // must be passed const reference to global constant
            /* [in] */ std::wstring const & operationName       // must be passed const reference to global constant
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
            /* [in] */ CCompositeAsyncOperationAsync* rollbackOperationAsync,
            /* [in] */ CCompositeAsyncOperationAsync* postProcessingOperationAsync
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
            /* [in] */ CStatefulServiceGroup* owner,
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_EPOCH const & epoch,
            /* [in] */ FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber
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
            /* [in] */ CStatefulServiceGroup* owner,
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId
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
            /* [in] */ CStatefulServiceGroup* owner,
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId
            );
        virtual ~CStatefulCompositeRollbackChangeRoleOperationAsync(void);

        //
        // Additional methods.
        //
        STDMETHOD(get_ServiceEndpoint)(/* [out] */ IFabricStringResult** serviceEndpoint);
        STDMETHOD(get_ReplicaRole)(/* [out] */ FABRIC_REPLICA_ROLE* newReplicaRole);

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
            /* [in][optional] */ CBaseAsyncOperation* parent,
            /* [in] */ FABRIC_PARTITION_ID partitionId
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
        HRESULT get_ServiceEndpoint(/* [out] */ IFabricStringResult** serviceEndpoint);
        HRESULT Register(
            /* [in] */ CStatelessCompositeOpenOperation* openOperationAsync,
            /* [in] */ CCompositeAsyncOperationAsync* closeOperationAsync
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
            /* [in] */ CStatefulServiceGroup* owner,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_ATOMIC_GROUP_ID atomicGroupId,
            /* [in] */ BOOLEAN isCommit
            );
        virtual ~CCompositeAtomicGroupCommitRollbackOperationAsync(void);
        //
        // Overrides from CCompositeAsyncOperation.
        //
        STDMETHOD(Begin)(void);
        STDMETHOD(set_IsCompleted)(void);
    
    private:
        FABRIC_ATOMIC_GROUP_ID atomicGroupId_;
        bool isCommit_;
        CStatefulServiceGroup* owner_;
    };
}

