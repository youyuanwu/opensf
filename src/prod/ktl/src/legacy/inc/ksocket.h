/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    ksocket.h

    Description:
      Kernel Tempate Library (KTL): KSocket

      Defines generic duplex socket abstraction for use with TCP and UDP.

    History:
      raymcc          2-May-2011         Initial draft

--*/

#pragma once



// Perf counters & trackers
//
extern ULONGLONG __KSocket_BytesWritten;
extern ULONGLONG __KSocket_BytesRead;
extern ULONGLONG __KSocket_Writes;
extern ULONGLONG __KSocket_Reads;
extern LONG      __KSocket_SocketObjects;
extern LONG      __KSocket_SocketCount;
extern LONG      __KSocket_AddressCount;
extern LONG      __KSocket_AddressObjects;
extern LONG      __KSocket_WriteFailures;
extern LONG      __KSocket_ReadFailures;
extern LONG      __KSocket_ConnectFailures;
extern LONG      __KSocket_PendingOperations;
extern LONG      __KSocket_PendingReads;
extern LONG      __KSocket_PendingWrites;
extern LONG      __KSocket_PendingAccepts;
extern LONG      __KSocket_Shutdown;
extern LONG      __KSocket_ShutdownPhase;
extern LONG      __KSocket_Accepts;
extern LONG      __KSocket_AcceptFailures;
extern LONG      __KSocket_Connects;
extern LONG      __KSocket_Closes;
extern LONG      __KSocket_OpNumber;

extern LONG      __KSocket_Version;
extern LONG      __KSocket_LastWriteError;

typedef enum { eSocketEventCreate, eSocketEventDestruct, eSocketEventClose } KSocketEventType;
typedef KDelegate<VOID(ISocket::SPtr, KSocketEventType)> SocketEvent;



// Non-class helper
//
NTSTATUS
KSocket_EnumLocalAddresses(
    __in KAllocator* Alloc,
    __inout KArray<SOCKADDR_STORAGE>& Addresses
    );

///////////////////////////////////////////////////////////////////////////////
//
//  User-mode implementation (Winsock)
//
//



struct KTL_SOCKET_OVERLAPPED : OVERLAPPED
{
    enum { eNull = 0, eTypeAccept = 1, eTypeConnect = 2, eTypeRead = 3, eTypeWrite = 4 };

    ULONG _KtlObjectType;
    PVOID _KtlObject;
    PVOID _UserData;

    KTL_SOCKET_OVERLAPPED()
    {
        _KtlObjectType = eNull;
        _KtlObject = nullptr;
        _UserData = nullptr;
    }
};

class KUmNetAddress : public INetAddress
{
    K_FORCE_SHARED(KUmNetAddress);
    friend class KUmBindAddressOp;
    friend class KUmSocketAcceptOp;
    friend class KUmSocketConnectOp;
    friend class KUmTcpTransport;

public:
    typedef KSharedPtr<KUmNetAddress> SPtr;

    USHORT
    GetPort()
    {
        return _Port;
    }

    ULONG GetFormat()
    {
        return _SocketAddress.ss_family == AF_INET ? eWinsock_IPv4 : eWinsock_IPv6;
    }

    PSOCKADDR
    Get()
    {
        return PSOCKADDR(&_SocketAddress);
    }

    size_t
    Size() override
    {
        return sizeof(SOCKADDR_STORAGE);
    }

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _UserData;
    }

    virtual NTSTATUS ToStringW(__out_ecount(len) PWSTR buf, __inout ULONG & len) const;

    virtual NTSTATUS ToStringA(__out_ecount(len) PSTR buf, __inout ULONG & len) const;

private:
    KUmNetAddress(SOCKADDR_STORAGE const* rawAddress);

    USHORT              _Port;
    KWString            _StringAddress;
    SOCKADDR_STORAGE    _SocketAddress;
    PVOID               _UserData;
};


