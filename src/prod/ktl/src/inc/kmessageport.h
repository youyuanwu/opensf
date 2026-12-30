/*++

Copyright (c) 2012  Microsoft Corporation

Module Name:

    kmessageport.h

Abstract:

    This file defines the message port and message socket classes for messaging.

Author:

    Norbert P. Kusters (norbertk) 27-Jan-2012

Environment:

    Kernel mode and User mode

Notes:

--*/

class KMessage : public KObject<KMessage>, public KShared<KMessage> {

    K_FORCE_SHARED_WITH_INHERITANCE(KMessage);

    public:

        //
        // A list of the different types of KMessage objects with possibly different on wire representations.
        //

        enum MessageEncodingType : std::uint32_t {
            eStandard = 1
        };

        //
        // The different types of buffers.
        //

        enum BufferType : std::uint32_t {
            eNormal = 0,
            ePageAligned = 1
        };

        static
        ktl::StatusCode
        Create(
            /* [in] */ MessageEncodingType EncodingType,
            /* [out] */ KMessage::SPtr& Message,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            );

        virtual
        MessageEncodingType
        QueryMessageEncodingType(
            ) = 0;

        //
        // Routines for building up the Message
        //

        virtual
        void
        Clear(
            ) = 0;

        virtual
        KBuffer*
        AddNormalBuffer(
            ) = 0;

        virtual
        ktl::StatusCode
        AddPageAlignedBuffer(
            /* [in] */ void* Buffer,
            /* [in] */ std::uint32_t Size
            ) = 0;

        //
        // Routines to query/modify message buffers.
        //

        virtual
        std::uint32_t
        QueryNumberOfBuffers(
            ) = 0;

        virtual
        BufferType
        QueryBufferType(
            /* [in] */ std::uint32_t Index
            ) = 0;

        virtual
        KBuffer*
        GetNormalBuffer(
            /* [in] */ std::uint32_t Index
            ) = 0;

        virtual
        void*
        GetPageAlignedBuffer(
            /* [in] */ std::uint32_t Index,
            /* [out] */ std::uint32_t& Size
            ) = 0;

        virtual
        void
        SetPageAlignedBuffer(
            /* [in] */ std::uint32_t Index,
            /* [in] */ void* Buffer,
            /* [in] */ std::uint32_t Size
            ) = 0;

        virtual
        ktl::StatusCode
        RemoveBuffer(
            /* [in] */ std::uint32_t Index
            ) = 0;

        //
        // Routines to manipulate the properties of this message.
        //

        virtual
        ktl::StatusCode
        InitializeProperties(
            ) = 0;

        virtual
        ktl::StatusCode
        PrepareBuffers(
            ) = 0;

};

class KMessageEndpointAddress : public KObject<KMessageEndpointAddress>, public KShared<KMessageEndpointAddress> {

    K_FORCE_SHARED_WITH_INHERITANCE(KMessageEndpointAddress);

    public:

        enum AddressType : std::uint32_t {
            eTcp = 1,
            eSmbDirect = 2
        };

        static
        ktl::StatusCode
        Create(
            /* [in][string] */ const wchar_t* Uri,
            /* [out] */ KMessageEndpointAddress::SPtr& MessageEndpointAddress,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            );

        virtual
        bool
        IsType(
            /* [in] */ AddressType Type
            ) = 0;

        virtual
        ktl::StatusCode
        Serialize(
            /* [out] */ KBuffer::SPtr& Buffer,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            ) = 0;

        virtual
        ktl::StatusCode
        Deserialize(
            /* [in][byte_count(Size)] */ void* Buffer,
            /* [in] */ std::uint32_t Size
            ) = 0;

        virtual
        const wchar_t*
        GetString(
            ) = 0;

};

class KMessageSocket : public KObject<KMessageSocket>, public KShared<KMessageSocket> {

    K_FORCE_SHARED_WITH_INHERITANCE(KMessageSocket);

    public:

        class SendContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(SendContext);
        };

        virtual
        ktl::StatusCode
        AllocateSend(
            /* [out] */ SendContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            ) = 0;

        virtual
        void
        Send(
            /* [in] */ SendContext& Async,
            /* [in] */ KMessage& Message,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            ) = 0;

        virtual
        KMessageEndpointAddress*
        GetLocalMessageEndpointAddress(
            ) = 0;

        virtual
        KMessageEndpointAddress*
        GetRemoteMessageEndpointAddress(
            ) = 0;

        virtual
        void
        Close(
            ) = 0;

};

