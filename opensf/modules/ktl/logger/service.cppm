// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.logger.service;
import std;
export import opensf.ktl.service;
export import opensf.ktl.queues;

export class WrappedServiceBase;
export class ServiceWrapper : public KObject<ServiceWrapper>, public KShared<ServiceWrapper>
{
    protected:
        friend class KShared<ServiceWrapper>;
        friend void ::_delete<ServiceWrapper>(ServiceWrapper*);
        ServiceWrapper();
        virtual ~ServiceWrapper();
        ServiceWrapper(ServiceWrapper const&) = delete;
        ServiceWrapper& operator=(ServiceWrapper const&) = delete;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<ServiceWrapper>;
        using CSPtr = KSharedPtr<ServiceWrapper const>;

        //
        // This activates the queue and starts it pumping operations.
        //
        // Reactivation is allowed from the previous DeactivateQueue callback.
        //
        ktl::StatusCode
        ActivateQueue(
            );

        //
        // This deactivates the queue and drains currently queued
        // operations. Any new operations started will receive an error
        //
        typedef KDelegate<void(
            ServiceWrapper& Service
        )> DeactivateQueueCallback;

        void
        DeactivateQueue(
            /* [in][optional] */ DeactivateQueueCallback Callback
            );

        //
        // This returns a pointer to the underlying service
        //
        KSharedPtr<WrappedServiceBase> GetUnderlyingService()
        {
            return(_UnderlyingService);
        }

        class GlobalContext : public KAsyncGlobalContext
        {
            private:
                friend void ::_delete<GlobalContext>(GlobalContext*);
                GlobalContext();
                explicit GlobalContext(KActivityId ActivityId);
                ~GlobalContext() override;

            public:
                using SPtr = KSharedPtr<GlobalContext>;
                using CSPtr = KSharedPtr<GlobalContext const>;

                static ktl::StatusCode Create(
                    /* [in] */ KGuid Id,
                    /* [in] */ KAllocator& Allocator,
                    /* [in] */ std::uint32_t AllocationTag,
                    /* [out] */ GlobalContext::SPtr& GlobalContext);
        };

        //
        // Users can use this async as is or derive from it
        //
        class Operation : public KAsyncContextBase
        {
            //
            // This class represents an operation against the wrapped
            // service and is pumped through the service wrapper queue
            // and executed in order. Basic operations include service
            // open, service close and service shutdown. Extended
            // operations include Create and Delete.
            //
            // Each operation is dispatched through to the appropriate
            // OnOperation* callback in the service wrapper class.
            // Operation callbacks for extended operations can be
            // overridden with methods in a derived class while basic
            // operations are not able to be overridden.
            //
            // If the OnOperation* method is overridden the derived
            // implementation must call CompleteOpAndStartNext() to
            // complete the current operation and dispatch the next one
            // in the queue
            //
            // An implementor can derive from this class in case
            // additional information about the operation should be
            // passed to the OnOperation method. For example the
            // Operation instance passed to StartOpenOperation() could
            // be a derived class which contains the initial
            // parameters for configuring a service and would be
            // accessed in the CreateUnderlyingService() callback.
            // Similarly the operation passed to StartCreateOperation
            // can have parameters for the creation of the underlying
            // service resources.
            //
            protected:
                friend class ServiceWrapper;
                friend void ::_delete<Operation>(Operation*);
                ~Operation() override;

            public:
                using SPtr = KSharedPtr<Operation>;
                using CSPtr = KSharedPtr<Operation const>;

            protected:
                Operation(
                    /* [in] */ ServiceWrapper& Service
                );

            public:
                static ktl::StatusCode Create(
                    /* [out] */ Operation::SPtr& Context,
                    /* [in] */ ServiceWrapper& Service,
                    /* [in] */ KAllocator& Allocator,
                    /* [in] */ std::uint32_t AllocationTag
                );

                typedef enum { Open, Close, Shutdown, Creation, Delete, Recover } OperationType;

                OperationType GetOperationType()
                {
                    return(_Type);
                }

