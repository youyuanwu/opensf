/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    kawipc.h

    Description:
      Kernel Template Library (KTL): Cross process IPC mechanism

      These classes implement a high performance cross process IPC
      mechanism that can be used to implement a primitive RPC mechanism
      between two processes or between many client processes and a
      single server process.

      The mechanism has the following classes:

      KAWIpcSharedMemory - this class represents a shared memory
                           section and provides lifecycle services for
                           it along with offset to pointer mappings.

      KAWIpcEventKicker
      KAWIpcEventWaiter - these classes represent a cross process
                          eventing mechanism that can be used by a
                          message producer to awaken a message
                          consumer.

      KAWIpcPipe*       - these classes implement a functionality that
                          is like Windows named pipes. It is used as a
                          way for clients to discover and connect to
                          the server and then request resources from
                          the server such as shared memory,
                          EventWaiters, etc.

      KAWIpcKIoBufferElement
      KAWIpcPageAlignedHeap - these classes implement a paged aligned
                              heap on top of a KAWIpcSharedMemory
                              object. Heap allocations are supplied as
                              KIoBuffers where each KIoBufferElement is
                              a KAWIpcKIoBufferElement that overlays
                              memory in the KAWIpcSharedMemory. Note
                              that only one process may access the
                              KAWIpcPageAlignedHeap - it is not safe to
                              use cross process.

      KAWIpcMessage - Header for messages passed via IPC mechanism.

      
      KAWIpcLIFOList - LIFO list that is accessible by multiple
                       processes at the same time. It is used as a
                       global free of KAWIpcMessage. This class
                       maintains lists of different fixed sized
                       messages.

      KAWIpcMessageAllocator - Asynchronous allocator from the global
                               free list of KAWIpcMessage.


      KAWIpcRing
      KAWIpcRingConsumer
      KAWIpcRingProducer - These classes implement a queue for passing
                           KAWIpcMessages from the producer to the
                           consumer. The producer and consumer may be
                           in different processes. The implementation
                           is by a fixed sized ring buffer.

    History:
      alanwar          25-APR-2017         Initial version.

--*/

#pragma once

#include <cstddef>
#include <mutex>

#include <thread>

#include <palerr.h>

#include <KTpl.h>

#if defined(K_UseResumable)

using namespace ktl;
using namespace ktl::io;
using namespace ktl::kasync;
using namespace ktl::kservice;

//*********************************************************************
// Primitives/Platform encapsualtions. There is no IPC logic in these
// classes; IPC is built on top of them. These classes could be moved
// into a "PAL" layer at some point as they abstract system
// functionality that varies from Windows to Linux.
//
//    * Shared memory
//    * Thread wakeup
//    * Pipe/Socket
//*********************************************************************

//
// Platform independent type for identifying a shared memory section
//
class SHAREDMEMORYID : public KStrongType<SHAREDMEMORYID, KGuid>
{
    K_STRONG_TYPE(SHAREDMEMORYID, KGuid);

public:
    SHAREDMEMORYID() {};
    ~SHAREDMEMORYID() {};    
};


//
// Platform independent type for identifying an eventing object
//
class EVENTHANDLEFD : public KStrongType<EVENTHANDLEFD, int>
{
    K_STRONG_TYPE(EVENTHANDLEFD, int);

public:
    EVENTHANDLEFD() {};
    ~EVENTHANDLEFD() {};
};

class SOCKETHANDLEFD : public KStrongType<SOCKETHANDLEFD, int>
{
    K_STRONG_TYPE(SOCKETHANDLEFD, int);

public:
    SOCKETHANDLEFD() {};
    ~SOCKETHANDLEFD() {};
};

//
// Platform encapsulation for functionality to execute a work item on a
// thread that is outside of the KTL thread pools.
//
template<class T> class SystemThreadWorker
{
    public:
        
    ktl::StatusCode StartThread()
    {
        ktl::StatusCode status = ktl::status::success;
        int error;
        pthread_t thread;
        pthread_attr_t attr;
        int stack_size = 128 * 1024;
        void *sp;

        error = pthread_attr_init(&attr);
        if (error != 0)
        {
            status = LinuxError::LinuxErrorToNTStatus(error);           
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)error);
            return(status);
        }
		KFinally([&]() {
			pthread_attr_destroy(&attr);
		});

        error = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        if (error != 0)
        {
            status = LinuxError::LinuxErrorToNTStatus(error);           
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)error);
            return(status);
        }

	    error = pthread_attr_setstacksize(&attr, stack_size);
        if (error != 0)
        {
            status = LinuxError::LinuxErrorToNTStatus(error);           
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)error);
            return(status);
        }

        error = pthread_create(&thread, &attr, T::ThreadProcA, (T*)this);
        if (error != 0)
        {
            status = LinuxError::LinuxErrorToNTStatus(error);           
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)error);
            return(status);
        }

        return(status);
    }
    
    protected:
    static void* ThreadProcA(/* [in] */ void* context)
    {
        ((T*)context)->Execute();
        return(nullptr);
    }

    protected:
        
    ktl::StatusCode OnStartHook(
        )
    {
        ktl::StatusCode status;
                
        status = StartThread();
        return(status);
    }    
};

//
// This class owns or accesses a shared memory section and provides mapping between
// offsets and process specific pointers. All offsets in the shared memory section are
// based on the ServerBase, that is, the offset from the beginning of
// the shared memory section as mapped in the process designated as the server.
//
// Other processes are designated as clients however will only map a part of the shared memory that is
// mapped in the server's space and thus the offsets in that shared
// memory will not be relative to the client's memory base address. The
// client needs to know the ClientBaseOffset which is the offset from the
// ServerBase to the section shared with this client. In this way the
// client can accurately map from offset to pointer.
//
// For example, lets say we have an object at an offset of 0xB040 recorded in the
// shared memory and the server maps the shared memory section at base
// address 0x10000000 then the pointer to that object in
// the server process would be 0x1000B040.  If a specific client maps the part
// of shared memory section that starts at 0x8000 at a base address of
// 0x20000000 then the ClientBaseOffset would be 0x8000 and the pointer to
// the object in that client's process be (0x20000000 + 0xB040 - 0x8000).
//
// It is expected that all mapping between offsets to pointers are
// through this object so higher level classes may use pointers only.
//
//
class KAWIpcSharedMemory : public KObject<KAWIpcSharedMemory>, public KShared<KAWIpcSharedMemory>
{
    K_FORCE_SHARED(KAWIpcSharedMemory);

    private:
        KAWIpcSharedMemory(
            /* [in] */ std::uint32_t Size
            );