//
//  KUmBindAddressOp
//
//  Used to create INetAddress objects from a port+string-based address (host name or IP).
//
class KUmBindAddressOp : public IBindAddressOp
{
    friend class KUmTcpTransport;
    K_FORCE_SHARED(KUmBindAddressOp);

public:
    typedef KSharedPtr<KUmBindAddressOp> SPtr;

    virtual NTSTATUS
    StartBind(
        __in PWSTR  StringAddress,
        __in USHORT Port,
        __in_opt    KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt    KAsyncContextBase* const ParentContext = nullptr
        );

    virtual NTSTATUS
    StartBind(
        __in PWSTR  StringAddress,
        __in ADDRESS_FAMILY addressFamily,
        __in USHORT Port,
        __in_opt    KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt    KAsyncContextBase* const ParentContext = nullptr
        );

    virtual NTSTATUS
    StartBind(
        _In_ PWSTR  StringAddress,
        ADDRESS_FAMILY addressFamily,
        USHORT Port,
        PCWSTR sspiTarget,
        _In_opt_ KAsyncContextBase::CompletionCallback Callback = 0,
        _In_opt_ KAsyncContextBase* const ParentContext = nullptr);

    VOID
    OnStart();

    PVOID
    GetUserData()
    {
        return _UserData;
    }

    VOID
    SetUserData(
        /* [in] */ PVOID Ptr
        )
    {
        _UserData = Ptr;
    }

    INetAddress::SPtr const & GetAddress() { return _address; }

private:

    KUmBindAddressOp(
        __in KAllocator& Alloc
        );

private:
    KAllocator*         _Allocator;
    KUmNetAddress::SPtr _umAddress;
    INetAddress::SPtr _address;
    KWString            _StringAddress;
    ADDRESS_FAMILY _addressFamily;
    USHORT              _Port;
    LPVOID              _UserData;
};


class KUmSocket;


class KUmSocketWriteOp : public ISocketWriteOp
{
    friend class KUmSocket;
    friend class KUmTcpTransport;

public:
    typedef KSharedPtr<KUmSocketWriteOp> SPtr;

    // StartWrite
    //
    // Begins an asynchronous write to the underlying stream socket.
    //
    // Parameters:
    //      BufferCount         The number of buffers to be transmitted
    //      Buffers             A pointer to an array of KMemRef structs.
    //                          The _Param field of each struct must be set
    //                          to the number of bytes to be transmitted for that block.
    //                          This is because the blocks are likely to be allocated in page-sized chunks
    //                          and reused for various sends/receives, and the _Size field would be needed to reflect
    //                          the allocated size.
    //      Priority            The priority of the outgoing transmission.  Writes with a lower priority are
    //                          queued behind writes of higher priority.
    //      Callback            The async completion callback.
    //      ParentContext       The parent context, if any
    //
    //  Return value:
    //      STATUS_PENDING                  If successful.
    //      STATUS_INSUFFICIENT_RESOURCES   If insufficient memory to send the buffer.
    //      STATUS_INTERNAL_ERROR
    //
    virtual NTSTATUS
    StartWrite(
        __in       ULONG BufferCount,
        __in       KMemRef* Buffers,
        __in       ULONG Priority,
        __in_opt   KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt   KAsyncContextBase* const ParentContext = nullptr
        );


    VOID
    OnStart();

    ULONG
    BytesTransferred()
    {
        return _BytesTransferred;
    }


    ULONG
    BytesToTransfer()
    {
        return _BytesToTransfer;
    }

    KSharedPtr<ISocket>
    GetSocket();

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _Olap._UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _Olap._UserData;
    }

private:
    // Private functions

    KUmSocketWriteOp(
        __in KSharedPtr<KUmSocket> Socket,
        __in KAllocator& Alloc
        );

   ~KUmSocketWriteOp();

    VOID
    IOCP_Completion(
        __in ULONG Status,
        __in ULONG BytesTransferred
        );



private:
    // Data members

    KSharedPtr<KUmSocket>   _Socket;
    KAllocator             *_Allocator;
    ULONG                   _Priority;
    KArray<WSABUF>          _Buffers;
    ULONG                   _BytesToTransfer;
    ULONG                   _BytesTransferred;
    KSpinLock               _SocketLock;
    KTL_SOCKET_OVERLAPPED   _Olap;
};