class KMessagePort : public KObject<KMessagePort>, public KShared<KMessagePort> {

    K_FORCE_SHARED_WITH_INHERITANCE(KMessagePort);

    public:

        class SetMessageReceiveCallbackContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(SetMessageReceiveCallbackContext);
        };

        class CloseContext : public KAsyncContextBase {
            K_FORCE_SHARED_WITH_INHERITANCE(CloseContext);
        };

        //
        // 'MessageReceiveAllocationCallback' is called first when a message is received if there are any page aligned buffers
        // that are part of the message.
        //
        // The message object has all of the buffers of the message defined but where all of the page aligned buffers are set to
        // NULL.
        //
        // This call may return a failure if it cannot fill in the memory pointers for all of the page aligned buffers.
        //
        // This function may set the 'ContextFromAllocate' parameter in order to help pair up when
        // 'MessageReceiveCompletedCallback' is called.
        //
        // If this function returns success, then this guarantees that the 'MessageReceiveCompletedCallback' will be made.
        //

        typedef
        KDelegate<
        ktl::StatusCode (
            /* [in] */ KMessageSocket& MessageSocket,
            /* [in][out] */ KMessage& Message,
            /* [out][optional] */ void*& ContextFromAllocate
            )> MessageReceiveAllocationCallback;

        //
        // 'MessageReceiveCompletedCallback' is called once the message is completely populated from the incoming data
        // over the network.
        //
        // This call is guaranteed to happen if a 'MessageReceiveAllocationCallback' was made.
        //
        // Any failure in transmission from the sender is reflected in the 'Status'.
        //

        typedef
        KDelegate<
        void (
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KMessageSocket& MessageSocket,
            /* [in][out] */ KMessage& Message,
            /* [in][optional] */ void* ContextFromAllocate
            )> MessageReceiveCompletedCallback;

        //
        // 'Create' will create a local port for the given physical URI.  Only the authority part of this URI is used, for
        // creating the local endpoint.  In the case of TCP, this amounts to just the local IP address and port number.  If
        // 'EnableInboundConnections' is set to true then this indicates that the port will accept connections.
        //

        static
        ktl::StatusCode
        Create(
            /* [in][string] */ const wchar_t* LocalUri,
            /* [in] */ bool EnableInboundConnections,
            /* [out] */ KMessagePort::SPtr& MessagePort,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            );

        virtual
        ktl::StatusCode
        AllocateSetMessageReceiveCallbacks(
            /* [out] */ SetMessageReceiveCallbackContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            ) = 0;

        //
        // 'SetMessageReceiveCallback' instantiate the use of the new callbacks for receive and drains out the use of any old
        // callbacks.  This async does not complete until the old callbacks are out of service.
        //

        virtual
        ktl::StatusCode
        SetMessageReceiveCallbacks(
            /* [in] */ SetMessageReceiveCallbackContext& Async,
            /* [in] */ MessageReceiveAllocationCallback ReceiveAllocationCallback,
            /* [in] */ MessageReceiveCompletedCallback ReceiveCompletedCallback,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            ) = 0;

        //
        // 'CreateMessageSocket' will just give the pointer to the logical connection with the given URI.  Nothing really
        // happens here until 'Send'.
        //

        virtual
        ktl::StatusCode
        CreateMessageSocket(
            /* [in] */ KMessageEndpointAddress& MessageEndpointAddress,
            /* [out] */ KMessageSocket::SPtr& MessageSocket
            ) = 0;

        virtual
        ktl::StatusCode
        AllocateClose(
            /* [out] */ CloseContext::SPtr& Async,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_MESSAGE_PORT
            ) = 0;

        //
        // 'Close' disables this message port and completes once there can no longer be any use of any registered receive
        // callbacks.
        //

        virtual
        void
        Close(
            /* [in] */ CloseContext& Async,
            /* [in] */ KAsyncContextBase::CompletionCallback Completion,
            /* [in][optional] */ KAsyncContextBase* const ParentAsync = NULL
            ) = 0;

};