        KAWIpcSharedMemory(
            /* [in] */ SHAREDMEMORYID SharedMemoryId,
            /* [in] */ std::uint32_t StartingOffset,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t ClientBaseOffset
            );
    
    public:
        //
        // Allocate a new shared memory section and Create a
        // KAWIpcSharedMemory object that and setup the ServerBase
        // and ClientBaseOffset to the location where it was mapped. In the
        // KAWIpc case, this is typically used by the server to
        // allocate shared memory area for a client or global shared
        // memory. When an object created by this call is destructed
        // then the underlying shared memory object is unmapped and
        // deleted.
        //
        // Parameters:
        //
        //     Size - must be on a page aligned boundary
        //
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [in] */ std::uint32_t Size,
            /* [out] */ KAWIpcSharedMemory::SPtr& Context
        );

        //
        // Create an object that maps over an already existing shared
        // memory section. This is typically done by the client. When
        // the object created by this api is destructed then the
        // underlying shared memory object is unmapped.
        //
        // Parameters:
        //
        //     StartingOffset - this is the offset within the shared
        //                      memory section that is provided for the
        //                      client's use.
        //     Size - must be on a page aligned boundary
        //     ClientBaseOffset - specifies the offset of the beginning of
        //                        the section in the server's memory map
        //                        space.
        //
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [in] */ SHAREDMEMORYID SharedMemoryId,
            /* [in] */ std::uint32_t StartingOffset,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t ClientBaseOffset,
            /* [out] */ KAWIpcSharedMemory::SPtr& Context
        );

        //
        // Remove any shared memory sections that might not have been
        // cleaned up previously due to a crash. This would typically
        // be done when the server restarts.
        //
        static ktl::Awaitable<ktl::StatusCode> CleanupFromPreviousCrashes(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
            );

        // 
        // This is for testing purposes only
        //
        __inline void SetOwnSection(/* [in] */ bool OwnSection) { _OwnSection = OwnSection; };
        
        __inline SHAREDMEMORYID GetId() { return(_Id); };
        __inline std::uint32_t GetSize() { return(_Size); };
        __inline void* GetBaseAddress() { return(_BaseAddress); };

        //
        // Map the offset of an object in the shared memory section to
        // a pointer that is valid relative to the processing owning
        // this KAWIpcSharedMemory.
        //
        __inline void* OffsetToPtr(
            /* [in] */ std::uint32_t Offset
        )
        {
            std::byte* p;

            p = (std::byte*)_BaseAddress + (Offset - _ClientBaseOffset);

            return((void*)p);
        }

        //
        // Map the pointer to an object in the shared memory section
        // relative to the processing owning this KAWIpcSharedMemory to
        // an offset relative to the server and thus suitable for
        // storing in the shared memory.
        //
        __inline std::uint32_t PtrToOffset(
            /* [in] */ void* Pointer
        )
        {
            std::uint32_t o;
            KInvariant(((std::uintptr_t)Pointer >= (std::uintptr_t)_BaseAddress) &&
                       ((std::uintptr_t)Pointer < ((std::uintptr_t)_BaseAddress + _Size)));
            
            o = (std::uint32_t)((std::uintptr_t)Pointer - (std::uintptr_t)_BaseAddress) + _ClientBaseOffset;
            return(o);
        }

        static constexpr char _SharedMemoryNamePrefixAnsi[] = "_KtlLogger_Microsoft_";

    private:
        SHAREDMEMORYID _Id;
        std::uint32_t _Size;
        bool _OwnSection;

        // This is the offset from the begining of the ServerBase to
        // this section in the Server memory map.
        std::uint32_t _ClientBaseOffset;
        
        // This is the base address that the shared memory is mapped
        // into this process.
        void* _BaseAddress;
        int _SectionFd;
};

//
// This class encapsulates a mechanism to wakeup a peer.
// This would typically be used by a component that is awaiting
// some action, for example, an entry added
// to a list of operations. The async completes when the associated
// event handle or fd is signalled. On Linux it may use eventfd or KXM
// syncfile while on Windows it would use a named event. On destruction
// the EventHandle or EventFd is closed. Creation and deletion of the
// underlying eventfd or named event is not done by the constructor of
// this class but is done by the user of the class through the
// CreateEventWaiter and CleanupEventWaiter static methods.
//
class KAWIpcEventWaiter : public KAsyncContextBase, public SystemThreadWorker<KAWIpcEventWaiter>
{
    K_FORCE_SHARED(KAWIpcEventWaiter);
    friend SystemThreadWorker<KAWIpcEventWaiter>;

    public:
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcEventWaiter::SPtr& Context
        );

        //
        // Platform independent method that creates an event used by
        // KAWIpcEventWaiter.
        //
        // Parameters:
        //
        //     Name must be a unique name for the event
        //
        static ktl::StatusCode CreateEventWaiter(
            /* [in][optional] */ wchar_t* Name,
            /* [out] */ EVENTHANDLEFD& EventHandleFd
            );

        //
        // Platform independent method that closes an event used by
        // KAWIpcEventWaiter.
        //
        static ktl::StatusCode CleanupEventWaiter(
            /* [in] */ EVENTHANDLEFD EventHandleFd
            );

        //
        // KAsyncContext start method to await the event being
        // signalled.
        //
        // Parameters:
        //
        //     EventHandleFd is the event identifier returned by CreateEventWaiter
        //
        void StartWait(
            /* [in] */ EVENTHANDLEFD EventHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CompletionCallback CallbackPtr
        );

        //
        // Coroutine method to await the event being signalled.
        //
        // Parameters:
        //
        //     EventHandleFd is the event identifier returned by CreateEventWaiter
        //
        ktl::Awaitable<ktl::StatusCode> WaitAsync(
            /* [in] */ EVENTHANDLEFD EventHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
            );

    protected:
        void
        OnCancel(
            )  override ;
                
        void Execute() ;
                
        void
        OnStart(
            )
        {
            ktl::StatusCode status = SystemThreadWorker<KAWIpcEventWaiter>::OnStartHook();
            if (! ktl::status::succeeded(status))
            {
                Complete(status);
            }
        }

        void
        OnReuse(
            )  override ;

    private:
        EVENTHANDLEFD _EventHandleFd;
        bool _Cancel;
        static const std::uint32_t _PollIntervalInMs = 2000;
        int _LastError;
};