// KUmSocketReadOp
//
// Implements a read operation from a stream-oriented socket.
//
class KUmSocketReadOp : public ISocketReadOp
{
    friend class KUmSocket;
    friend class KUmTcpTransport;

public:
    typedef KSharedPtr<KUmSocketReadOp> SPtr;

    // StartRead
    //
    // Begins an asynchronous write to the underlying socket.
    //
    // Parameters:
    //      BufferCount         The number of buffers available to receive input
    //      Buffers             A pointer to an array of KMemRef structs.
    //                          The _Size field of each struct must be set
    //                          to the number of bytes available in that block. _Param is ignored on input.
    //      Callback            The async completion callback.
    //      ParentContext       The parent context, if any
    //
    //  Return value:
    //      STATUS_PENDING                  If successful.
    //      STATUS_INSUFFICIENT_RESOURCES   If insufficient memory to send the buffer.
    //      STATUS_INTERNAL_ERROR
    //
    virtual NTSTATUS
    StartRead(
        __in       ULONG BufferCount,
        __in       KMemRef* Buffers,
        __in       ULONG Flags,
        __in_opt   KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt   KAsyncContextBase* const ParentContext = nullptr
        );

    VOID
    OnStart();

    ULONG
    BytesTransferred()
    {
        return _BytesTransferred;
    }

    ULONG
    BytesToTransfer()
    {
        return _BytesToTransfer;
    }

    KSharedPtr<ISocket>
    GetSocket();

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _Olap._UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _Olap._UserData;
    }

private:
    // Private functions

    KUmSocketReadOp(
        __in KSharedPtr<KUmSocket> Socket,
        __in KAllocator& Alloc
        );

   ~KUmSocketReadOp();

    VOID
    IOCP_Completion(
        __in ULONG Status,
        __in ULONG BytesTransferred
        );



private:
    // Data members

    KSharedPtr<KUmSocket>   _Socket;
    KAllocator             *_Allocator;
    KArray<WSABUF>          _Buffers;
    ULONG                   _BytesAvailable;
    ULONG                   _BytesTransferred;
    ULONG                   _BytesToTransfer;
    KTL_SOCKET_OVERLAPPED   _Olap;
    ULONG                   _flags;
	DWORD					_dwFlagsTemp;
};

//
//  KUmSocketAcceptOp
//
class KUmSocketAcceptOp : public ISocketAcceptOp
{
    friend class KUmSocketListener;

public:
    typedef KSharedPtr<KUmSocketAcceptOp> SPtr;

    virtual NTSTATUS
    StartAccept(
        __in_opt  KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt  KAsyncContextBase* const ParentContext = nullptr
        )
        {
            Start(ParentContext, Callback);
            return STATUS_PENDING;
        }


    virtual VOID
    OnStart();

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _Olap._UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _Olap._UserData;
    }

    virtual KSharedPtr<ISocket>
    GetSocket()
    {
        return _Socket;
    }

    VOID
    IOCP_Completion(
        __in ULONG Status
        );

    VOID OnReuse();

private:
    KUmSocketAcceptOp(
        __in SOCKET Listener,
        __in ADDRESS_FAMILY AddressFamily,
        __in KAllocator& Alloc
        );

   ~KUmSocketAcceptOp();

   void SetSocketAddresses(ISocket & socket);

private:
    static ULONG _gs_AcceptCount;

    ISocket::SPtr _Socket;
    ADDRESS_FAMILY _AddressFamily;
    SOCKET        _NewSocket;
    SOCKET        _ListenSocket;
    UCHAR _acceptContext[(sizeof(SOCKADDR_STORAGE) + 16)*2];
    KTL_SOCKET_OVERLAPPED   _Olap;
    KAllocator*   _Allocator;
    PVOID         _IoRegistrationContext;
};


//
//  KUmSocketListenOp
//
class KUmSocketListenOp : public ISocketListenOp
{
    friend class KUmSocketListener;

public:
    typedef KSharedPtr<KUmSocketListenOp> SPtr;