                // This will start an open operation on the service. If the
                // service is already opened then it is a NO OP other than
                // incrementing the usage count. It is expected that any
                // successful completion of the StartOpenOperation must be
                // accompanied by a successful StartCloseOperation or otherwise
                // the underlying service may not be stopped.
                //
                // In the case of the first open operation for the
                // service, the services CreateUnderlyingService()
                // method is called to create the service object to
                // start.
                //
                void StartOpenOperation(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                //
                // This will start an close operation on the service.
                // If this is the last close operation then the service
                // will be closed.
                //
                void StartCloseOperation(
                    /* [in] */ void* ClosingService,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                //
                // This will start a shutdown operation on the service.
                // Regardless of usage count, the service is closed and
                // usage count reset to 0. The service is disassociated
                // with the service wrapper.
                //
                void StartShutdownOperation(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                //
                // This will start an create operation for the
                // resources underlying the wrapped service. Note that
                // this does not instantiate the service object.
                //
                void StartCreateOperation(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                //
                // This will start an delete operation for the
                // resources underlying the wrapped service. Note that
                // this does not instantiate the service object.
                //
                void StartDeleteOperation(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                //
                // This will start a recovery operation for the
                // resources underlying the wrapped service. Note that
                // this will perform an open, recovery and close for
                // the underlying service
                //
                void StartRecoverOperation(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                //
                // When an operation has finished processing, it should
                // call this method with the completion status to
                // complete the operation back to the caller and start
                // the next operation in the queue
                //
                void CompleteOpAndStartNext(
                    /* [in] */ ktl::StatusCode Status
                    );

            protected:
                void SetOperationType(OperationType Type)
                {
                    _Type = Type;
                }

                void OnStart() override;

            private:
                void StartAndQueueOperation(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

            protected:
                void* _ClosingService = nullptr;

            private:
                ServiceWrapper::SPtr _Service;
                struct QueueEntry
                {
                    KListEntry link;
                    Operation* owner;
                } _QueueEntry{{}, this};
                OperationType _Type;
        };

        typedef ktl::StatusCode (*CreateServiceFactory)(
            /* [out] */ KSharedPtr<WrappedServiceBase>& Context,
            /* [in] */ ServiceWrapper& FreeService,
            /* [in] */ ServiceWrapper::Operation& OperationOpen,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ServiceWrapper(
            /* [in] */ CreateServiceFactory CreateUnderlyingService
            );

    private:
        class WaitForQueueToDeactiveContext : public KAsyncContextBase
        {
            private:
                friend class ServiceWrapper;
                friend void ::_delete<WaitForQueueToDeactiveContext>(WaitForQueueToDeactiveContext*);
                ~WaitForQueueToDeactiveContext() override;

            public:
                using SPtr = KSharedPtr<WaitForQueueToDeactiveContext>;
                using CSPtr = KSharedPtr<WaitForQueueToDeactiveContext const>;

            private:
                explicit WaitForQueueToDeactiveContext(ServiceWrapper& Service);
                void OnStart() override
                {
                }

                void OnReuse() override
                {
                }

                void DeactivateCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                ServiceWrapper::SPtr _Service;
                DeactivateQueueCallback _DeactivateQueueCallback;
        };

    protected:
        //
        // OnOperationOpen, OnOperationClose and
        // OnOperationDeleteOrShutdown should not be overridden.
        //
        void OnOperationOpen(
            /* [in] */ Operation& Op
        );

        virtual ktl::StatusCode OpenToCloseTransitionWorker(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ ServiceWrapper::Operation& Op,
            /* [in] */ KAsyncServiceBase::CloseCompletionCallback CloseCompletion
            );

        void OnOperationClose(
            /* [in] */ Operation& Op
        );

        void OnOperationDeleteOrShutdown(
            /* [in] */ Operation& Op
        );

        //
        // OnOperationRecover, OnOperationCreate and OnOperationDelete are expected to be overridden for specific
        // functionality. Default implementation just completes the Op
        // successfully and dequeues the next item
        //
        virtual void OnOperationCreate(
            /* [in] */ Operation& Op
        );

        virtual void OnOperationDelete(
            /* [in] */ Operation& Op
        );

    public:
        typedef enum { Opening, Opened, Closing, Closed } ObjectState;

        ObjectState GetObjectState()
        {
            return(_ObjectState);
        }

        void SetObjectState(ObjectState Os)
        {
            _ObjectState = Os;
        }

    private:
        void
        StartDequeueNextOperation(
            );

        using OperationQueue = KAsyncQueue<Operation::QueueEntry>;
        void
        DroppedItemCallback(
            /* [in] */ OperationQueue& DeactivatingQueue,
            /* [in] */ Operation::QueueEntry& DroppedItem
            );

        void DequeueCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        OpenCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncServiceBase& Async,
            /* [in] */ ktl::StatusCode Status
            );

        void
        CloseCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncServiceBase& Async,
            /* [in] */ ktl::StatusCode Status
            );

        void
        RecoveryOpenCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncServiceBase& Async,
            /* [in] */ ktl::StatusCode Status
            );

        void OuterOperationRecover(
            /* [in] */ Operation& Op
            );

        ktl::StatusCode OperationCloseWorker(
            /* [in] */ Operation& Op,
            /* [in] */ KAsyncServiceBase::CloseCompletionCallback CloseCompletion
            );

        ktl::StatusCode OperationOpenWorker(
            /* [in] */ Operation& Op,
            /* [in] */ KAsyncServiceBase::OpenCompletionCallback OpenCompletion
            );

        void
        ForceCloseCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncServiceBase& Async,
            /* [in] */ ktl::StatusCode Status
            );

    private:
        ObjectState _ObjectState;

        OperationQueue::SPtr _OperationQueue;
        OperationQueue::DequeueOperation::SPtr _DequeueItem;

        std::uint32_t _UsageCount;

        WaitForQueueToDeactiveContext::SPtr _WaitForDeactivate;

        CreateServiceFactory _CreateUnderlyingService;
        KSharedPtr<WrappedServiceBase> _UnderlyingService;
};

//
// WrappedServiceBase is the base class from which any service managed by
// ServiceWrapper should be derived. Users need to implement all of the
// methods defined below:
//
// CreateUnderlyingService is the static factory method for the inner service
//     being managed by ServiceWrapper. It should be passed to the
//     ServiceWrapper constructor so that the ServiceWrapper can callback
//     when the service needs to be created.
//
// StartOpenService is the method that should be forwarded to the
//     KAsyncServiceBase::StartOpen() for the inner service
//
// StartCloseService is the method that should be forwarded to the
//     KAsyncServiceBase::StartClose() for the inner service
//
export class WrappedServiceBase : public KAsyncServiceBase
{
    protected:
        friend class ServiceWrapper;
        friend void ::_delete<WrappedServiceBase>(WrappedServiceBase*);
        WrappedServiceBase();
        ~WrappedServiceBase() override;

    public:
        using SPtr = KSharedPtr<WrappedServiceBase>;
        using CSPtr = KSharedPtr<WrappedServiceBase const>;

    protected:
        static ktl::StatusCode CreateUnderlyingService(
            /* [out] */ WrappedServiceBase::SPtr& Context,
            /* [in] */ ServiceWrapper& FreeService,
            /* [in] */ ServiceWrapper::Operation& OperationOpen,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        virtual ktl::StatusCode StartServiceOpen(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) = 0;

        virtual ktl::StatusCode StartServiceClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) = 0;
};