//
// This class encapsulates signalling an event to provide a wakeup
// from the client or server to another client or server. This would
// typically be used by a component that is producing something for the
// waiter to process and wants to wake up the waiter, for example, an entry added
// to a list of operations. On Linux it may use eventfd or KXM
// syncfile while on Windows it would use a named event. On destruction
// the EventHandle or EventFd is closed. The EventHandleFd used would
// be created by KAWIpcEventWaiter::CreateEventWaiter and closed with
// KAWIpcEventWaiter::CleanupEventWaiter.
//
class KAWIpcEventKicker : public KObject<KAWIpcEventKicker>, public KShared<KAWIpcEventKicker>
{
    K_FORCE_SHARED(KAWIpcEventKicker);

    KAWIpcEventKicker(
        /* [in] */ EVENTHANDLEFD EventHandleFd
    );
    
    public:

        //
        // Create a KAWIpcEventKicker object that is associated with a
        // specific EventHandleFd.
        //
        // Parameters:
        //
        //     EventHandleFd is the identifier for the event to set
        //     when Kick() method is called.
        //
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [in] */ EVENTHANDLEFD EventHandleFd,
            /* [out] */ KAWIpcEventKicker::SPtr& Context
        );

        //
        // This will cause the event associated with this class to be
        // signalled and awake any listener waiting for it to be set.
        //
        ktl::StatusCode Kick();

        __inline EVENTHANDLEFD GetEventHandleFd() { return(_EventHandleFd); };

    private:
        EVENTHANDLEFD _EventHandleFd;
};

////////////////////////////////////////////////////////////////////////////////////////
// KAWIpc Pipe functionality
//
//     This provides a mechanism for communications between two
//     different processes via a named pipe (windows) or domain socket
//     (linux). Classes have been abstracted to an extent so that it is
//     easy to build components that layer on top of the pipe
//     effectively.
//
//     Typically your server would inherit from KAWIpcServer and implement a custom
//     IncomingConnectionHandler() Task which would perform the work of
//     creating a per connection data structure and potentially
//     negotiating with the incoming client. There is a base class for
//     the per connection data structure - KAWIpcServerClientConnection
//     and it is expected that your server would override that as well.
//
//     The base classes will provide your server code with a
//     KAWIpcServerPipe which is used to communicate with the client.
//     The base classes will also control the lifetime of the
//     KAWIpcServerPipe and the KAWIpcServerClientConnection (or derivative).
//
//     Depending upon the complexity of your client, you may override
//     KAWIpcClient and KAWIpcClientServerConnection classes and those
//     serve similar purposes as that of the server. Client would use
//     KAWIpcClientPipe to communicate with the server.

//
// This class encapsulates the server side endpoint to which clients
// initiate connections and start the IPC process. On Linux this would
// be a domain socket endpoint and on Windows a named pipe endpoint.
// A single instance of this class is created by KAWIpcServer and 
// when this KAWIpcServerPipeEndpoint is started and there is an incoming connection,
// this class will create a KAWIpcServerPipe for the server end of the
// pipe and a KAWIpcServerClientConnection service and start
// that.
//
// This is a traditional "listener" role.
//

class KAWIpcServer;
class KAWIpcServerClientConnection;
class KAWIpcServerPipe;

class KAWIpcServerPipeEndpoint : public KAsyncServiceBase
{
    K_FORCE_SHARED(KAWIpcServerPipeEndpoint);
    friend KAWIpcServer;

    public:
        //
        // Starts listening at the SocketAddress.
        //
        // Parameters:
        //
        //     Server is the KAWIpcServer to be associated with this
        //         endpoint.
        //
        //     SocketAddress is a unique number that represents the
        //         well-known socket endpoint to which clients connect.
        //
        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcServer& Server,
            /* [in] */ std::uint64_t SocketAddress,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        //
        // Shuts down the listener
        //
        ktl::Awaitable<ktl::StatusCode> CloseAsync();

    protected:          
        void OnServiceOpen() override ;
        void OnServiceClose() override ;

    private:
        ktl::Task OpenTask();
        ktl::Task CloseTask();

        //
        // TODO: Since there is not yet first class support for sockets in the
        // KXM on linux for socket completions through the completion port
        // model, we need to have a dedicated thread that services the
        // domain socket. Although this support is available on
        // windows, we do not use it but instead rely on mechanisms
        // common to linux and windows.
        //
        void ServerWorkerRoutine();

        ktl::Awaitable<void> ShutdownServerWorker();

        
        ktl::Task ProcessIncomingConnection(
            /* [in] */ SOCKETHANDLEFD SocketHandleFd
            );
        
        ktl::StatusCode CreateServerPipe(
            /* [out] */ KSharedPtr<KAWIpcServerPipe>& Context
        );

        ktl::Awaitable<ktl::StatusCode> WaitForIncomingConnectionAsync(
            /* [in] */ SOCKETHANDLEFD ListeningSocketHandleFd,
            /* [out] */ SOCKETHANDLEFD& SocketHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
            );

        class AsyncWaitForIncomingConnection : public KAsyncContextBase, public SystemThreadWorker<AsyncWaitForIncomingConnection>
        {
            K_FORCE_SHARED(AsyncWaitForIncomingConnection);
            friend KAWIpcServerPipeEndpoint;
            friend SystemThreadWorker<AsyncWaitForIncomingConnection>;
            
            protected:
                void
                Execute() ;
                
                void
                OnStart(
                    )
                {
                    ktl::StatusCode status = SystemThreadWorker<AsyncWaitForIncomingConnection>::OnStartHook();
                    if (! ktl::status::succeeded(status))
                    {
                        Complete(status);
                    }
                }

                void
                OnReuse(
                    )  override ;

                void
                OnCancel(
                    )  override ;

            private:
                SOCKETHANDLEFD _ListeningSocketHandleFd;
                SOCKETHANDLEFD* _SocketHandleFd;
        };
        
        ktl::StatusCode CreateAsyncWaitForIncomingConnection(
            /* [out] */ AsyncWaitForIncomingConnection::SPtr& Context
            );
                        
    private:
        KSharedPtr<KAWIpcServer> _Server;
        std::uint64_t _SocketAddress;
        ktl::AwaitableCompletionSource<ktl::StatusCode>::SPtr _WorkerStartAcs;
        KAsyncEvent _WorkerThreadExit;
        KAsyncEvent::WaitContext::SPtr _WorkerThreadExitWait;
        int _CancelThreadEventFd = -1;
        std::jthread _WorkerThread;
};

//
// This is the internal common base class for operations that are performed on a
// KAWIpcPipe derivation.
//
class KAWIpcPipeAsyncOperation : public KAsyncContextBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcPipeAsyncOperation);

    protected:
        void OnCancel() override ;
    
    public:
        KListEntry _ListEntry;      
};

