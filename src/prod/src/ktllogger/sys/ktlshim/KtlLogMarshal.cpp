// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define KDRIVER 1
#endif

#include <ktl.h>
#include <ktrace.h>

#include "../inc/ktllogger.h"

#include "KtlLogMarshal.h"

import std;

const opensf::utf16::code_unit* const RequestMarshaller::KTLLOGGER_DEVICE_NAME = DEVICEFILE_NAME_STRING;
const std::uint32_t RequestMarshaller::KTLLOGGER_DEVICE_IOCTL;

ktl::StatusCode
RequestMarshaller::SetWriteIndex(
    /* [in] */ std::uint32_t WriteIndex
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    KInvariant((_KBuffer == nullptr) || ((void*)_Buffer == _KBuffer->GetBuffer()));
    
    if (WriteIndex > _MaxIndex)
    {
        if (_ExtendBuffer)
        {
            std::uint32_t newSize = 2 * _KBuffer->QuerySize();
            
            status = _KBuffer->SetSize(newSize,
                                          true,                        // PreserveOldContents
                                          _AllocationTag);
            if (! ktl::status::succeeded(status))
            {
                return(status);
            }
            _Buffer = (std::uint8_t*)_KBuffer->GetBuffer();
            _MaxIndex = newSize;
        }
    }
    
    _WriteIndex = WriteIndex;
    return(status);
}


ktl::StatusCode
RequestMarshaller::WriteBytes(
    /* [in][byte_count(ByteCount)] */ std::uint8_t* Bytes,
    /* [in] */ std::uint32_t ByteCount,
    /* [in] */ std::uint32_t Alignment
)
{
    ktl::StatusCode status = STATUS_SUCCESS;
    std::uint32_t bytesLeft;
    std::uint32_t alignmentNeeded;
    std::uint32_t nextWriteIndex;
    std::uint32_t oldWriteIndex;

    if (_WriteIndex > _MaxIndex)
    {
        bytesLeft = 0;
    } else {
        bytesLeft = _MaxIndex - _WriteIndex;
    }
    
    alignmentNeeded = AlignmentNeeded(_WriteIndex, Alignment);
    if (alignmentNeeded >= bytesLeft)
    {
        bytesLeft = 0;
    } else {
        bytesLeft -= alignmentNeeded;
    }
    
    if (ByteCount > bytesLeft)
    {
        bytesLeft = 0;
    }

    nextWriteIndex = _WriteIndex + (alignmentNeeded + ByteCount);
    oldWriteIndex = _WriteIndex;
    status = SetWriteIndex(nextWriteIndex);
    
    if (ktl::status::succeeded(status) && (nextWriteIndex <= _MaxIndex))
    {
        std::uint8_t* destination = static_cast<std::uint8_t*>(_Buffer) + (oldWriteIndex + alignmentNeeded);
        KMemCpySafe(destination, _MaxIndex - (oldWriteIndex + alignmentNeeded), Bytes, ByteCount);
    }
    
    return(status);
}


