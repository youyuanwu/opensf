// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define KDRIVER 1
#endif

#include <ktl.h>
#include <ktrace.h>

#include "KtlLogShimUser.h"

import std;

RequestMarshallerUser::RequestMarshallerUser()
{
}

RequestMarshallerUser::~RequestMarshallerUser()
{
}

ktl::StatusCode
RequestMarshallerUser::Create(
    /* [out] */ RequestMarshallerUser::SPtr& Result,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t InKBufferSize,
    /* [in] */ std::uint32_t OutKBufferSize
    )
{
    ktl::StatusCode status;
    RequestMarshallerUser::SPtr requestMarshaller;

    Result = nullptr;

    requestMarshaller = _new(AllocationTag, Allocator) RequestMarshallerUser();
    if (requestMarshaller == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, AllocationTag, 0);
        return(status);
    }

    status = requestMarshaller->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    //
    // Allocate space for input and output buffer
    //
    status = KBuffer::Create(InKBufferSize,
                             requestMarshaller->_InKBuffer,
                             Allocator,
                             AllocationTag);
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    status = KBuffer::Create(OutKBufferSize,
                             requestMarshaller->_OutKBuffer,
                             Allocator,
                             AllocationTag);
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    requestMarshaller->_Buffer = NULL;
    requestMarshaller->_ExtendBuffer = true;
    
    requestMarshaller->_AllocationTag = AllocationTag;
    
    Result = std::move(requestMarshaller);
    return(status); 
}


//
// Routines to use from within user mode
//

ktl::StatusCode
RequestMarshallerUser::InitializeRequest(
    /* [in] */ REQUEST_TYPE RequestType,
    /* [in] */ std::uint32_t RequestVersion,
    /* [in] */ std::uint64_t RequestId,
    /* [in] */ OBJECT_TYPE ObjectType,
    /* [in] */ std::uint64_t ObjectId
)
{
    ktl::StatusCode status;

    _KBuffer = _InKBuffer;
    _Buffer = static_cast<std::uint8_t*>(_InKBuffer->GetBuffer());
    _WriteIndex = 0;
    _ReadIndex = 0;
    _MaxIndex = _InKBuffer->QuerySize();
    
    status = SetWriteIndex(FIELD_OFFSET(REQUEST_BUFFER, Data));
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    //
    // Initialize header of the input buffer. The input buffer is the
    // buffer sent from user to kernel modes
    //
    REQUEST_BUFFER* requestBuffer;

    requestBuffer = (REQUEST_BUFFER*)(_Buffer);
    requestBuffer->RequestType = RequestType;
    requestBuffer->Version = RequestVersion;

    requestBuffer->RequestId = RequestId;
    requestBuffer->ObjectTypeAndId.ObjectType = ObjectType;
    requestBuffer->ObjectTypeAndId.ObjectId = ObjectId;

    requestBuffer->FinalStatus = STATUS_SUCCESS;
    return(status);
}