//
// This class exposes the operations that can be performed on
// KAWIpcServerPipe and KAWIpcClientPipe such as send, receive,
// rundown, etc.
//
class KAWIpcPipe : public KAsyncServiceBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcPipe);
    public:
        class AsyncSendData;
        class AsyncReceiveData;
        friend AsyncSendData;
        friend AsyncReceiveData;

        //
        // This causes all operations that are outstanding on the pipe
        // to be cancelled.
        //
        ktl::StatusCode RundownAllOperations();

        //
        // This is a platform independent function that closes a socket
        // or pipe handle.
        //
        static void CloseSocketHandleFd(/* [in] */ SOCKETHANDLEFD SocketHandleFd);
        void SetSocketHandleFd(/* [in] */ SOCKETHANDLEFD SocketHandleFd) { _SocketHandleFd = SocketHandleFd; };
        SOCKETHANDLEFD GetSocketHandleFd() { return(_SocketHandleFd); };

        //
        // Send data on the pipe to the peer.
        //
        // Parameters:
        //
		//     For Linux, it is posible to send a file descriptor over
		//     the pipe. If IsFdData is TRUE then the contents of Data
		//     is an array of file descriptors.
		//
        //     Data contains the data to be sent to the peer.
        //
        //     BytesSent returns the number of bytes sent to the peer.
        //
        ktl::Awaitable<ktl::StatusCode> SendDataAsync(
            /* [in] */ bool IsFdData,
            /* [in] */ KBuffer& Data,
            /* [out] */ std::uint32_t& BytesSent,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext = nullptr
            );
		
        class AsyncSendData : public KAWIpcPipeAsyncOperation, public SystemThreadWorker<AsyncSendData>
        {
            K_FORCE_SHARED(AsyncSendData);
            friend KAWIpcPipe;
            friend SystemThreadWorker<AsyncSendData>;

            AsyncSendData(/* [in] */ KAWIpcPipe& Pipe, /* [in] */ SOCKETHANDLEFD SocketHandleFd);
            
            protected:
                void
                Execute() ;

                void
                OnStart()
                {
                    ktl::StatusCode status = SystemThreadWorker<AsyncSendData>::OnStartHook();
                    if (! ktl::status::succeeded(status))
                    {
                        Complete(status);
                    }
                }
                
                void
                OnReuse(
                    )  override ;

                void
                OnCancel(
                    )  override ;

            private:
                SOCKETHANDLEFD _SocketHandleFd;
                KAWIpcPipe::SPtr _Pipe;
                KBuffer::SPtr _Data;
                std::uint32_t* _BytesSent;
                bool _Cancelled;
				bool _SendFd;
        };
        
        ktl::StatusCode CreateAsyncSendData(
            /* [out] */ AsyncSendData::SPtr& Context
            );

        
        //
        // Receive data from the pipe to the peer.
        //
        // Parameters:
        //
		//     For Linux, it is posible to send a file descriptor over
		//     the pipe. If IsFdData is TRUE then the contents of Data
		//     is an array of file descriptors.
		//
        //     Data returns the data received from the peer. Note that
        //         Data must be allocated as the received data is
        //         copied into the contents of the KBuffer. 
        //
        //     BytesReceived returns the number of bytes received from the peer.
        //
        ktl::Awaitable<ktl::StatusCode> ReceiveDataAsync(
            /* [in] */ bool IsFdData,
            /* [in][out] */ KBuffer& Data,
            /* [out] */ std::uint32_t& BytesReceived,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext = nullptr
            );      
		
        class AsyncReceiveData : public KAWIpcPipeAsyncOperation, public SystemThreadWorker<AsyncReceiveData>
        {
            K_FORCE_SHARED(AsyncReceiveData);
            friend KAWIpcPipe;
            friend SystemThreadWorker<AsyncReceiveData>;

            AsyncReceiveData(/* [in] */ KAWIpcPipe& Pipe, /* [in] */ SOCKETHANDLEFD SocketHandleFd);
            
            public:
                void StartReceiveData(
                    /* [in][out] */ KBuffer& Data,
                    /* [out] */ std::uint32_t& BytesReceived,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CompletionCallback CallbackPtr
                );

            protected:
                void
                Execute();
                
                void
                OnStart()
                {
                    ktl::StatusCode status = SystemThreadWorker<AsyncReceiveData>::OnStartHook();
                    if (! ktl::status::succeeded(status))
                    {
                        Complete(status);
                    }
                }
                
                void
                OnReuse(
                    )  override ;

                void
                OnCancel(
                    )  override ;

            private:
                SOCKETHANDLEFD _SocketHandleFd;
                KAWIpcPipe::SPtr _Pipe;
                KBuffer::SPtr _Data;
                std::uint32_t* _BytesReceived;
                bool _Cancelled;
				bool _ReceiveFd;
        };
        
        ktl::StatusCode CreateAsyncReceiveData(
            /* [out] */ AsyncReceiveData::SPtr& Context);

    private:
        ktl::StatusCode AddOperation(
            /* [in] */ KAWIpcPipeAsyncOperation& Operation
            );

        ktl::StatusCode RemoveOperation(
            /* [in] */ KAWIpcPipeAsyncOperation& Operation
            );

    public:
        std::uint32_t _SendCount;
        std::uint32_t _ReceiveCount;
        
    protected:
        SOCKETHANDLEFD _SocketHandleFd;
    
    private:
        KNodeList<KAWIpcPipeAsyncOperation> _OperationsList;
        std::mutex _OperationsListLock;
        static const std::uint32_t _OperationLinkageOffset;
};

class KAWIpcServer;

//
// This class encapsulates the server side of a bidirectional "pipe" or "socket" between
// client and server and is used for negotiating the connection between
// client and server. On Linux it uses a domain socket while on windows
// it uses a named pipe. At this level the data passed is opaque; there
// is a higher level negotiation process in KAWIpcServerClientConnection. There is one of these
// instances per incoming client connection. An instance of this class is
// created for each incoming client connection and is created and
// started by KAWIpcServerPipeEndpoint and supplied to the user via the
// KAWIpcServer::IncomingClientConnection() method.
//
class KAWIpcServerPipe : public KAWIpcPipe
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcServerPipe);
    friend KAWIpcServerPipeEndpoint;
    
    public:
        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcServer& Server,
            /* [in] */ SOCKETHANDLEFD SocketHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::Awaitable<ktl::StatusCode> CloseAsync();

        KSharedPtr<KAWIpcServer> GetServer() { return(_Server); };
        
    protected:

        void OnServiceOpen() override ;
        void OnServiceClose() override ;
        void OnDeferredClosing() override ;

    private:

        //
        // Perform async work as a part of Open.
        // 
        ktl::Task OpenTask();
            
        //
        // Perform async work as a part of Close.
        //
        ktl::Task CloseTask();
        
    private:
        KSharedPtr<KAWIpcServer> _Server;
};

