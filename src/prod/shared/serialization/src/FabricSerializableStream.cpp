// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cassert>
#include <cstring>
#include <Serialization.h>
#include "ByteCompressor.h"

import std;

using namespace Serialization;

template <class T>
struct BlittableValueTester
{
    static bool IsEmpty(T field, FabricSerializationTypes::Enum &)
    {
        return (field == 0);
    }

    static void MakeEmpty(T & field, FabricSerializationTypes::Enum)
    {
        field = 0;
    }
};

template <>
struct BlittableValueTester<bool>
{
    static bool IsEmpty(bool field, FabricSerializationTypes::Enum & metadata)
    {
        metadata = (field ? FabricSerializationTypes::BoolTrue : FabricSerializationTypes::BoolFalse);

        return true; // bools are always compressable
    }

    static void MakeEmpty(bool & field, FabricSerializationTypes::Enum metadata)
    {
        field = (metadata == FabricSerializationTypes::MakeEmpty(FabricSerializationTypes::BoolTrue) ? true : false);
    }
};

template <>
struct BlittableValueTester<opensf::guid>
{
    static bool IsEmpty(opensf::guid field, FabricSerializationTypes::Enum &)
    {
        return field == opensf::guid{};
    }

    static void MakeEmpty(opensf::guid & field, FabricSerializationTypes::Enum)
    {
        field = {};
    }
};

ktl::StatusCode FabricSerializableStream::Create(/* [out] */ IFabricSerializableStream ** outPtr, /* [in][optional] */ IFabricStreamUPtr && stream)
{
    FabricSerializableStream * ptr = nullptr;
    *outPtr = nullptr;

    if (stream)
    {
        ptr = _new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetPagedKtlAllocator()) FabricSerializableStream(std::move(stream));
    }
    else
    {
        ptr = _new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetPagedKtlAllocator()) FabricSerializableStream();
    }

    if (ptr == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    ktl::StatusCode status = ptr->Status();

    if (ktl::status::succeeded(status))
    {
        *outPtr = ptr;
    }
    else
    {
        _delete(ptr);
        ptr = nullptr;
    }

    return status;
}

FabricSerializableStream::FabricSerializableStream()
    : _stream(nullptr)
    , _lastMetadataPosition(0)
    , _noCopyIndex(0)
    , _RefCount(1)
{
    IFabricStream * streamPtr = nullptr;
    ktl::StatusCode status = FabricStream::Create(&streamPtr);

    if (ktl::status::is_error(status))
    {
        this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
    }
    else
    {
        this->_stream = IFabricStreamUPtr(streamPtr);
    }
}

FabricSerializableStream::FabricSerializableStream(IFabricStreamUPtr && stream)
    : _stream(nullptr)
    , _lastMetadataPosition(0)
    , _noCopyIndex(0)
    , _RefCount(1)
{
    // TODO: param of extension buffers

    if (stream)
    {
        this->_stream = std::move(stream);
    }
    else
    {
        // TODO: new error code
        this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
    }
}

FabricSerializableStream::~FabricSerializableStream()
{
    // Unique pointer takes care of _stream
}

ktl::StatusCode FabricSerializableStream::QueryInterface(
     /* [in] */ opensf::guid &,
    /* [out] */ void **Interface
    )
{
    *Interface = nullptr;

    return STATUS_SUCCESS;
}

std::uint32_t FabricSerializableStream::Size() const
{
    return _stream->Size();
}

std::int32_t FabricSerializableStream::AddRef()
{
    return ++_RefCount;
}

std::int32_t FabricSerializableStream::Release()
{
    std::int32_t result = --_RefCount;

    assert(result >= 0);

    if (result == 0)
    {
        _delete(this);
    }

    return result;
}

ktl::StatusCode FabricSerializableStream::WriteStartType()
{
    return this->WriteMetadata(FabricSerializationTypes::ScopeBegin);
}

ktl::StatusCode FabricSerializableStream::WriteEndType(/* [in][optional] */ FabricCompletionCallback completionCallback, /* [in][optional] */ void * state)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    if (completionCallback != nullptr)
    {
        status = this->_stream->AddCompletionCallback(completionCallback, state);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    // Check for unknown data
    ObjectContext * context;
    status = this->CurrentObjectContext(&context);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    FabricIOBuffer buffer;
    status = context->object_->GetUnknownData(context->currentScope_, buffer);

    if (status == (ktl::StatusCode)K_STATUS_NO_MORE_UNKNOWN_BUFFERS)
    {
        status = STATUS_SUCCESS;
    }
    else
    {
        if (ktl::status::is_error(status))
        {
            return status;
        }

        if (buffer.length > 0)
        {
            status = this->_stream->WriteBytes(buffer.length, buffer.buffer);

            if (ktl::status::is_error(status))
            {
                return status;
            }
        }
    }

    // Advance the next scope
    ++context->currentScope_;

    return this->WriteMetadata(FabricSerializationTypes::ScopeEnd);
}

ktl::StatusCode FabricSerializableStream::ReadStartType()
{
    FabricSerializationTypes::Enum metadata;

    ktl::StatusCode status = this->ReadMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (metadata != FabricSerializationTypes::ScopeBegin)
    {
        if (metadata == FabricSerializationTypes::ObjectEnd)
        {
            status = this->SeekToLastMetadataPosition();

            if (ktl::status::is_error(status))
            {
                return status;
            }

            return K_STATUS_SCOPE_END;
        }

        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadEndType()
{
    FabricSerializationTypes::Enum metadata;

    ktl::StatusCode status = this->ReadMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (metadata != FabricSerializationTypes::ScopeEnd)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        if (metadata == FabricSerializationTypes::ObjectEnd)
        {
            return K_STATUS_SCOPE_END;
        }

        status = this->ReadUnknownData();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        // Try reading metadata again as it should be ScopeEnd now
        status = this->ReadMetadata(metadata);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        if (metadata != FabricSerializationTypes::ScopeEnd)
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }
    }

    // Advance the next scope
    ObjectContext * context;
    status = this->CurrentObjectContext(&context);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    ++context->currentScope_;

    return K_STATUS_SCOPE_END;
}

