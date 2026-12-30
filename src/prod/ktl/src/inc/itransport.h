/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    ITransport.h

    Description:
      Kernel Tempate Library (KTL): ITransport.h

      Defines abstract socket-like interfaces for network transport providers.
      Specific implementations, such as for TCP, should derive
      concrete classes from each interface.

    History:
      raymcc          2-May-2011         Initial draft

--*/

#pragma once

#include <sys/socket.h>

class ISocket;

class INetAddress : public KObject<INetAddress>, public KShared<INetAddress>
{
public:
    typedef KSharedPtr<INetAddress> SPtr;
    enum { eNone = 0, eWinsock_IPv4 = 1, eWSK_IPv4, eWinsock_IPv6, eWSK_IPv6 };

    virtual sockaddr* Get() = 0;

    virtual std::uint32_t
    GetFormat() = 0;

    virtual void*
    GetUserData() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Data
        ) = 0;

    virtual size_t
    Size() = 0;

    virtual ktl::StatusCode ToStringW(/* [out][size_is(len)] */ wchar_t* buf, /* [in][out] */ std::uint32_t & len) const = 0;

    virtual ktl::StatusCode ToStringA(/* [out][size_is(len)] */ char* buf, /* [in][out] */ std::uint32_t & len) const = 0;

    virtual ~INetAddress(){}
};

#if KTL_IO_TIMESTAMP

class KIoTimestamps
{
public:
    KIoTimestamps();
    void Reset();

    std::uint64_t IoStartTime() const;
    void RecordIoStart();

    std::uint64_t IoCompleteTime() const;
    void RecordIoComplete();

    static void RecordCurrentTime(/* [out] */ std::uint64_t & timestamp);

private:
    std::uint64_t _ioStartTime;
    std::uint64_t _ioCompleteTime;
};

class KSspiTimestamps
{
public:
    KSspiTimestamps();

    void Reset();
    
    // encryption here means encryption or decryption
    std::uint64_t EncryptStartTime() const;
    void RecordEncryptStart();

    std::uint64_t EncryptCompleteTime() const;
    void RecordEncryptComplete();

    std::uint64_t NegotiateStartTime() const;
    void RecordNegotiateStart();

    std::uint64_t NegotiateCompleteTime() const;
    void RecordNegotiateComplete();

private:
    // Only the first send leads to negotiate operations, _negotiateStartTime and _negotiateCompleteTime are set to zero after the first send.
    std::uint64_t _negotiateStartTime;
    std::uint64_t _negotiateCompleteTime;

    std::uint64_t _encryptStartTime;
    std::uint64_t _encryptCompleteTime;
};

#endif

//
//  ISocketWriteOp
//
//  Models an individual async write to an abstract socket.
//
class ISocketWriteOp : public KAsyncContextBase
{
public:
    typedef KSharedPtr<ISocketWriteOp> SPtr;
    virtual ~ISocketWriteOp(){}

    enum { ePriorityNormal = 2, ePriorityHigh = 1, ePriorityLow = 3 };

    virtual ktl::StatusCode
    StartWrite(
              /* [in] */ std::uint32_t BufferCount,
              /* [in] */ KMemRef* Buffers,
              /* [in] */ std::uint32_t Priority,
          /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
          /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;


    virtual void
    OnStart() = 0;

    virtual KSharedPtr<ISocket>
    GetSocket() = 0;

    virtual std::uint32_t
    BytesToTransfer() = 0;

    virtual std::uint32_t
    BytesTransferred() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;

#if KTL_IO_TIMESTAMP
    virtual KIoTimestamps const * IoTimestamps() { return nullptr; }
    virtual KSspiTimestamps const * SspiTimestamps() { return nullptr; }
#endif
};


// ISocketReadOp
//
// Models an individual async read from an abstract socket.
//
class ISocketReadOp : public KAsyncContextBase
{
public:
    typedef KSharedPtr<ISocketReadOp> SPtr;
    enum { ReadAny = 0x0, ReadAll = 0x1 };

    virtual ~ISocketReadOp(){}

    virtual ktl::StatusCode
    StartRead(
              /* [in] */ std::uint32_t BufferCount,
              /* [in] */ KMemRef* Buffers,
              /* [in] */ std::uint32_t Flags,
          /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback,
          /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual void
    OnStart() = 0;

    virtual KSharedPtr<ISocket>
    GetSocket() = 0;

    virtual std::uint32_t
    BytesToTransfer() = 0;

    virtual std::uint32_t
    BytesTransferred() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;

#if KTL_IO_TIMESTAMP
    virtual KIoTimestamps const * IoTimestamps() { return nullptr; }
    virtual KSspiTimestamps const * SspiTimestamps() { return nullptr; }
#endif
};




//  ISocket
//
//  Represents a connection or binding between a client & server.
//
class ISocket : public KObject<ISocket>, public KShared<ISocket>
{
public:
    typedef KSharedPtr<ISocket> SPtr;

    virtual ~ISocket(){}

    virtual void
    Close() = 0;

    virtual ktl::StatusCode
    CreateReadOp(
        /* [out] */ ISocketReadOp::SPtr& NewOp
        ) = 0;

    virtual ktl::StatusCode
    CreateWriteOp(
        /* [out] */ ISocketWriteOp::SPtr& NewOp
        ) = 0;

    virtual std::uint32_t
    GetMaxMessageSize() = 0;

    virtual ktl::StatusCode
    GetLocalAddress(
        /* [out] */ INetAddress::SPtr& Addr
        ) = 0;