//
// This class encapsulates the client side of a bidirectional "pipe" or "socket" between
// client and server and is used for negotiating the connection between
// client and server. On Linux it uses a domain socket while on windows
// it uses a named pipe. At this level the data passed is opaque; there
// is a higher level negotiation process. This is created by the
// KAWIpcClient when it initiates a connection to the server and
// returned to the user in the KAWIpcClientServerConnetion after the
// KAWIpcClientServerConnection has successfully connected to the
// server.
//
class KAWIpcClient;
class KAWIpcClientPipe : public KAWIpcPipe
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcClientPipe);
    friend KAWIpcClient;

    KAWIpcClientPipe(/* [in] */ KAWIpcClient& Client);
    
    public:
        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ std::uint64_t SocketAddress,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::Awaitable<ktl::StatusCode> CloseAsync();

        ktl::Awaitable<ktl::StatusCode> ConnectToServerAsync(
            /* [in] */ std::uint64_t SocketAddress,
            /* [out] */ SOCKETHANDLEFD& SocketHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
            );

        SOCKETHANDLEFD GetSocketHandleFd() { return(_SocketHandleFd); };
        
        class AsyncConnectToServer : public KAsyncContextBase, public SystemThreadWorker<AsyncConnectToServer>
        {
            K_FORCE_SHARED(AsyncConnectToServer);
            friend KAWIpcClientPipe;
            friend SystemThreadWorker<AsyncConnectToServer>;

            public:
                AsyncConnectToServer(/* [in] */ KAWIpcClientPipe& Pipe);
                
            protected:
                void
                Execute() ;
                
                void
                OnStart(
                    )
                {
                    ktl::StatusCode status = SystemThreadWorker<AsyncConnectToServer>::OnStartHook();
                    if (! ktl::status::succeeded(status))
                    {
                        Complete(status);
                    }
                }

                void
                OnReuse(
                    )  override ;

                void
                OnCancel(
                    )  override ;

            private:
                std::uint64_t _SocketAddress;
                SOCKETHANDLEFD* _SocketHandleFd;
                KAWIpcClientPipe::SPtr _Pipe;
                bool _Cancelled;
        };
        
        ktl::StatusCode CreateAsyncConnectToServer(
            /* [out] */ AsyncConnectToServer::SPtr& Context
            );
        
        
    protected:
        void OnServiceOpen() override ;
        void OnServiceClose() override ;
        void OnDeferredClosing() override ;

    private:

        //
        // Perform async work as a part of Open.
        // 
        ktl::Task OpenTask();
            
        //
        // Perform async work as a part of Close.
        //
        ktl::Task CloseTask();
        
    private:
        std::uint64_t _SocketAddress;
        KSharedPtr<KAWIpcClient> _Client;
};


//*********************************************************************
// Server specific
//*********************************************************************
//
// This class represents a client connection incoming to the server. It
// is created by the KAWIpcServerPipeEndpoint when it accepts a new
// incoming client.
//
// This class has the main responsibility for managing the connection
// with the client and includes the following activities:
//
// * Negotiating with the client and creating the client specific
//   resources needed.
// * Dead client process detection and client resource rundown
//
// This class may be overriden by an application and if so then the
// base classes must be called.
//
class KAWIpcServerClientConnection : public KAsyncServiceBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcServerClientConnection);
    friend KAWIpcServer;

    public:
        virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcServerPipe& ServerPipe,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        virtual ktl::Awaitable<ktl::StatusCode> CloseAsync();

        void SetServerPipe(/* [in] */ KAWIpcServerPipe& ServerPipe)
        {
            _ServerPipe = &ServerPipe;
        };

        KAWIpcServerPipe::SPtr GetServerPipe(){ return(_ServerPipe); };
        
    protected:          
        void OnServiceOpen() override ;
        void OnServiceClose() override ;

    private:
        //
        // Perform async work as a part of Open.
        // 
        ktl::Task OpenTask();

        //
        // Perform async work as a part of Close.
        //
        ktl::Task CloseTask();      
        
    private:
        KListEntry _ListEntry;
        KAWIpcServerPipe::SPtr _ServerPipe;

};

//
// This class represents a pipe server that listens for incoming pipe
// connections and services them. It may be overridden by the
// application.
//
class KAWIpcServer : public KAsyncServiceBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcServer);
    friend KAWIpcServerPipeEndpoint;
    
    public:
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcServer::SPtr& Context
            );

        //
        // Start up the server and listener
        //
        // Parameters:
        //
        //     SocketAddress is a unique number that represents the
        //         well-known socket endpoint to which clients connect.
        virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ std::uint64_t SocketAddress,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        virtual ktl::Awaitable<ktl::StatusCode> CloseAsync();

        //
        // Shutdown a specific incoming client connection
        //
        // Parameters:
        //
        //     Connection is the specific client connection
        //  
        ktl::Awaitable<ktl::StatusCode> ShutdownServerClientConnection(
            /* [in] */ KAWIpcServerClientConnection& Connection,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
            );

        //
        // Create a new KAWIpcServerClientConnection
        //
        ktl::StatusCode CreateServerClientConnection(
            /* [out] */ KSharedPtr<KAWIpcServerClientConnection>& Context
        );
        
    protected:
        void OnServiceOpen() override ;
        void OnServiceClose() override ;

        //
        // OnIncomingConnection() is called whenever a client connects
        // to the server endpoint. Derived classes may perform
        // negotiation and initialization.
        //
        virtual ktl::Awaitable<ktl::StatusCode> OnIncomingConnection(
            /* [in] */ KAWIpcServerPipe& Pipe,
            /* [out] */ KAWIpcServerClientConnection::SPtr& PerClientConnection
            );
                
    private:
        ktl::Task OpenTask();
        ktl::Task CloseTask();
                
        ktl::StatusCode CreateServerPipeEndpoint(
            /* [out] */ KAWIpcServerPipeEndpoint::SPtr& Context
        );

        void AddServerClientConnection(
            /* [in] */ KAWIpcServerClientConnection& Connection
            );
        
        ktl::StatusCode RemoveServerClientConnection(
            /* [in] */ KAWIpcServerClientConnection& Connection
            );

        ktl::Awaitable<void> RundownAllServerClientConnections();

    private:
        std::uint64_t _SocketAddress;
        KAWIpcServerPipeEndpoint::SPtr _PipeEndpoint;

        static const std::uint32_t _ConnectionLinkageOffset;
        KNodeList<KAWIpcServerClientConnection> _ConnectionsList;
        std::mutex _ConnectionsListLock;
};