ktl::StatusCode FabricSerializableStream::WriteSerializable(/* [in] */ IFabricSerializable * object)
{
    ktl::StatusCode status;

    if (object == nullptr)
    {
        return STATUS_INVALID_PARAMETER;
    }

    status = this->PushObject(object);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteMetadata(FabricSerializationTypes::Object);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    ObjectHeader header;
    // The wire format includes the alignment padding after the flags byte.
    std::memset(&header, 0, sizeof(header));

    // reserve the header spot and flags
    std::uint32_t headerPosition = this->_stream->get_Position();
    status = this->_stream->WriteBytes(sizeof(ObjectHeader), &header);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    FabricTypeInformation typeInfo = {0};

    // get the type information
    status = object->GetTypeInformation(typeInfo);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (typeInfo.length > 0 && typeInfo.buffer != nullptr)
    {
        header.flags = static_cast<HeaderFlags>(header.flags | HeaderFlags::ContainsTypeInformation);

        status = this->WriteUInt32WithNoMetaData(typeInfo.length);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        status = this->_stream->WriteBytes(typeInfo.length, typeInfo.buffer);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    status = object->Write(this);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteUnknownDataInExtraScopes();

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteMetadata(FabricSerializationTypes::ObjectEnd);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    // Update header with the bytes written
    header.size = this->_stream->get_Position() - headerPosition;

    // Seek back to the correct spot, blit bytes, and seek to the end
    status = this->_stream->Seek(headerPosition);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->_stream->WriteBytes(sizeof(header), &header);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    IFabricSerializable * poppedPtr;
    status = this->PopObject(&poppedPtr);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    assert(object == poppedPtr);

    if (!_objectStack.empty() && ((header.flags & HeaderFlags::ContainsExtensionData) == HeaderFlags::ContainsExtensionData))
    {
        // We just wrote a child object, update current flags with anything useful
        ObjectContext * contextPtr = nullptr;

        status = this->CurrentObjectContext(&contextPtr);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        contextPtr->header_.flags = static_cast<HeaderFlags>(contextPtr->header_.flags | header.flags);
    }

    return this->_stream->SeekToEnd();
}

ktl::StatusCode FabricSerializableStream::ReadSerializable(/* [in] */ IFabricSerializable * object)
{
    ktl::StatusCode status;

    if (object == nullptr)
    {
        return STATUS_INVALID_PARAMETER;
    }

    FabricSerializationTypes::Enum readMetadata;

    status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (readMetadata != FabricSerializationTypes::Object)
    {
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    std::uint32_t headerPosition = this->_stream->get_Position();

    ObjectHeader header;
    FabricTypeInformation typeInfo = {0};

    status = this->_stream->ReadBytes(sizeof(ObjectHeader), &header);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if ((header.flags & HeaderFlags::ContainsTypeInformation) == HeaderFlags::ContainsTypeInformation)
    {
        // We don't need the information here, but we need to advance the stream anyway

        status = this->ReadUInt32WithNoMetaData(typeInfo.length);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        if (typeInfo.length == 0)
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        std::uint32_t position =  this->_stream->get_Position();

        status = this->_stream->Seek(position + typeInfo.length);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        typeInfo.Clear();
    }

    ObjectContext context(object, header, headerPosition);

    return this->ReadSerializableInternal(object, context);
}

ktl::StatusCode FabricSerializableStream::ReadSerializableAsPointer(/* [out] */ IFabricSerializable ** pointer, /* [in] */ FabricActivatorFunction activator)
{
    if (pointer == nullptr)
    {
        return STATUS_INVALID_PARAMETER;
    }

    *pointer = nullptr;

    if (activator == nullptr)
    {
        return STATUS_INVALID_PARAMETER;
    }

    IFabricSerializable * object = nullptr;
    ktl::StatusCode status;

    FabricSerializationTypes::Enum readMetadata;

    status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (readMetadata != FabricSerializationTypes::Object)
    {
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    std::uint32_t headerPosition = this->_stream->get_Position();

    ObjectHeader header;
    FabricTypeInformation typeInfo = {0};

    status = this->_stream->ReadBytes(sizeof(ObjectHeader), &header);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if ((header.flags & HeaderFlags::ContainsTypeInformation) == HeaderFlags::ContainsTypeInformation)
    {
        status = this->ReadUInt32WithNoMetaData(typeInfo.length);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        if ((typeInfo.length == 0) || (typeInfo.length > FabricTypeInformation::LengthMax))
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        if ((0 < _stream->Size()) && (_stream->Size() < typeInfo.length))
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        std::uint8_t temporaryBuffer[4];
        std::unique_ptr<std::uint8_t[]> temporaryBufferUPtr;
        std::uint8_t* bufferPtr;
        if (typeInfo.length <= sizeof(temporaryBuffer))
        {
            bufferPtr = temporaryBuffer;
        }
        else
        {
            temporaryBufferUPtr.reset(new (std::nothrow) std::uint8_t[typeInfo.length]);
            bufferPtr = temporaryBufferUPtr.get();
            if (!bufferPtr)
            {
                return STATUS_INSUFFICIENT_RESOURCES;
            }

        }

        status = this->_stream->ReadBytes(typeInfo.length, bufferPtr);
        if (ktl::status::is_error(status))
        {
            return status;
        }

        typeInfo.buffer = bufferPtr;
        object = activator(typeInfo);

        typeInfo.Clear();
    }
    else
    {
        // Create with no type info
        object = activator(typeInfo);
    }

    if (object == nullptr)
    {
        return K_STATUS_OBJECT_ACTIVATION_FAILED;
    }

    // Give ownership of the object to the caller
    *pointer = object;

    ObjectContext context(object, header, headerPosition);

    return this->ReadSerializableInternal(object, context);
}

ktl::StatusCode FabricSerializableStream::ReadSerializableInternal(/* [in] */ IFabricSerializable * object,  /* [in] */ ObjectContext context)
{
    ktl::StatusCode status;

    if (object == nullptr)
    {
        return STATUS_INVALID_PARAMETER;
    }
        
    //defect 1178748 when V2 stream is de-serialized as V1 for more than 1 times, UnknowData grows each time. 
    object->ClearUnknownData(); 

    status = this->PushObject(object);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = object->Read(static_cast<IFabricSerializableStream*>(this));

    if (ktl::status::is_error(status))
    {
        return status;
    }

    FabricSerializationTypes::Enum readEndMetadata;

    status = this->ReadMetadata(readEndMetadata);

    // Reading returned a scope end which means data was missing
    //bool readOldVersion = (status == K_STATUS_SCOPE_END);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    // There must still be unknown data in other scopes
    while (readEndMetadata != FabricSerializationTypes::ObjectEnd)
    {
        // This will walk the unknown scope
        status = this->ReadEndType();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        status = this->ReadMetadata(readEndMetadata);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    IFabricSerializable * poppedPtr;
    status = this->PopObject(&poppedPtr);

    assert(poppedPtr == object);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    std::uint32_t extraBytes = 0;
    extraBytes = context.header_.size - (this->_stream->get_Position() - context.headerPosition_);
    if (extraBytes != 0)
    {
        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::WriteSerializableArray(/* [in][size_is(count)] */ IFabricSerializable ** field, /* [in] */ std::uint32_t count)
{
    FabricSerializationTypes::Enum metadata = FabricSerializationTypes::MakeArray(FabricSerializationTypes::Object);

    if (count == 0)
    {
        return this->WriteMetadata(FabricSerializationTypes::MakeEmpty(metadata));
    }

    ktl::StatusCode status = this->WriteMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteUInt32WithNoMetaData(count);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    for (std::uint32_t i = 0; i < count; ++i)
    {
        status = this->WriteSerializable(field[i]);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadSerializableArray(IFabricSerializable ** field, std::uint32_t & count)
{
    return this->ReadSerializableArrayInternal(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadSerializableArrayInternal(IFabricSerializable ** field, std::uint32_t & count, bool noRead)
{
    size_t typeSize = sizeof(std::uint32_t) + 1; // size of length field + 1

    if ((field != nullptr) && ((*field) != nullptr))
    {
        FabricTypeInformation typeInfo = {};
        ktl::StatusCode status = (**field).GetTypeInformation(typeInfo);
        if (ktl::status::succeeded(status) && (typeInfo.length > 0))
        {
            typeSize = sizeof(std::uint32_t) + typeInfo.length; // size of length field + object size
        }
    }

    if ((0 < _stream->Size()) && (_stream->Size() < (typeSize * count)))
    {
        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    FabricSerializationTypes::Enum baseMetadata = FabricSerializationTypes::Object;
    FabricSerializationTypes::Enum readMetadata = FabricSerializationTypes::Object;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (!FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        count = 0;
        return STATUS_SUCCESS;
    }

    std::uint32_t readItemCount;
    status = this->ReadUInt32WithNoMetaData(readItemCount);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (count < readItemCount && !noRead)
    {
        count = readItemCount;
        if ((0 < _stream->Size()) && (_stream->Size() < (typeSize * count)))
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        status = this->SeekToLastMetadataPosition();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        return K_STATUS_BUFFER_TOO_SMALL;
    }

    count = readItemCount;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        if (!noRead)
        {
            status = this->ReadSerializable(field[i]);
        }
        else
        {
            status = this->ReadUnknownObject();
        }

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadRawBytes(/* [in] */ std::uint32_t size, /* [out][size_is(size)] */ void * destination)
{
    return this->_stream->ReadBytes(size, destination);
}

ktl::StatusCode FabricSerializableStream::WriteRawBytes(std::uint32_t size, void const* source)
{
    return _stream->WriteBytes(size, source);
}

ktl::StatusCode FabricSerializableStream::WriteBool(/* [in] */ bool field)
{
    return this->WriteBlittableValue<bool, FabricSerializationTypes::Bool>(field);
}

ktl::StatusCode FabricSerializableStream::ReadBool(/* [out] */ bool & field)
{
    return this->ReadBlittableValue<bool, FabricSerializationTypes::Bool>(field);
}

ktl::StatusCode FabricSerializableStream::WriteBoolArray(bool * field, std::uint32_t count)
{
    return this->WriteBlittableArray<bool, FabricSerializationTypes::Bool>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadBoolArray(bool * field, std::uint32_t & count)
{
    return this->ReadBlittableArray<bool, FabricSerializationTypes::Bool>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteChar(/* [in] */ char field)
{
    return this->WriteBlittableValue<char, FabricSerializationTypes::Char>(field);
}

ktl::StatusCode FabricSerializableStream::ReadChar(/* [out] */ char & field)
{
    return this->ReadBlittableValue<char, FabricSerializationTypes::Char>(field);
}

ktl::StatusCode FabricSerializableStream::WriteCharArray(char * field, std::uint32_t count)
{
    return this->WriteBlittableArray<char, FabricSerializationTypes::Char>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadCharArray(char * field, std::uint32_t & count)
{
    return this->ReadBlittableArray<char, FabricSerializationTypes::Char>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteUChar(/* [in] */ std::uint8_t field)
{
    return this->WriteBlittableValue<std::uint8_t, FabricSerializationTypes::UChar>(field);
}

ktl::StatusCode FabricSerializableStream::ReadUChar(/* [out] */ std::uint8_t & field)
{
    return this->ReadBlittableValue<std::uint8_t, FabricSerializationTypes::UChar>(field);
}

ktl::StatusCode FabricSerializableStream::WriteUCharArray(std::uint8_t * field, std::uint32_t count)
{
    return this->WriteBlittableArray<std::uint8_t, FabricSerializationTypes::UChar>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadUCharArray(std::uint8_t * field, std::uint32_t & count)
{
    return this->ReadBlittableArray<std::uint8_t, FabricSerializationTypes::UChar>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteShort(/* [in] */ std::int16_t field)
{
    return this->WriteCompressableValue<std::int16_t, FabricSerializationTypes::Short, SignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::ReadShort(/* [out] */ std::int16_t & field)
{
    return this->ReadCompressableValue<std::int16_t, FabricSerializationTypes::Short, SignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::WriteShortArray(std::int16_t * field, std::uint32_t count)
{
    return this->WriteCompressableArray<std::int16_t, FabricSerializationTypes::Short, SignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadShortArray(std::int16_t * field, std::uint32_t & count)
{
    return this->ReadCompressableArray<std::int16_t, FabricSerializationTypes::Short, SignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteUShort(/* [in] */ std::uint16_t field)
{
    return this->WriteCompressableValue<std::uint16_t, FabricSerializationTypes::UShort, UnsignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::ReadUShort(/* [out] */ std::uint16_t & field)
{
    return this->ReadCompressableValue<std::uint16_t, FabricSerializationTypes::UShort, UnsignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::WriteUShortArray(std::uint16_t * field, std::uint32_t count)
{
    return this->WriteCompressableArray<std::uint16_t, FabricSerializationTypes::UShort, UnsignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadUShortArray(std::uint16_t * field, std::uint32_t & count)
{
    return this->ReadCompressableArray<std::uint16_t, FabricSerializationTypes::UShort, UnsignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteInt32(/* [in] */ std::int32_t field)
{
    return this->WriteCompressableValue<std::int32_t, FabricSerializationTypes::Int32, SignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::ReadInt32(/* [out] */ std::int32_t & field)
{
    return this->ReadCompressableValue<std::int32_t, FabricSerializationTypes::Int32, SignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::WriteInt32Array(std::int32_t * field, std::uint32_t count)
{
    return this->WriteCompressableArray<std::int32_t, FabricSerializationTypes::Int32, SignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadInt32Array(std::int32_t * field, std::uint32_t & count)
{
    return this->ReadCompressableArray<std::int32_t, FabricSerializationTypes::Int32, SignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteUInt32(/* [in] */ std::uint32_t field)
{
    return this->WriteCompressableValue<std::uint32_t, FabricSerializationTypes::UInt32, UnsignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::ReadUInt32(/* [out] */ std::uint32_t & field)
{
    return this->ReadCompressableValue<std::uint32_t, FabricSerializationTypes::UInt32, UnsignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::WriteUInt32Array(std::uint32_t * field, std::uint32_t count)
{
    return this->WriteCompressableArray<std::uint32_t, FabricSerializationTypes::UInt32, UnsignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadUInt32Array(std::uint32_t * field, std::uint32_t & count)
{
    return this->ReadCompressableArray<std::uint32_t, FabricSerializationTypes::UInt32, UnsignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteInt64(/* [in] */ std::int64_t field)
{
    return this->WriteCompressableValue<std::int64_t, FabricSerializationTypes::Int64, SignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::ReadInt64(/* [out] */ std::int64_t & field)
{
    return this->ReadCompressableValue<std::int64_t, FabricSerializationTypes::Int64, SignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::WriteInt64Array(std::int64_t * field, std::uint32_t count)
{
    return this->WriteCompressableArray<std::int64_t, FabricSerializationTypes::Int64, SignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadInt64Array(std::int64_t * field, std::uint32_t & count)
{
    return this->ReadCompressableArray<std::int64_t, FabricSerializationTypes::Int64, SignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteUInt64(/* [in] */ std::uint64_t field)
{
    return this->WriteCompressableValue<std::uint64_t, FabricSerializationTypes::UInt64, UnsignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::ReadUInt64(/* [out] */ std::uint64_t & field)
{
    return this->ReadCompressableValue<std::uint64_t, FabricSerializationTypes::UInt64, UnsignedByteCompressor>(field);
}

ktl::StatusCode FabricSerializableStream::WriteUInt64Array(std::uint64_t * field, std::uint32_t count)
{
    return this->WriteCompressableArray<std::uint64_t, FabricSerializationTypes::UInt64, UnsignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadUInt64Array(std::uint64_t * field, std::uint32_t & count)
{
    return this->ReadCompressableArray<std::uint64_t, FabricSerializationTypes::UInt64, UnsignedByteCompressor>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteGuid(/* [in] */ opensf::guid field)
{
    return this->WriteBlittableValue<opensf::guid, FabricSerializationTypes::Guid>(field);
}

ktl::StatusCode FabricSerializableStream::ReadGuid(/* [out] */ opensf::guid & field)
{
    return this->ReadBlittableValue<opensf::guid, FabricSerializationTypes::Guid>(field);
}

ktl::StatusCode FabricSerializableStream::WriteGuidArray(opensf::guid * field, std::uint32_t count)
{
    return this->WriteBlittableArray<opensf::guid, FabricSerializationTypes::Guid>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadGuidArray(opensf::guid * field, std::uint32_t & count)
{
    return this->ReadBlittableArray<opensf::guid, FabricSerializationTypes::Guid>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteDouble(/* [in] */ double field)
{
    return this->WriteBlittableValue<double, FabricSerializationTypes::Double>(field);
}

ktl::StatusCode FabricSerializableStream::ReadDouble(/* [out] */ double & field)
{
    return this->ReadBlittableValue<double, FabricSerializationTypes::Double>(field);
}

ktl::StatusCode FabricSerializableStream::WriteDoubleArray(/* [in] */ double * field, /* [in] */ std::uint32_t count)
{
    return this->WriteBlittableArray<double, FabricSerializationTypes::Double>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadDoubleArray(double * field, std::uint32_t & count)
{
    return this->ReadBlittableArray<double, FabricSerializationTypes::Double>(field, count);
}

ktl::StatusCode FabricSerializableStream::WriteString(/* [in] */ opensf::utf16::code_unit * field, /* [in] */ std::uint32_t count)
{
    return this->WriteBlittableArray<opensf::utf16::code_unit, FabricSerializationTypes::WString>(field, count);
}

ktl::StatusCode FabricSerializableStream::ReadString(opensf::utf16::code_unit * field, std::uint32_t & count)
{
    return this->ReadBlittableArray<opensf::utf16::code_unit, FabricSerializationTypes::WString>(field, count);
}

ktl::StatusCode FabricSerializableStream::WritePointer(/* [in] */ IFabricSerializable * field)
{
    FabricSerializationTypes::Enum metadata = FabricSerializationTypes::Pointer;

    if (field == nullptr)
    {
        return this->WriteMetadata(FabricSerializationTypes::MakeEmpty(metadata));
    }

    ktl::StatusCode status = this->WriteMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteSerializable(field);

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadPointer(IFabricSerializable ** field, /* [in] */ FabricActivatorFunction activator)
{
    FabricSerializationTypes::Enum baseMetadata = FabricSerializationTypes::Pointer;
    FabricSerializationTypes::Enum readMetadata = FabricSerializationTypes::Pointer;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        *field = nullptr;
        return STATUS_SUCCESS;
    }

    status = this->ReadSerializableAsPointer(field, activator);

    return status;
}

ktl::StatusCode FabricSerializableStream::WritePointerArray(/* [in][size_is(count)] */ IFabricSerializable ** field, /* [in] */ std::uint32_t count)
{
    FabricSerializationTypes::Enum metadata = FabricSerializationTypes::MakeArray(FabricSerializationTypes::Pointer);

    if (count == 0)
    {
        return this->WriteMetadata(FabricSerializationTypes::MakeEmpty(metadata));
    }

    ktl::StatusCode status = this->WriteMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteUInt32WithNoMetaData(count);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    for (std::uint32_t i = 0; i < count; ++i)
    {
        if (field[i] == nullptr)
        {
            status = this->WriteMetadata(FabricSerializationTypes::MakeEmpty(FabricSerializationTypes::Pointer));
        }
        else
        {
            status = this->WriteMetadata(FabricSerializationTypes::Pointer);

            if (ktl::status::is_error(status))
            {
                return status;
            }

            status = this->WriteSerializable(field[i]);
        }

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadPointerArray(IFabricSerializable ** field, FabricActivatorFunction activator, std::uint32_t & count)
{
    return this->ReadPointerArrayInternal(field, activator, count);
}

ktl::StatusCode FabricSerializableStream::ReadPointerArrayInternal(IFabricSerializable ** field, FabricActivatorFunction activator, std::uint32_t & count, bool noRead)
{
    if ((0 < _stream->Size()) && (_stream->Size() < (sizeof(void*) * count)))
    {
        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    FabricSerializationTypes::Enum baseMetadata = FabricSerializationTypes::Pointer;
    FabricSerializationTypes::Enum readMetadata = FabricSerializationTypes::Pointer;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);
    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (!FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        count = 0;
        return STATUS_SUCCESS;
    }

    std::uint32_t readItemCount;
    status = this->ReadUInt32WithNoMetaData(readItemCount);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (count < readItemCount && !noRead)
    {
        count = readItemCount;
        if ((0 < _stream->Size()) && (_stream->Size() < (sizeof(void*) * count)))
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        status = this->SeekToLastMetadataPosition();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        return K_STATUS_BUFFER_TOO_SMALL;
    }

    count = readItemCount;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        FabricSerializationTypes::Enum pointerMetadata;
        status = this->ReadMetadata(pointerMetadata);

        if (!FabricSerializationTypes::IsOfBaseType(pointerMetadata, FabricSerializationTypes::Pointer))
        {
            return K_STATUS_UNEXPECTED_METADATA_READ;
        }

        if (FabricSerializationTypes::IsEmpty(pointerMetadata))
        {
            if (!noRead)
            {
                field[i] = nullptr;
            }
        }
        else
        {
            if (!noRead)
            {
                status = this->ReadSerializableAsPointer( &(field[i]), activator);
            }
            else
            {
                status = this->ReadUnknownObject();
            }

            if (ktl::status::is_error(status))
            {
                return status;
            }
        }
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::WriteByteArrayNoCopy(/* [in] */ FabricIOBuffer const * buffers, /* [in] */ std::uint32_t count, /* [in] */ std::uint32_t)
{
    FabricSerializationTypes::Enum metadata = FabricSerializationTypes::ByteArrayNoCopy;

    ObjectContext * contextPtr = nullptr;

    ktl::StatusCode status = this->CurrentObjectContext(&contextPtr);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    contextPtr->header_.flags = static_cast<HeaderFlags>(contextPtr->header_.flags | HeaderFlags::ContainsExtensionData);

    if (count == 0)
    {
        return this->WriteMetadata(FabricSerializationTypes::MakeEmpty(metadata));
    }

    status = this->WriteMetadata(metadata);

    // TODO: flags?

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteUInt32WithNoMetaData(count);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    for (std::uint32_t i = 0; i < count; ++i)
    {
        // TODO: increment index, do we need interlocked or is volatile good enough since this should be single threaded?
        //LONG index = InterLockedIncrement(&this->_noCopyIndex);

        std::int32_t index = this->_noCopyIndex;
        ++this->_noCopyIndex;

        status = this->WriteUInt32WithNoMetaData(index);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        status = this->_stream->WriteBytesNoCopy(buffers[i].length, buffers[i].buffer);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadByteArrayNoCopy(FabricIOBuffer * bytes, std::uint32_t & count)
{
    FabricSerializationTypes::Enum readMetadata;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (readMetadata == FabricSerializationTypes::MakeEmpty(FabricSerializationTypes::ByteArrayNoCopy))
    {
        count = 0;
        return STATUS_SUCCESS;
    }

    if (readMetadata != FabricSerializationTypes::ByteArrayNoCopy)
    {
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    std::uint32_t readCount;
    status = this->ReadUInt32WithNoMetaData(readCount);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (count < readCount)
    {
        count = readCount;

        status = this->SeekToLastMetadataPosition();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        return K_STATUS_BUFFER_TOO_SMALL;
    }

    count = readCount;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        std::uint32_t index;
        status = this->ReadUInt32WithNoMetaData(index);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        status = this->_stream->ReadBytesNoCopy(index, bytes[i]);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::SeekToBegin()
{
    return this->_stream->Seek(0);
}

ktl::StatusCode FabricSerializableStream::SeekToEnd()
{
    return this->_stream->SeekToEnd();
}

ktl::StatusCode FabricSerializableStream::Seek(std::uint32_t offset)
{
    return this->_stream->Seek(offset);
}

std::uint32_t FabricSerializableStream::Position() const
{
    return _stream->get_Position();
}

ktl::StatusCode FabricSerializableStream::GetNextBuffer(/* [out] */ FabricIOBuffer & buffer, /* [out] */ bool & isExtensionData)
{
    return this->_stream->GetNextBuffer(buffer, isExtensionData);
}

ktl::StatusCode FabricSerializableStream::GetAllBuffers(/* [out] */ FabricIOBuffer* bufferArray, /* [in][out] */ size_t & count) const
{
    return _stream->GetAllBuffers(bufferArray, count);
}

ktl::StatusCode FabricSerializableStream::InvokeCallbacks()
{
    return this->_stream->InvokeCompletionCallbacks();
}

ktl::StatusCode FabricSerializableStream::WriteUInt32WithNoMetaData(/* [in] */ std::uint32_t value)
{
    const std::uint32_t Size = MAX_COMPRESSION_SIZE(sizeof(std::uint32_t));
    std::uint8_t buffer[Size];

    std::uint32_t compressedBytesCount = UnsignedByteCompressor::Compress<std::uint32_t>(value, buffer);

    if (compressedBytesCount == 0)
    {
        // Since there is no metadata to indicate empty we have to write at least one byte
        buffer[Size-1] = 0;
        compressedBytesCount = 1;
    }

    return this->_stream->WriteBytes(compressedBytesCount, buffer + Size - compressedBytesCount);
}

ktl::StatusCode FabricSerializableStream::ReadUInt32WithNoMetaData(/* [out] */ std::uint32_t & value)
{ 
    return UnsignedByteCompressor::ReadAndUncompress<std::uint32_t>(this, value);
}

ktl::StatusCode FabricSerializableStream::WriteMetadata(/* [in] */ FabricSerializationTypes::Enum value)
{
    return this->_stream->WriteBytes(sizeof(value), &value);
}

ktl::StatusCode FabricSerializableStream::ReadMetadata(/* [out] */ FabricSerializationTypes::Enum & value)
{
    std::uint32_t position = this->_stream->get_Position();

    ktl::StatusCode status = this->_stream->ReadBytes(sizeof(value), &value);

    if (ktl::status::succeeded(status))
    {
        this->_lastMetadataPosition = position;
    }

    if (value == FabricSerializationTypes::ScopeEnd || value == FabricSerializationTypes::ObjectEnd)
    {
        return K_STATUS_SCOPE_END;
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::SeekToLastMetadataPosition()
{
    return this->_stream->Seek(this->_lastMetadataPosition);
}

ktl::StatusCode FabricSerializableStream::SkipCompressedValue(/* [in] */ std::uint32_t maxedSkippedBytes)
{       
    std::uint8_t byteTemp = 0;

    ktl::StatusCode status = STATUS_SUCCESS;

    for (std::uint32_t i = 0; i < maxedSkippedBytes; ++i)
    {
        status = this->_stream->ReadBytes(1, &byteTemp);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        if ((byteTemp & MASK_MOREDATA) == 0)
        {
            // last byte
            return status;
        }
    }

    // we have read the max number of bytes but not the end byte yet...
    return K_STATUS_INVALID_STREAM_FORMAT;
}

ktl::StatusCode FabricSerializableStream::ReadUnknownData()
{
    // This method will read unknown data like real data and simply blit the contents when ScopeEnd is found.

    FabricSerializationTypes::Enum expectedMetaData = FabricSerializationTypes::ScopeEnd;
    FabricSerializationTypes::Enum readMetadata = FabricSerializationTypes::ScopeEnd;

    ktl::StatusCode status;

    std::uint32_t positionOfStart = this->_stream->get_Position();

    status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    while (readMetadata != expectedMetaData)
    {
        if (ktl::status::is_error(status))
        {
            return status;
        }

        if (FabricSerializationTypes::IsEmpty(readMetadata))
        {
            if (readMetadata == FabricSerializationTypes::MakeEmpty(FabricSerializationTypes::ByteArrayNoCopy))
            {
                return K_STATUS_INVALID_UNKNOWN_EXTENSION_BUFFERS;
            }

            // shouldn't be anything left to read for this metadata, read next metadata
        }
        else
        {
            // Reset so we can call the regular read methods
            status = this->SeekToLastMetadataPosition();

            if (ktl::status::is_error(status))
            {
                return status;
            }

            if (FabricSerializationTypes::IsArray(readMetadata))
            {
                status = this->ReadUnknownDataArray(readMetadata);
            }
            else
            {
                status = this->ReadUnknownDataSingleValue(readMetadata);
            }
        }

        if (ktl::status::is_error(status))
        {
            return status;
        }

        // issue another read
        status = this->ReadMetadata(readMetadata);
    }

    std::uint32_t positionOfEnd = this->_stream->get_Position();
    std::uint32_t sizeOfUnknownData = positionOfEnd - positionOfStart - (sizeof(FabricSerializationTypes::ScopeEnd)); // Do not include the scope ending

    status = this->_stream->Seek(positionOfStart);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if ((0 < _stream->Size()) && ( _stream->Size() < sizeOfUnknownData))
    {
        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    std::unique_ptr<std::uint8_t[]> unknownDataBufferUPtr(new (std::nothrow) std::uint8_t[sizeOfUnknownData]);
    if (!unknownDataBufferUPtr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = this->_stream->ReadBytes(sizeOfUnknownData, unknownDataBufferUPtr.get());

    if (ktl::status::is_error(status))
    {
        return status;
    }

    FabricIOBuffer buffer(unknownDataBufferUPtr.get(), sizeOfUnknownData);

    ObjectContext * context;
    status = this->CurrentObjectContext(&context);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    // Unknown data has been read and we should be at the start of a new scope or end of object

    return context->object_->SetUnknownData(context->currentScope_, buffer);
}

ktl::StatusCode FabricSerializableStream::ReadUnknownDataSingleValue(FabricSerializationTypes::Enum readMetadata)
{
    ktl::StatusCode status = K_STATUS_UNEXPECTED_METADATA_READ;

    if (FabricSerializationTypes::Bool == readMetadata)
    {
        bool temp;
        status = this->ReadBool(temp);
    }
    else if (FabricSerializationTypes::Char == readMetadata)
    {
        char temp;
        status = this->ReadChar(temp);
    }
    else if (FabricSerializationTypes::UChar == readMetadata)
    {
        std::uint8_t temp;
        status = this->ReadUChar(temp);
    }
    else if (FabricSerializationTypes::Short == readMetadata)
    {
        std::int16_t temp;
        status = this->ReadShort(temp);
    }
    else if (FabricSerializationTypes::UShort == readMetadata)
    {
        std::uint16_t temp;
        status = this->ReadUShort(temp);
    }
    else if (FabricSerializationTypes::Int32 == readMetadata)
    {
        std::int32_t temp;
        status = this->ReadInt32(temp);
    }
    else if (FabricSerializationTypes::UInt32 == readMetadata)
    {
        std::uint32_t temp;
        status = this->ReadUInt32(temp);
    }
    else if (FabricSerializationTypes::Int64 == readMetadata)
    {
        std::int64_t temp;
        status = this->ReadInt64(temp);
    }
    else if (FabricSerializationTypes::UInt64 == readMetadata)
    {
        std::uint64_t temp;
        status = this->ReadUInt64(temp);
    }
    else if (FabricSerializationTypes::Guid == readMetadata)
    {
        opensf::guid temp;
        status = this->ReadGuid(temp);
    }
    else if (FabricSerializationTypes::Double == readMetadata)
    {
        double temp;
        status = this->ReadDouble(temp);
    }
    else if (FabricSerializationTypes::Pointer == readMetadata)
    {
        // We have a non empty pointer
        status = this->ReadMetadata(readMetadata);

        if (ktl::status::succeeded(status))
        {
            status = this->ReadUnknownObject();
        }
    }
    else if (FabricSerializationTypes::Object == readMetadata)
    {
        status = this->ReadUnknownObject();
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadUnknownDataArray(FabricSerializationTypes::Enum readMetadata)
{
    ktl::StatusCode status = K_STATUS_UNEXPECTED_METADATA_READ;
    std::uint32_t count = 0;

    if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Bool))
    {
        status = this->ReadBlittableArray<bool, FabricSerializationTypes::Bool>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Char))
    {
        status = this->ReadBlittableArray<char, FabricSerializationTypes::Char>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::UChar))
    {
        status = this->ReadBlittableArray<std::uint8_t, FabricSerializationTypes::UChar>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Short))
    {
        status = this->ReadCompressableArray<std::int16_t, FabricSerializationTypes::Short, SignedByteCompressor>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::UShort))
    {
        status = this->ReadCompressableArray<std::uint16_t, FabricSerializationTypes::UShort, UnsignedByteCompressor>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Int32))
    {
        status = this->ReadCompressableArray<std::int32_t, FabricSerializationTypes::Int32, SignedByteCompressor>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::UInt32))
    {
        status = this->ReadCompressableArray<std::uint32_t, FabricSerializationTypes::UInt32, UnsignedByteCompressor>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Int64))
    {
        status = this->ReadCompressableArray<std::int64_t, FabricSerializationTypes::Int64, SignedByteCompressor>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::UInt64))
    {
        status = this->ReadCompressableArray<std::uint64_t, FabricSerializationTypes::UInt64, UnsignedByteCompressor>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Double))
    {
        status = this->ReadBlittableArray<double, FabricSerializationTypes::Double>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Guid))
    {
        status = this->ReadBlittableArray<opensf::guid, FabricSerializationTypes::Guid>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::WString))
    {
        status = this->ReadBlittableArray<opensf::utf16::code_unit, FabricSerializationTypes::WString>(nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Pointer))
    {
        status = this->ReadPointerArrayInternal(nullptr, nullptr, count, true);
    }
    else if (FabricSerializationTypes::IsOfBaseType(readMetadata, FabricSerializationTypes::Object))
    {
        status = this->ReadSerializableArrayInternal(nullptr, count, true);
    }
    else if (FabricSerializationTypes::ByteArrayNoCopy == readMetadata)
    {
        status = K_STATUS_INVALID_UNKNOWN_EXTENSION_BUFFERS;
    }

    return status;
}

ktl::StatusCode FabricSerializableStream::ReadUnknownObject()
{
    FabricSerializationTypes::Enum readMetadata;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (readMetadata != FabricSerializationTypes::Object)
    {
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    std::uint32_t headerPosition = this->_stream->get_Position();

    ObjectHeader header;

    status = this->_stream->ReadBytes(sizeof(header), &header);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if ((header.flags & HeaderFlags::ContainsExtensionData) == HeaderFlags::ContainsExtensionData)
    {
        return K_STATUS_INVALID_UNKNOWN_EXTENSION_BUFFERS;
    }

    // We have the header, skip the whole thing
    return this->_stream->Seek(headerPosition + header.size);
}

template <class T, FabricSerializationTypes::Enum ST>
ktl::StatusCode FabricSerializableStream::WriteBlittableValue(/* [in] */ T field)
{
    FabricSerializationTypes::Enum metadata = ST;

    if (BlittableValueTester<T>::IsEmpty(field, metadata))
    {
        return this->WriteMetadata(FabricSerializationTypes::MakeEmpty(metadata));
    }

    ktl::StatusCode status = this->WriteMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    return this->_stream->WriteBytes(sizeof(T), &field);
}

template <class T, FabricSerializationTypes::Enum ST>
ktl::StatusCode FabricSerializableStream::ReadBlittableValue(T & field)
{
    FabricSerializationTypes::Enum baseMetadata = ST;
    FabricSerializationTypes::Enum readMetadata = ST;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        BlittableValueTester<T>::MakeEmpty(field, readMetadata);

        return status;
    }

    return this->_stream->ReadBytes(sizeof(T), &field);
}

template <class T, FabricSerializationTypes::Enum ST>
ktl::StatusCode FabricSerializableStream::WriteBlittableArray(/* [in] */ T * field, /* [in] */ std::uint32_t count)
{
    FabricSerializationTypes::Enum metadata = FabricSerializationTypes::MakeArray(ST);

    if (count == 0)
    {
        metadata = FabricSerializationTypes::MakeEmpty(metadata);
        return this->WriteMetadata(metadata);
    }

    ktl::StatusCode status = this->WriteMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    status = this->WriteUInt32WithNoMetaData(count);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    return this->_stream->WriteBytes(sizeof(T) * count, field);
}

template <class T, FabricSerializationTypes::Enum ST>
ktl::StatusCode FabricSerializableStream::ReadBlittableArray(T * field, std::uint32_t & count, bool noRead)
{
    if ((0 < _stream->Size()) && (_stream->Size() < (sizeof(T) * count)))
    {
        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    FabricSerializationTypes::Enum baseMetadata = ST;
    FabricSerializationTypes::Enum readMetadata = ST;

    ktl::StatusCode status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (!FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        count = 0;
        return STATUS_SUCCESS;
    }

    std::uint32_t readItemCount;
    status = this->ReadUInt32WithNoMetaData(readItemCount);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (count < readItemCount && !noRead)
    {
        count = readItemCount;
        if ((0 < _stream->Size()) && (_stream->Size() < (sizeof(T) * count)))
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        // reset stream
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        return K_STATUS_BUFFER_TOO_SMALL;
    }

    count = readItemCount;

    if (noRead)
    {
        std::uint32_t position = this->_stream->get_Position();

        return this->_stream->Seek(position + (sizeof(T) * readItemCount));
    }

    return this->_stream->ReadBytes(sizeof(T) * readItemCount, field);
}

template <class T, FabricSerializationTypes::Enum ST, class Compressor>
ktl::StatusCode FabricSerializableStream::WriteCompressableValue(/* [in] */ T field)
{
    const std::uint32_t Size = MAX_COMPRESSION_SIZE(sizeof(T));

    FabricSerializationTypes::Enum metadata = ST;
    std::uint8_t buffer[Size];
    ktl::StatusCode status;

    std::uint32_t compressedByteCount = Compressor::Compress(field, buffer);

    if (compressedByteCount == 0)
    {
        metadata = FabricSerializationTypes::MakeEmpty(metadata);
        status = this->WriteMetadata(metadata);
    }
    else
    {
        status = this->WriteMetadata(metadata);

        if (ktl::status::is_error(status))
        {
            return status;
        }

        status = this->_stream->WriteBytes(compressedByteCount, buffer + Size - compressedByteCount);
    }

    return status;
}

template <class T, FabricSerializationTypes::Enum ST, class Compressor>
ktl::StatusCode FabricSerializableStream::ReadCompressableValue(T & field)
{
    FabricSerializationTypes::Enum baseMetadata = ST;
    FabricSerializationTypes::Enum readMetadata = ST;

    ktl::StatusCode status;

    status = this->ReadMetadata(readMetadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        field = 0;
        return STATUS_SUCCESS;
    }

    return Compressor::ReadAndUncompress<T>(this, field);   
}

template <class T, FabricSerializationTypes::Enum ST, class Compressor>
ktl::StatusCode FabricSerializableStream::WriteCompressableArray(T * field, std::uint32_t count)
{
    const std::uint32_t Size = MAX_COMPRESSION_SIZE(sizeof(T));

    FabricSerializationTypes::Enum metadata = FabricSerializationTypes::MakeArray(ST);
    std::uint8_t buffer[Size];
    ktl::StatusCode status;

    if (count == 0)
    {
        metadata = FabricSerializationTypes::MakeEmpty(metadata);
    }

    status = this->WriteMetadata(metadata);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (count == 0)
    {
        return status;
    }

    status = this->WriteUInt32WithNoMetaData(count);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    for (std::uint32_t i = 0; i < count; ++i)
    {
        std::uint32_t compressedByteCount = Compressor::Compress(*(field + i), buffer);

        if (compressedByteCount == 0)
        {
            // In an array, the value must be present even if empty
            compressedByteCount = 1;
            buffer[Size - 1] = 0;
        }

        status = this->_stream->WriteBytes(compressedByteCount, buffer + Size - compressedByteCount);

        if (ktl::status::is_error(status))
        {
            return status;
        }
    }

    return status;
}


#pragma push
#pragma warning (disable : 6001) // "field" may not be set with some successful return values

template <class T, FabricSerializationTypes::Enum ST, class Compressor>
ktl::StatusCode FabricSerializableStream::ReadCompressableArray(T * field, std::uint32_t & count, bool noRead)
{
    // The following checking is NOT as strict as "(0 < _stream->Size()) && (_stream->Size() < (sizeof(T)*count))",
    // because the compression rate can be as large as sizeof(T) / sizeof(UCHAR)
    if ((0 < _stream->Size()) && (_stream->Size() < count))
    {
        return K_STATUS_INVALID_STREAM_FORMAT;
    }

    FabricSerializationTypes::Enum baseMetadata = ST;
    FabricSerializationTypes::Enum readMetadata = ST;

    const std::uint32_t Size = MAX_COMPRESSION_SIZE(sizeof(T));
    
    ktl::StatusCode status = this->ReadMetadata(readMetadata);
    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (status == K_STATUS_SCOPE_END)
    {
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::succeeded(status))
        {
            return K_STATUS_SCOPE_END;
        }

        return status;
    }

    if (!FabricSerializationTypes::IsOfBaseType(readMetadata, baseMetadata))
    {
        // we have the wrong primative
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }
    else if (!FabricSerializationTypes::IsArray(readMetadata))
    {
        // array/single mismatch
        return K_STATUS_UNEXPECTED_METADATA_READ;
    }

    if (FabricSerializationTypes::IsEmpty(readMetadata))
    {
        count = 0;
        return STATUS_SUCCESS;
    }

    std::uint32_t readItemCount;
    status = this->ReadUInt32WithNoMetaData(readItemCount);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    if (count < readItemCount && !noRead)
    {
        count = readItemCount;

        // The following checking is NOT as strict as "(0 < _stream->Size()) && (_stream->Size() < (sizeof(T)*count))",
        // because the compression rate can be as large as sizeof(T) / sizeof(UCHAR)
        if ((0 < _stream->Size()) && (_stream->Size() < count))
        {
            return K_STATUS_INVALID_STREAM_FORMAT;
        }

        // reset stream
        status = this->SeekToLastMetadataPosition();

        if (ktl::status::is_error(status))
        {
            return status;
        }

        return K_STATUS_BUFFER_TOO_SMALL;
    }

    count = readItemCount;

    for (std::uint32_t i = 0; i < readItemCount; ++i)
    {
        std::uint32_t readBytes = Size;
        if (noRead) 
        {
            status = this->SkipCompressedValue(readBytes);
        }
        else
        {
            status = Compressor::ReadAndUncompress<T>(this, field[i]);
        }
        
        if (ktl::status::is_error(status))
        {
            return status;
        }   
        
    }

    return status;
}

#pragma pop

ktl::StatusCode FabricSerializableStream::PushObject(/* [in] */ IFabricSerializable * object)
{
    try { _objectStack.emplace_back(object); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

ktl::StatusCode FabricSerializableStream::PopObject(/* [out] */ IFabricSerializable ** object)
{
    if (_objectStack.empty())
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    *object = _objectStack.back().object_;
    _objectStack.pop_back();

    return STATUS_SUCCESS;
}

ktl::StatusCode FabricSerializableStream::CurrentObjectContext(/* [out] */ ObjectContext ** context)
{
    if (_objectStack.empty())
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    *context = &_objectStack.back();

    return STATUS_SUCCESS;
}

ktl::StatusCode FabricSerializableStream::WriteUnknownDataInExtraScopes()
{
    // Write more unknown data
    ObjectContext * context;
    ktl::StatusCode status = this->CurrentObjectContext(&context);

    if (ktl::status::is_error(status))
    {
        return status;
    }

    while (status != (ktl::StatusCode)K_STATUS_NO_MORE_UNKNOWN_BUFFERS)
    {
        FabricIOBuffer buffer;
        status = context->object_->GetUnknownData(context->currentScope_, buffer);

        if (status != (ktl::StatusCode)K_STATUS_NO_MORE_UNKNOWN_BUFFERS)
        {
            if (ktl::status::is_error(status))
            {
                return status;
            }

            status = this->WriteStartType();

            if (ktl::status::is_error(status))
            {
                return status;
            }

            status = this->WriteEndType();

            if (ktl::status::is_error(status))
            {
                return status;
            }
        }
    }

    return STATUS_SUCCESS;
}