    virtual ktl::StatusCode
    GetRemoteAddress(
        /* [out] */ INetAddress::SPtr& Addr
        ) = 0;

    virtual std::uint32_t
    PendingOps() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;

    virtual bool
    Ok() = 0;

    virtual void*
    GetSocketId() = 0;

    virtual bool
    Lock() = 0;

    virtual void
    Unlock() = 0;
};

//
//  ISocketConnectOp
//
//
class ISocketConnectOp : public KAsyncContextBase
{
public:
    typedef KSharedPtr<ISocketConnectOp> SPtr;

    virtual ~ISocketConnectOp(){}

    virtual ktl::StatusCode
    StartConnect(
             /* [in] */ INetAddress::SPtr& ConnectFrom,
             /* [in] */ INetAddress::SPtr& ConnectTo,
         /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
         /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual void
    OnStart() = 0;

    virtual KSharedPtr<ISocket>
    GetSocket() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;
};

//
//  ISocketAcceptOp
//
//  For receiving incoming connections in a 'server' role.  The server
//  code should keep several of these pre-posted in order to receive
//  incoming connections.
//
class ISocketAcceptOp : public KAsyncContextBase
{
public:
    typedef KSharedPtr<ISocketAcceptOp> SPtr;
    virtual ~ISocketAcceptOp() {}

    virtual ktl::StatusCode
    StartAccept(
         /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
         /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual void
    OnStart() = 0;

    virtual KSharedPtr<ISocket>
    GetSocket() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;
};

//
//  ISocketListenOp
//
//  For receiving incoming connections in a 'server' role.  The server
//  code should keep several of these pre-posted in order to receive
//  incoming connections.
//
class ISocketListenOp : public KAsyncContextBase
{
public:
    typedef KSharedPtr<ISocketListenOp> SPtr;
    virtual ~ISocketListenOp() {}

    virtual ktl::StatusCode
    StartListen(
         /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
         /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual void
    OnStart() = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;
};


//  ISocketListener
//
//  Represents an abstract listener for new incoming connections.  The listener
//  remains active until it is Shutdown(), after which it will no longer accept
//  new incoming connections.  After that, previously existing connections will have
//  to be shut down individually.
//
class ISocketListener: public KObject<ISocketListener>, public KShared<ISocketListener>
{
public:
    typedef KSharedPtr<ISocketListener> SPtr;
    virtual ~ISocketListener(){}

    virtual ktl::StatusCode
    CreateAcceptOp(
        /* [out] */ ISocketAcceptOp::SPtr& Accept
        ) = 0;

    virtual ktl::StatusCode
    CreateListenOp(
        /* [out] */ ISocketListenOp::SPtr& Accept
        ) = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;

    virtual void
    Shutdown() = 0;

    virtual void
    SetAcceptTerminated() = 0;

    virtual bool
    AcceptTerminated() = 0;
};

// IBindAddressOp
//
// Used to bind/create an address object for use in socket connctions & accepts.
//
class IBindAddressOp : public KAsyncContextBase
{
public:
    typedef KSharedPtr<IBindAddressOp> SPtr;
    virtual ~IBindAddressOp(){ }

    virtual ktl::StatusCode
    StartBind(
        /* [in] */ wchar_t*  StringAddress,
        /* [in] */ std::uint16_t Port,
           /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
           /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual ktl::StatusCode
    StartBind(
        /* [in] */ wchar_t*  StringAddress,
        /* [in] */ sa_family_t addressFamily,
        /* [in] */ std::uint16_t Port,
           /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
           /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual ktl::StatusCode
    StartBind(
        /* [in] */ wchar_t*  StringAddress,
        sa_family_t addressFamily,
        std::uint16_t Port,
        const wchar_t* sspiTarget,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback = 0,
        /* [in][optional] */ KAsyncContextBase* const ParentContext = nullptr
        ) = 0;

    virtual void
    SetUserData(
        /* [in] */ void* Ptr
    ) = 0;

    virtual void*
    GetUserData() = 0;

    virtual INetAddress::SPtr const & GetAddress() = 0;
};

//
//  ITransport
//
//  Abstraction for a general-purpose transport (TCP, UDP, RDMA, etc.)
//
class ITransport : public KObject<ITransport>, public KShared<ITransport>
{
public:
    typedef KSharedPtr<ITransport> SPtr;

    virtual ~ITransport(){}

    virtual ktl::StatusCode CreateNetAddress(
        sockaddr_storage const * address,
        /* [out] */ INetAddress::SPtr & netAddress) = 0;

    virtual ktl::StatusCode
    CreateBindAddressOp(
        /* [out] */ IBindAddressOp::SPtr& Bind
        ) = 0;

    virtual ktl::StatusCode
    CreateConnectOp(
        /* [out] */ ISocketConnectOp::SPtr& Connect
        ) = 0;

    virtual ktl::StatusCode
    CreateListener(
         /* [in] */ INetAddress::SPtr& Address,
        /* [out] */ ISocketListener::SPtr& Listener
        ) = 0;

    virtual ktl::StatusCode
    SpawnDefaultClientAddress(
        /* [out] */ INetAddress::SPtr& Address
        ) = 0;

    virtual ktl::StatusCode
    SpawnDefaultListenerAddresses(
        /* [in][out] */ KArray<INetAddress::SPtr>& Addresses
        ) = 0;

    virtual void
    Shutdown() = 0;
};