//*********************************************************************
// Client Pipe specific
//*********************************************************************

//
// This class represents a client connection incoming to the server on
// the client side. This class may be derived from so that the user of
// the class can keep their own data structures along side it.
//
class KAWIpcClientServerConnection : public KAsyncServiceBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcClientServerConnection);
    friend KAWIpcClient;

    public:
        virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcClientPipe& ClientPipe,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        virtual ktl::Awaitable<ktl::StatusCode> CloseAsync();

        KAWIpcClientPipe::SPtr GetClientPipe(){ return(_ClientPipe.RawPtr()); };
        
    protected:          
        void OnServiceOpen() override ;
        void OnServiceClose() override ;

    private:
        //
        // Perform async work as a part of Open.
        // 
        ktl::Task OpenTask();

        //
        // Perform async work as a part of Close.
        //
        ktl::Task CloseTask();      
        
    private:
        KListEntry _ListEntry;
        KAWIpcClientPipe::SPtr _ClientPipe;
};


class KAWIpcClient : public KAsyncServiceBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcClient);

    public:
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcClient::SPtr& Context
            );

        
        virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        virtual ktl::Awaitable<ktl::StatusCode> CloseAsync();

        ktl::StatusCode CreateClientServerConnection(
            /* [out] */ KSharedPtr<KAWIpcClientServerConnection>& Context
        );
                
        ktl::Awaitable<ktl::StatusCode> ConnectPipe(
            /* [in] */ std::uint64_t SocketAddress,
            /* [in] */ KAWIpcClientServerConnection& Connection,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
            );                                           
                                             
        ktl::Awaitable<ktl::StatusCode> DisconnectPipe(
            /* [in] */ KAWIpcClientServerConnection& Connection,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
            );                                           
                                             
    protected:          
        void OnServiceOpen() override ;
        void OnServiceClose() override ;

    private:
        ktl::Task OpenTask();
        ktl::Task CloseTask();

        ktl::StatusCode CreateClientPipe(
            /* [out] */ KAWIpcClientPipe::SPtr& Context
        );

        ktl::Awaitable<ktl::StatusCode> DisconnectPipeInternal(
            /* [in] */ KAWIpcClientServerConnection& Connection,
            /* [in] */ bool RemoveFromList,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
            );
        
        void AddClientServerConnection(
            /* [in] */ KAWIpcClientServerConnection& Connection
            );
        
        ktl::StatusCode RemoveClientServerConnection(
            /* [in] */ KAWIpcClientServerConnection& Connection
            );

        ktl::Awaitable<void> RundownAllClientServerConnections(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr
            );
        
        
    private:
        static const std::uint32_t _ConnectionLinkageOffset;
        KNodeList<KAWIpcClientServerConnection> _ConnectionsList;
        std::mutex _ConnectionsListLock;

};


//*********************************************************************
// Heap and list managements
//*********************************************************************

//
// This class is a page aligned heap that is implemented over a
// KAWIpcSharedMemory object. It provides an async allocator function
// that provides KIoBuffer objects for use in passing buffers. This is
// used only in the client.
//
class KAWIpcKIoBufferElement;
class KAWIpcPageAlignedHeap : public KAsyncServiceBase
{
    friend KAWIpcKIoBufferElement;
    
    K_FORCE_SHARED(KAWIpcPageAlignedHeap);

    KAWIpcPageAlignedHeap(
        /* [in] */ KAWIpcSharedMemory& SharedMemory
        );
    
    public:        
        //
        // Note that it is never guaranteed that the KIoBuffer will be
        // allocated as a single contiguous KIoBufferElement.
        //
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [in] */ KAWIpcSharedMemory& SharedMemory,
            /* [out] */ KAWIpcPageAlignedHeap::SPtr& Context
        );

        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::Awaitable<ktl::StatusCode> CloseAsync();

        //
        // Size must be 4K aligned
        //
        ktl::Awaitable<ktl::StatusCode> AllocateAsync(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBuffer::SPtr& IoBuffer
        );

        ktl::Awaitable<ktl::StatusCode> AllocateAsync(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBufferElement::SPtr& IoBuffer
        );

        //
        // Size must be on a 4K boundary
        //
        ktl::StatusCode Allocate(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [out] */ std::uint32_t& RemainingQuanta
        );

        ktl::StatusCode Allocate(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [out] */ std::uint32_t& RemainingQuanta
        );
        
        inline KAWIpcSharedMemory::SPtr GetSharedMemory()
        {
            return(_SharedMemory);
        }
        
        //
        // Note that this must be called before the
        // KAWIpcPageAlignedHeap service is started
        //
        std::uint32_t ReduceMaximumAllocationPossible(/* [in] */ std::uint32_t Reduction) { KInvariant(! IsOpen()); _MaximumAllocationPossible -= Reduction; };
        std::uint32_t GetMaximumAllocationPossible() { return(_MaximumAllocationPossible); };
        std::uint32_t GetFreeAllocation();
        std::int32_t GetNumberAllocations() { return(_NumberAllocations); };
        
        static const std::uint32_t FourKB = 0x1000;             // Handy to know how much 4KB
        static const std::uint32_t FourKBInBits = 1;
        static const std::uint32_t SixtyFourKB = 16 * FourKB;   // Handy to know how much 64KB
        static const std::uint32_t SixtyFourKBInBits = 16;
        
    protected:
        void OnServiceOpen() override ;
        void OnDeferredClosing() override ;
        void OnServiceClose() override ;

    private:
        Task ShutdownQuotaGate();
        
        void Free(
            /* [in] */ std::uint32_t Size,
            /* [in] */ void* AllocationPtr
          );

        ktl::Task OpenTask();
        ktl::Task CloseTask();

    private:
        KAWIpcSharedMemory::SPtr _SharedMemory;
        std::uint32_t _MaximumAllocationPossible;
        KCoQuotaGate::SPtr _QuotaGate;
        std::atomic<std::int32_t> _NumberAllocations;

        std::mutex _Lock;
        KAllocationBitmap::SPtr _Bitmap;

        std::uint32_t _NumberFreeElements;
        KNodeList<KAWIpcKIoBufferElement> _FreeIoBufferElements;
};