ktl::StatusCode
RequestMarshallerUser::InitializeForCreateObject(
    OBJECT_TYPE ObjectType
    )
{
    ktl::StatusCode status;
    OBJECT_TYPEANDID objectTypeAndId;

    KInvariant( (ObjectType == LogManager) ||
            (ObjectType == LogContainer) ||
            (ObjectType == LogStream) );
    
    status = InitializeRequest(CreateObjectRequest, REQUEST_VERSION_1, 0, NullObject, OBJECTID_NULL);
    
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    objectTypeAndId.ObjectType = ObjectType;
    objectTypeAndId.ObjectId = OBJECTID_NULL;
    
    status = WriteBytes((std::uint8_t*)(&objectTypeAndId),
                        sizeof(objectTypeAndId),
                        sizeof(std::int64_t));
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshallerUser::InitializeForObjectMethod(
    /* [in] */ OBJECT_TYPE ObjectType,
    /* [in] */ std::uint64_t RequestId,
    /* [in] */ std::uint64_t ObjectId,
    /* [in] */ OBJECT_METHOD ObjectMethod
    )
{
    ktl::StatusCode status;
    std::uint32_t requestVersion = REQUEST_VERSION_1;

    if (ObjectMethod == MultiRecordRead)
    {
        requestVersion = REQUEST_VERSION_2;
    }
    else if (ObjectMethod == WriteAndReturnLogUsage)
    {
        requestVersion = REQUEST_VERSION_5;
    }
    
    status = InitializeRequest(ObjectMethodRequest,
                               requestVersion,
                               RequestId,                              
                               ObjectType,
                               ObjectId);
    
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = WriteBytes((std::uint8_t*)(&ObjectMethod),
                        sizeof(ObjectMethod),
                        sizeof(OBJECT_METHOD));
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshallerUser::InitializeForDeleteObject(
    /* [in] */ OBJECT_TYPE ObjectType,
    /* [in] */ std::uint64_t ObjectId
    )
{
    ktl::StatusCode status;
    
    status = InitializeRequest(DeleteObjectRequest,
                               REQUEST_VERSION_1,
                               0,
                               ObjectType,
                               ObjectId);
    
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    return(STATUS_SUCCESS);
}

void
RequestMarshallerUser::Reset(
    )
{
}

ktl::StatusCode
RequestMarshallerUser::InitializeForResponse(
    /* [in] */ std::uint32_t OutBufferSize
    )
{
    ktl::StatusCode status;
    RequestMarshaller::REQUEST_BUFFER* request;
    
    _MaxIndex = OutBufferSize;

    if (OutBufferSize < FIELD_OFFSET(RequestMarshaller::REQUEST_BUFFER, Data))
    {
        return(STATUS_INFO_LENGTH_MISMATCH);
    }

    //
    // Update buffer pointer as it could have changed as a result of a
    // call to kernel
    //
    _Buffer = (std::uint8_t*)(_OutKBuffer->GetBuffer());
    
    request = (RequestMarshaller::REQUEST_BUFFER*)(_Buffer);
    if ((! IsValidRequestType(request->RequestType)) ||
        (! IsValidRequestVersion(request->Version)) ||
        (! IsValidObjectType(request->ObjectTypeAndId.ObjectType)))
    {
        return(STATUS_UNSUCCESSFUL);        
    }
        
    status = SetReadIndex(FIELD_OFFSET(RequestMarshaller::REQUEST_BUFFER, Data));
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    return(STATUS_SUCCESS);
}


ktl::StatusCode
RequestMarshallerUser::ReadObject(
    /* [in] */ OBJECT_TYPE ObjectTypeExpected,
    /* [out] */ std::uint64_t& ObjectId
)
{
    ktl::StatusCode status;
    OBJECT_TYPEANDID objectTypeAndId;
    
    status = ReadObjectTypeAndId(objectTypeAndId);
    if (! ktl::status::succeeded(status))
    {
        return(status);             
    }

    if (objectTypeAndId.ObjectType != ObjectTypeExpected)
    {
        return(STATUS_OBJECT_TYPE_MISMATCH);
    }

    ObjectId = objectTypeAndId.ObjectId;
    
    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshallerUser::ReadKIoBufferPreAlloc(
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in] */ KIoBuffer::SPtr& PreAllocIoBuffer,
    /* [out] */ std::uint32_t& Size
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;
    KIoBufferElement::SPtr preallocIoBufferElement;
    KIoBufferElement::SPtr ioBufferElement;

    oldReadIndex = _ReadIndex;
    
    //
    // ULONG - updated size
    //
    status = ReadData<std::uint32_t>(Size);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    if (Size > PreAllocIoBuffer->QuerySize())
    {
        //
        // Buffer size needed is larger than the prealloc buffer. This
        // is the indication from kernel mode that a larger IoBuffer is
        // needed.
        //
        return(STATUS_BUFFER_TOO_SMALL);
    }
    
    status = KIoBuffer::CreateEmpty(IoBuffer,
                                    GetThisAllocator(),
                                    _AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }
    
    preallocIoBufferElement = PreAllocIoBuffer->First();
    status = KIoBufferElement::CreateReference(*preallocIoBufferElement,
                                               0,                          // Offset
                                               Size,
                                               ioBufferElement,
                                               GetThisAllocator(),
                                               _AllocationTag);

    if (! ktl::status::succeeded(status))
    {
        IoBuffer = nullptr;
        _ReadIndex = oldReadIndex;
        return(status);
    }

    IoBuffer->AddIoBufferElement(*ioBufferElement);
    ioBufferElement = nullptr;      
    
    return(STATUS_SUCCESS);
}


ktl::StatusCode
RequestMarshallerUser::WriteKIoBufferElement(
    /* [in] */ KIoBufferElement& IoBufferElement,
    /* [in] */ bool MakeReadOnly
    )
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;
    
    status = WriteData(IoBufferElement.QuerySize());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

#ifdef UDRIVER
    //
    // For the UDRIVER, we pass the IoBufferElement as-is and take a reference to it on the "kernel" side
    // This works fine as the "user" and "kernel" sides are in the same
    // process.
    //
    status = WritePVOID((void*)(&IoBufferElement));
#endif
#ifdef KDRIVER
    status = WritePVOID((void*)(IoBufferElement.GetBuffer()));
#endif
    
    if (!ktl::status::succeeded(status))
    {
        _WriteIndex = oldWriteIndex;
        return(status);
    }   

    if (MakeReadOnly)
    {
        IoBufferElement.SetPageAccess(KIoBufferElement::PageAccess::ReadOnly);
    }
    
    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshallerUser::WriteKIoBuffer(
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ bool MakeReadOnly
)
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;
    
    //
    // ULONG - Number io buffer elements
    // Each io buffer element
    //     io buffer element size
    //     io buffer element pointer
    //

    status = WriteData(IoBuffer.QueryNumberOfIoBufferElements());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    for (KIoBufferElement* ioBufferElement = IoBuffer.First();
         ioBufferElement != NULL;
         ioBufferElement = IoBuffer.Next(*ioBufferElement))
    {
        status = WriteKIoBufferElement(*ioBufferElement, MakeReadOnly);
        
        if (! ktl::status::succeeded(status))
        {
            _WriteIndex = oldWriteIndex;
            return(status);
        }       
    }
    
    return(STATUS_SUCCESS);
}