    virtual NTSTATUS
    StartListen(
        __in_opt  KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt  KAsyncContextBase* const ParentContext = nullptr
        )
        {
            Start(ParentContext, Callback);
            return STATUS_PENDING;
        }


    virtual VOID
    OnStart();

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _UserData;
    }

    VOID
    OnReuse()
    {
    }

private:
    KUmSocketListenOp(
        __in SOCKET Listener,
        __in KAllocator& Alloc
        );

   ~KUmSocketListenOp();

private:
    KAllocator*   _Allocator;
    PVOID         _UserData;
};


//
//  KUmSocket
//
class KUmSocket : public ISocket
{
    friend class KUmSocketAcceptOp;
    friend class KUmSocketConnectOp;

public:
    typedef KSharedPtr<KUmSocket> SPtr;

    virtual VOID
    Close();

    virtual NTSTATUS
    CreateReadOp(
        __out ISocketReadOp::SPtr& NewOp
        );

    virtual NTSTATUS
    CreateWriteOp(
        __out ISocketWriteOp::SPtr& NewOp
        );

    virtual ULONG
    GetMaxMessageSize()
    {
        return 0x4000;
    }

    virtual NTSTATUS
    GetLocalAddress(
        __out INetAddress::SPtr& Addr
        );

    virtual NTSTATUS
    GetRemoteAddress(
        __out INetAddress::SPtr& Addr
        );

    virtual ULONG
    PendingOps()
    {
        return 0;
    }

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _UserData;
    }


    BOOLEAN
    Ok()
    {
        return _Socket != INVALID_SOCKET? TRUE : FALSE;
    }


    PVOID
    GetSocketId()
    {
        return PVOID(_Socket);
    }

    _Requires_lock_not_held_(this->_ApiLock._Lock) _Acquires_lock_(this->_ApiLock._Lock)
    BOOLEAN
    Lock()
    {
        _ApiLock.Acquire();
        return TRUE;
    }

    _Requires_lock_held_(this->_ApiLock._Lock) _Releases_lock_(this->_ApiLock._Lock)
    VOID
    Unlock()
    {
        _ApiLock.Release();
    }

public:
    // User-mode helpers
    //
    SOCKET
    GetSocketHandle()
    {
        return _Socket;
    }

    _Requires_lock_not_held_(this->_ApiLock._Lock) _Acquires_lock_(this->_ApiLock._Lock)
    VOID
    AcquireApiLock()
    {
        _ApiLock.Acquire();
    }

    _Requires_lock_held_(this->_ApiLock._Lock) _Releases_lock_(this->_ApiLock._Lock)
    VOID
    ReleaseApiLock()
    {
        _ApiLock.Release();
    }

private:
    KUmSocket(
        __in SOCKET Socket,
        __in KAllocator& Alloc,
        __in PVOID IoRegCtx
        );

   ~KUmSocket();

    void SetLocalAddr(INetAddress::SPtr && localAddress);
    void SetRemoteAddr(INetAddress::SPtr && remoteAddress);

    KAllocator* _Allocator;
    SOCKET      _Socket;
    PVOID       _IoRegistrationContext;
    PVOID       _UserData;
    KSpinLock   _ApiLock;
    INetAddress::SPtr _localAddress;
    INetAddress::SPtr _remoteAddress;
};


///////////////////////////////////////////////////////////////////////////////
//

class KUmSocketListener : public ISocketListener
{
    friend class KUmTcpTransport;

public:
    typedef KSharedPtr<KUmSocketListener> SPtr;

    virtual NTSTATUS
    CreateAcceptOp(
        __out ISocketAcceptOp::SPtr& Accept
        );

    virtual NTSTATUS
    CreateListenOp(
        __out ISocketListenOp::SPtr& Listen
        );

    virtual VOID
    Shutdown();

    PVOID
    GetUserData()
    {
        return _UserData;
    }

    VOID
    SetUserData(
        __in PVOID UserData
        )
    {
        _UserData = UserData;
    }