//
// This class is a derivation of KIoBufferElement that represents a page
// aligned allocation within a KAWIpcPageAlignedHeap. It is for both
// the client side and the server side although with slightly different
// semantics.
//
class KAWIpcKIoBufferElement : public KIoBufferElement
{
    K_FORCE_SHARED(KAWIpcKIoBufferElement);
    friend KAWIpcPageAlignedHeap;

    public:
        static ktl::StatusCode Create(
            /* [in] */ KAWIpcPageAlignedHeap& Heap,
            /* [in] */ void* Buffer,
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBufferElement::SPtr& Context
        );

        std::uint32_t GetSharedMemoryOffset();

    protected:
        //
        // This is called when the reference count on this object
        // reaches zero. It allows for divorcing the freeing of the
        // underlying memory from processing that occurs when refcount
        // reaches zero.
        //
        void OnDelete();

    private:
        KAWIpcKIoBufferElement(
            /* [in] */ KAWIpcPageAlignedHeap& Heap,
            /* [in] */ void* Buffer,
            /* [in] */ std::uint32_t Size
            );

        
    private:
        KAWIpcPageAlignedHeap::SPtr _Heap;
        KListLink _FreeListEntry;
        bool _ReleaseActivity;
};


//*********************************************************************
// IPC Specific
//*********************************************************************

//
// This is the header for each message being passed and has the control
// structures needed for being maintained on the LIFO (free) list and
// also on the consumer/producer (CP) ring. Each message includes an OwnerId 
// which identifies which user of the IPC mechanism "owns" the message.
// The "owner" of the message is typically the one that places it on
// the ring. The OwnerId is
// useful when an owner crashes as that allows for cleanup of the
// OwnerId resources. Note that all OwnerId have the highest bit set so
// that they can be distinguished from offsets as the OwnerId is also
// used as a type of spinlock.
//
struct KAWIpcMessage 
{
    std::uint32_t Next;
    std::uint32_t Blink;
    std::int32_t OwnerId;
    std::uint32_t SizeIncludingHeader;
    std::byte Data[1];
};

//
// This represents a single linked list that uses LIFO operation. One
// use is for the request free list and is available to the server and
// all clients. The server will call CreateAndInitialize and the shared
// memory will be formatted into a set of free lists depending upon the
// size of the requests.  The client will call Create which will create
// an object that will connect with the list already created on top of
// the shared memory.
//
class KAWIpcLIFOList : public KObject<KAWIpcLIFOList>, public KShared<KAWIpcLIFOList>
{
    K_FORCE_SHARED(KAWIpcLIFOList);

    KAWIpcLIFOList(
        /* [in] */ KAWIpcSharedMemory& SharedMemory,
        /* [in] */ bool Initialize
    );
    
    //
    // TODO: This can be enhanced with per client caches, processor
    //       affinitized lists and lookasides
    //
    public:
        //
        // This will create a new list on top of the shared memory
        // section and break up the shared memory into smaller requests
        //
        static ktl::StatusCode CreateAndInitialize(
            /* [in] */ KAWIpcSharedMemory& SharedMemory,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcLIFOList::SPtr& Context
        );

        //
        // This will create an object that will access an already
        // created list on the shared memory
        //
        static ktl::StatusCode Create(
            /* [in] */ KAWIpcSharedMemory& SharedMemory,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcLIFOList::SPtr& Context
        );
        
        KAWIpcMessage* Remove(/* [in] */ std::uint32_t Size);
        void Add(/* [in] */ KAWIpcMessage& Message);

        std::uint32_t GetCount64() { return(_Count64); };
        std::uint32_t GetCount1024() { return(_Count1024); };
        std::uint32_t GetCount4096() { return(_Count4096); };
        std::uint32_t GetCount64k() { return(_Count64K); };
        
    private:
        static const std::uint32_t OneKb = 1024;
        static const std::uint32_t FourKb = 4 * 1024;
        static const std::uint32_t SixtyFourKb = 64 * 1024;
        static const std::uint32_t OneMb = 1024 * 1024;
        static const std::uint32_t SixtyFour = 64;
        
        //
        // TODO: This can be enhanced to allow chaining of multiple
        //       shared memory sections as a way to shrink and grow the list
        //
        // This is the list header that is maintained in front of the
        // shared memory section.
        //
        typedef union
        {
            std::uint32_t Head;
            std::int32_t OwnerId;
        } SingleListHead;
        
        // TODO: Figure out the right sizes
        typedef struct 
        {
            SingleListHead Head64;
            std::uint32_t Offset64;
            SingleListHead Head1024;
            std::uint32_t Offset1024;
            SingleListHead Head4096;
            std::uint32_t Offset4096;
            SingleListHead Head64K;
            std::uint32_t Offset64K;
            std::int32_t OnListCount;
        } ListHeads;
        
    private:
        bool _IsCreator;
        KAWIpcSharedMemory::SPtr _SharedMemory;
        std::uint32_t* _ListHead64;
        std::uint32_t* _ListHead1024;
        std::uint32_t* _ListHead4096;
        std::uint32_t* _ListHead64K;
        std::int32_t* _OnListCountPtr;
        std::uint32_t _Count64;
        std::uint32_t _Count1024;
        std::uint32_t _Count4096;
        std::uint32_t _Count64K;
};

class KAWIpcMessageAllocator : public KAsyncServiceBase
{
    K_FORCE_SHARED(KAWIpcMessageAllocator);

    public:
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcMessageAllocator::SPtr& Context
        );

        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcLIFOList& Lifo,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::Awaitable<ktl::StatusCode> CloseAsync();
        
        ktl::Awaitable<ktl::StatusCode> AllocateAsync(
            /* [in] */ std::uint32_t Size,
            /* [out] */ KAWIpcMessage*& Message
            );

        void Free(
            /* [in] */ KAWIpcMessage* Message
            );
        
    protected:          
        void OnServiceOpen() override ;
        void OnDeferredClosing() override ;
        void OnServiceClose() override ;

    private:
        ktl::Task OpenTask();
        ktl::Task CloseTask();

    private:
        KAWIpcLIFOList::SPtr _Lifo;
        bool _IsCancelled;
};

//
// This represents a logical queue of messages in shared memory. 
//
class KAWIpcRing : public KObject<KAWIpcRing>, public KShared<KAWIpcRing>
{
    K_FORCE_SHARED(KAWIpcRing);

    KAWIpcRing(
        /* [in] */ std::int32_t OwnerId,
        /* [in] */ KAWIpcSharedMemory& RingSharedMemory,
        /* [in] */ KAWIpcSharedMemory& MessageSharedMemory,
        /* [in] */ bool Initialize
        );
    