ktl::StatusCode
RequestMarshaller::WriteKBuffer(
    /* [in] */ KBuffer::SPtr& Buffer
)
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;

    if (Buffer)
    {
        status = WriteData(Buffer->QuerySize());
        if (! ktl::status::succeeded(status))
        {
            return(status);
        }

        status = WriteBytes((std::uint8_t*)Buffer->GetBuffer(),
                            Buffer->QuerySize(),
                            sizeof(std::uint64_t));
    } else {
        status = WriteData(0);
        if (! ktl::status::succeeded(status))
        {
            return(status);
        }       
    }
    
    if (! ktl::status::succeeded(status))
    {
        _WriteIndex = oldWriteIndex;
        return(status);
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::WriteRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ RvdLogStream::RecordMetadata& Record
#else
    /* [in] */ RecordMetadata& Record
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;

    status = WriteData(Record.Asn);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = WriteData(Record.Version);
    if (! ktl::status::succeeded(status))
    {
        _WriteIndex = oldWriteIndex;
        return(status);
    }

    status = WriteData(Record.Disposition);
    if (! ktl::status::succeeded(status))
    {
        _WriteIndex = oldWriteIndex;
        return(status);
    }

    status = WriteData(Record.Size);
    if (! ktl::status::succeeded(status))
    {
        _WriteIndex = oldWriteIndex;
        return(status);
    }

    status = WriteData(Record.Debug_LsnValue);
    if (! ktl::status::succeeded(status))
    {
        _WriteIndex = oldWriteIndex;
        return(status);
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::WriteRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogStream::RecordMetadata>& Array
#else
    /* [in] */ KArray<RecordMetadata>& Array
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;
    status = WriteData<std::uint32_t>(Array.Count());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    for (std::uint32_t i = 0; (i < Array.Count()); i++)
    {
        status = WriteRecordMetadata(Array[i]);
        if (! ktl::status::succeeded(status))
        {
            _WriteIndex = oldWriteIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::WriteKtlLogContainerIdArray(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogId>& Array
#else
    /* [in] */ KArray<KtlLogContainerId>& Array
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;
    status = WriteData<std::uint32_t>(Array.Count());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    for (std::uint32_t i = 0; (i < Array.Count()); i++)
    {
        status = WriteKtlLogContainerId(Array[i]);
        if (! ktl::status::succeeded(status))
        {
            _WriteIndex = oldWriteIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::WriteKtlLogStreamIdArray(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogStreamId>& Array
#else
    /* [in] */ KArray<KtlLogStreamId>& Array
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    oldWriteIndex = _WriteIndex;
    status = WriteData<std::uint32_t>(Array.Count());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    for (std::uint32_t i = 0; (i < Array.Count()); i++)
    {
        status = WriteKtlLogStreamId(Array[i]);
        if (! ktl::status::succeeded(status))
        {
            _WriteIndex = oldWriteIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::WriteString(
    /* [in] */ KString::CSPtr String
    )
{
    ktl::StatusCode status;
    std::uint32_t oldWriteIndex;

    if (! String)
    {
        status = WriteData<std::uint32_t>(0);
        if (! ktl::status::succeeded(status))
        {
            return(status);
        }
    } else {
        oldWriteIndex = _WriteIndex;
        status = WriteData(String->Length()+1);
        if (! ktl::status::succeeded(status))
        {
            return(status);
        }

        status = WriteBytes((std::uint8_t*)((void*)(*String)),
                            String->LengthInBytes(),
                            sizeof(opensf::utf16::code_unit));

        if (! ktl::status::succeeded(status))
        {
            _WriteIndex = oldWriteIndex;
            return(status);
        }

        status = WriteData<std::uint16_t>(0);
        if (! ktl::status::succeeded(status))
        {
            _WriteIndex = oldWriteIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}

//
// Read apis
//
ktl::StatusCode
RequestMarshaller::SetReadIndex(
    /* [in] */ std::uint32_t ReadIndex
)
{
    if (ReadIndex > _MaxIndex)
    {
        return(STATUS_BUFFER_OVERFLOW);
    }
    
    _ReadIndex = ReadIndex;
    return(STATUS_SUCCESS);
}

ktl::StatusCode RequestMarshaller::ReadBytes(
    /* [in][byte_count(ByteCount)] */ std::uint8_t* Bytes,
    /* [in] */ std::uint32_t ByteCount,
    /* [in] */ std::uint32_t Alignment
)
{
    std::uint32_t bytesLeft;
    std::uint32_t alignmentNeeded;
    
    bytesLeft = _MaxIndex - _ReadIndex;

    alignmentNeeded = AlignmentNeeded(_ReadIndex, Alignment);

    if (alignmentNeeded > bytesLeft)
    {
        return(STATUS_BUFFER_OVERFLOW);
    }

    bytesLeft -= alignmentNeeded;   
    
    if (ByteCount > bytesLeft)
    {
        return(STATUS_BUFFER_OVERFLOW);
    }

    _ReadIndex += alignmentNeeded;

    std::uint8_t* source = static_cast<std::uint8_t*>(_Buffer) + _ReadIndex;
    KMemCpySafe(Bytes, bytesLeft, source, ByteCount);

    _ReadIndex += ByteCount;
    
    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::ReadObjectTypeAndId(
    /* [out] */ OBJECT_TYPEANDID& ObjectTypeAndId
)
{
    ktl::StatusCode status;

    status = ReadBytes((std::uint8_t*)(&ObjectTypeAndId),
                       sizeof(ObjectTypeAndId),
                       sizeof(std::int64_t));

    return(status);
}

ktl::StatusCode
RequestMarshaller::ReadKBuffer(
    /* [out] */ KBuffer::SPtr& Buffer
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;
    std::uint32_t bufferSize = 0;

    oldReadIndex = _ReadIndex;
    
    status = ReadData<std::uint32_t>(bufferSize);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    if (bufferSize != 0)
    {
        status = KBuffer::Create(bufferSize, Buffer, GetThisAllocator(), GetThisAllocationTag());
        if (! ktl::status::succeeded(status))
        {
            _ReadIndex = oldReadIndex;
            return(status);
        }

        status = ReadBytes((std::uint8_t*)Buffer->GetBuffer(),
                           bufferSize,
                           sizeof(std::uint64_t));
        if (! ktl::status::succeeded(status))
        {
            _ReadIndex = oldReadIndex;
            return(status);
        }
    } else {
        Buffer = nullptr;
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::ReadRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ RvdLogStream::RecordMetadata& Record
#else
    /* [in] */ RecordMetadata& Record
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;

    oldReadIndex = _ReadIndex;

    status = ReadData<KtlLogAsn>(Record.Asn);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = ReadData<std::uint64_t>(Record.Version);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }

    status = ReadRecordDisposition(Record.Disposition);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }

    status = ReadData<std::uint32_t>(Record.Size);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }

    status = ReadData<std::int64_t>(Record.Debug_LsnValue);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::ReadRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogStream::RecordMetadata>& Array
#else
    /* [in] */ KArray<RecordMetadata>& Array
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;
    std::uint32_t recordCount = 0;

    oldReadIndex = _ReadIndex;
    status = ReadData<std::uint32_t>(recordCount);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    bool b;

    status = Array.Reserve(recordCount);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }
    
    b = Array.SetCount(recordCount);
    if (! b)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        _ReadIndex = oldReadIndex;
        return(status);             
    }

    for (std::uint32_t i = 0; (i < Array.Count()); i++)
    {
        status = ReadRecordMetadata(Array[i]);
        if (! ktl::status::succeeded(status))
        {
            _ReadIndex = oldReadIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}


ktl::StatusCode
RequestMarshaller::ReadKtlLogContainerIdArray(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogId>& Array
#else
    /* [in] */ KArray<KtlLogContainerId>& Array
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;
    std::uint32_t recordCount = 0;

    oldReadIndex = _ReadIndex;
    status = ReadData<std::uint32_t>(recordCount);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    bool b;

    status = Array.Reserve(recordCount);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }
    
    b = Array.SetCount(recordCount);
    if (! b)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        _ReadIndex = oldReadIndex;
        return(status);             
    }

    for (std::uint32_t i = 0; (i < Array.Count()); i++)
    {
        status = ReadKtlLogContainerId(Array[i]);
        if (! ktl::status::succeeded(status))
        {
            _ReadIndex = oldReadIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::ReadKtlLogStreamIdArray(
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogStreamId>& Array
#else
    /* [in] */ KArray<KtlLogStreamId>& Array
#endif
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;
    std::uint32_t recordCount = 0;

    oldReadIndex = _ReadIndex;
    status = ReadData<std::uint32_t>(recordCount);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    bool b;

    status = Array.Reserve(recordCount);
    if (! ktl::status::succeeded(status))
    {
        _ReadIndex = oldReadIndex;
        return(status);
    }
    
    b = Array.SetCount(recordCount);
    if (! b)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        _ReadIndex = oldReadIndex;
        return(status);             
    }

    for (std::uint32_t i = 0; (i < Array.Count()); i++)
    {
        status = ReadKtlLogStreamId(Array[i]);
        if (! ktl::status::succeeded(status))
        {
            _ReadIndex = oldReadIndex;
            return(status);
        }
    }

    return(STATUS_SUCCESS);
}

ktl::StatusCode
RequestMarshaller::ReadString(
    /* [out] */ KString::CSPtr& String
)
{
    ktl::StatusCode status;
    KString::SPtr str;
    
    status = ReadString(str);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }
    
    String = KString::CSPtr(str.RawPtr());
    return STATUS_SUCCESS;
}

ktl::StatusCode
RequestMarshaller::ReadString(
    /* [out] */ KString::SPtr& String
)
{
    ktl::StatusCode status;
    std::uint32_t oldReadIndex;
    std::uint32_t length = 0;

    oldReadIndex = _ReadIndex;

    status = ReadData<std::uint32_t>(length);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    if (length == 0)
    {
        String = nullptr;
    } else {
        String = KString::Create(GetThisAllocator(),
                                 length);
        if (! String)
        {
            _ReadIndex = oldReadIndex;
            KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
            return(STATUS_INSUFFICIENT_RESOURCES);
        }


        status = ReadBytes((std::uint8_t*)((void*)*String),
                           length * sizeof(opensf::utf16::code_unit),
                           sizeof(opensf::utf16::code_unit));
        if (! ktl::status::succeeded(status))
        {
            String = nullptr;
            _ReadIndex = oldReadIndex;
            return(status);
        }
        String->MeasureThis();
    }

    return(STATUS_SUCCESS);
}


RequestMarshaller::RequestMarshaller()
{
}

RequestMarshaller::RequestMarshaller(
    /* [in] */ std::uint32_t AllocationTag
    )
{
    _AllocationTag = AllocationTag;
}

RequestMarshaller::~RequestMarshaller()
{
}