    BOOLEAN
    AcceptTerminated()
    {
        return _AcceptTerminated;
    }

    VOID
    SetAcceptTerminated()
    {
        _AcceptTerminated = TRUE;
    }

private:
    KUmSocketListener(
        __in KAllocator& Alloc
        );

   ~KUmSocketListener();

    NTSTATUS
    Initialize(
        __in INetAddress::SPtr& Address
        );

    SOCKET      _ListenSocket;
    KAllocator* _Allocator;
    PVOID       _IoRegistrationContext;
    PVOID       _UserData;
    BOOLEAN     _AcceptTerminated;
    ADDRESS_FAMILY _AddressFamily;
};

///////////////////////////////////////////////////////////////////////////////
//
//
class KUmSocketConnectOp : public ISocketConnectOp
{
    friend class KUmTcpTransport;

public:
    typedef KSharedPtr<KUmSocketConnectOp> SPtr;

    virtual NTSTATUS
    StartConnect(
        __in      INetAddress::SPtr& ConnectFrom,
        __in      INetAddress::SPtr& ConnectTo,
        __in_opt  KAsyncContextBase::CompletionCallback Callback = 0,
        __in_opt  KAsyncContextBase* const ParentContext = nullptr
        );

    virtual VOID
    OnStart();

    virtual ISocket::SPtr
    GetSocket()
    {
        return _Socket;
    }

    VOID
    SetUserData(
        __in PVOID Ptr
    )
    {
        _Olap._UserData = Ptr;
    }

    PVOID
    GetUserData()
    {
        return _Olap._UserData;
    }

    VOID
    IOCP_Completion(
        __in ULONG Status
        );

private:
    KUmSocketConnectOp(
        __in KAllocator& Alloc
        );

   ~KUmSocketConnectOp();

    KAllocator*             _Allocator;
    INetAddress::SPtr       _From;
    INetAddress::SPtr       _To;
    ISocket::SPtr           _Socket;
    SOCKET                  _SocketHandle;
    PVOID                   _IoRegistrationContext;
    KTL_SOCKET_OVERLAPPED   _Olap;
};

///////////////////////////////////////////////////////////////////////////////
//

class KUmTcpTransport : public ITransport
{
    friend class KUmSocketListener;
    friend class KUmSocketAcceptOp;
    friend class KUmSocketConnectOp;

public:
    typedef KSharedPtr<KUmTcpTransport> SPtr;

    static NTSTATUS
    Initialize(
        __in  KAllocator& Allocator,
        __out ITransport::SPtr& Transport
        );

    virtual NTSTATUS
    CreateConnectOp(
        __out ISocketConnectOp::SPtr& Connect
        );

    virtual NTSTATUS
    CreateListener(
        __in  INetAddress::SPtr& Address,
        __out ISocketListener::SPtr& Listener
        );

    virtual NTSTATUS
    CreateBindAddressOp(
        __out IBindAddressOp::SPtr& Bind
        );

    virtual NTSTATUS CreateNetAddress(
        SOCKADDR_STORAGE const * address,
        __out INetAddress::SPtr & netAddress);

    virtual VOID
    Shutdown();

    NTSTATUS
    SpawnDefaultClientAddress(
        __out INetAddress::SPtr& Address
        );

    NTSTATUS
    SpawnDefaultListenerAddresses(
        __inout KArray<INetAddress::SPtr>& Addresses
        );

    static VOID
    _Raw_IOCP_Completion(
        __in_opt VOID* Context,
        __inout OVERLAPPED* Overlapped,
        __in ULONG StatusCode,
        __in ULONG Transferred
        );

    KUmTcpTransport(
        __in KAllocator& Alloc
        );

   ~KUmTcpTransport();

    NTSTATUS
    Initialize();

private:
    WSADATA     _WsaData;
    KAllocator* _Allocator;

    ISocketListener::SPtr   _Listener;
    KSpinLock               _SocketTableLock;
    KArray<KUmSocket::SPtr> _SocketTable;
    BOOLEAN                 _Shutdown;

};