    public:
        static ktl::StatusCode CreateAndInitialize(
            /* [in] */ std::int32_t OwnerId,
            /* [in] */ KAWIpcSharedMemory& RingSharedMemory,
            /* [in] */ KAWIpcSharedMemory& MessageSharedMemory,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcRing::SPtr& Context
            );

        static ktl::StatusCode Create(
            /* [in] */ std::int32_t OwnerId,
            /* [in] */ KAWIpcSharedMemory& RingSharedMemory,
            /* [in] */ KAWIpcSharedMemory& MessageSharedMemory,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcRing::SPtr& Context
            );

        ktl::StatusCode Enqueue(
            /* [in] */ KAWIpcMessage* Message,
            /* [out] */ bool& WasEmpty
            );

        ktl::StatusCode Dequeue(
            /* [out] */ KAWIpcMessage*& Message
            );

        bool IsEmpty() { return(IsEmpty(_Ring->PC)); };
            
        void BreakOwner(
            /* [in] */ std::int32_t OwnerId
        );

        ktl::StatusCode ClearByOwnerId(
            /* [in] */ std::int32_t OwnerId
        );      
        
        ktl::StatusCode LockInternal(
            /* [in] */ std::int32_t OwnerId
            );

        inline ktl::StatusCode Lock() { ktl::StatusCode status = LockInternal(_OwnerId); return(status); };
        ktl::StatusCode LockForClose();
        inline bool IsLockedForClose() { return std::atomic_ref(_Ring->LockedForClose).load() != 0; }

        inline void Unlock(
            )
        {
            std::int32_t expected = _OwnerId;
            KInvariant(std::atomic_ref(_Ring->Lock).compare_exchange_strong(expected, 0));
        };

        std::uint32_t GetNumberEntries() { return(_Ring->NumberEntries); };

        void SetWaitingForEvent() {_Ring->WaitingForEvent = 1; };
    private:
        //
        // RingHead structure lives at the front of the shared memory.
        // It is composed of the RingHead with the OwnerId and producer
        // and consumer offsets followed by the ring itself. The ring
        // itself is composed of a circular buffer of offsets. Those
        // offset are relative to the KAWIpcSharedMemory for the
        // associated KAWIpcLIFOList.
        //
        // Ring Empty is when P = C + 1
        // Ring Full is when P == C
        //
        typedef union 
        {
            volatile std::uint64_t PAndC;
            struct
            {
                volatile std::uint32_t P;
                volatile std::uint32_t C;
            } a;
        } PANDC;
        
        typedef struct
        {
            PANDC PC;
            std::int32_t Lock;
            volatile std::int32_t WaitingForEvent;
            std::int32_t LockedForClose;
            std::uint32_t NumberEntries;
            std::uint32_t Data[1];        // 1018 in first block, 1024 in others
        } RingHead;

        
    private:
        
        inline bool IsEmpty(
            /* [in] */ PANDC& PC
            )
        {
            return((PC.a.P == (PC.a.C + 1)) ||
                ((PC.a.P == 0) && (PC.a.C == _NumberEntries)));
        };

        inline std::uint32_t Advance(
            /* [in] */ std::uint32_t OldOffset
            )
        {
            if (OldOffset == _NumberEntries)
            {
                return(0);
            }
            return(OldOffset+1);
        };

    private:
        bool _IsCreator;
        KAWIpcSharedMemory::SPtr _RingSharedMemory;
        KAWIpcSharedMemory::SPtr _MessageSharedMemory;
        RingHead* _Ring;
        std::int32_t _OwnerId;
        std::uint32_t _NumberEntries;
        static const std::int32_t _ClosedOwnerId = -1;
};


//
// An instance of this class is associated with a set of IPC message
// queues and is used by the consumer of those queues. The service is
// started at the beginning of the lifecyle of the component and will
// create an async for each queue and each async will wait for the
// its queue to have a message and then dispatch the message
// to a delegate. The asyncs do not ever complete until cancelled which
// is done when the KAWIpcQueueConsumer serviice is closed. Typically
// there will be a single async and queue for each core.
//
class KAWIpcRingConsumer : public KAsyncServiceBase
{
    K_FORCE_SHARED(KAWIpcRingConsumer);
    
    public:
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcRingConsumer::SPtr& Context
        );

        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcRing& Ring,
            /* [in] */ EVENTHANDLEFD EventHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::Awaitable<ktl::StatusCode> CloseAsync();
        
        ktl::Awaitable<ktl::StatusCode> ConsumeAsync(
            /* [out] */ KAWIpcMessage*& Message
            );

        ktl::StatusCode LockForClose() { return(_Ring->LockForClose()); };
        bool IsLockedForClose() { return(_Ring->IsLockedForClose()); };
        bool IsEmpty() { return(_Ring->IsEmpty()); };
        
    protected:          
        void OnServiceOpen() override ;
        void OnDeferredClosing() override ;
        void OnServiceClose() override ;

    private:
        ktl::Task OpenTask();
        ktl::Task CloseTask();

    private:
        KAWIpcRing::SPtr _Ring;
        EVENTHANDLEFD _EventHandleFd;
        KAWIpcEventWaiter::SPtr _EventWaiter;
};

//
// This class is used to send generated message via the appropriate
// queue
//
class KAWIpcRingProducer : public KAsyncServiceBase
{
    K_FORCE_SHARED_WITH_INHERITANCE(KAWIpcRingProducer);
    
    public:
        static ktl::StatusCode Create(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocatorTag,
            /* [out] */ KAWIpcRingProducer::SPtr& Context
        );
        
        ktl::Awaitable<ktl::StatusCode> OpenAsync(
            /* [in] */ KAWIpcRing& Ring,
            /* [in] */ EVENTHANDLEFD EventHandleFd,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = nullptr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::Awaitable<ktl::StatusCode> CloseAsync();
        
        ktl::Awaitable<ktl::StatusCode> ProduceAsync(
            /* [in] */ KAWIpcMessage* Message
        );

    protected:          
        void OnServiceOpen() override ;
        void OnDeferredClosing() override ;
        void OnServiceClose() override ;

    private:
        ktl::Task OpenTask();
        ktl::Task CloseTask();

    private:
        KAWIpcRing::SPtr _Ring;
        EVENTHANDLEFD _EventHandleFd;
        KAWIpcEventKicker::SPtr _EventKicker;
        KTimer::SPtr _ThrottleTimer;
        bool _IsCancelled;
};

#define PtrToActivityId(x) ((KActivityId)((std::uint64_t)(x)))


#endif // defined(K_UseResumable)
