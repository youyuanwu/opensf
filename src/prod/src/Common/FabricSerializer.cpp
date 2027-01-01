// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSerializerImpl.h"
#include <ktl.h>
#include <KtlStatus.h>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "serialization/inc/Serialization.h"
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/FabricSerializationHelper.h"
#include "Common/FabricSerializationStatus.h"
#include "Common/Guid.h"
#include "Common/LargeInteger.h"
#include "Common/NtStatusInterop.h"
#include "Common/SizeEstimatorHelper.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"
#include "KtlSF.Common.h"

import std;
import opensf.fabrictypes;
import opensf.common.formatting;

Common::SfStatus FabricSerializationHelper::Write(Common::Guid & value) { return Write(value.guid); }
Common::SfStatus FabricSerializationHelper::Read(Common::Guid & value) { return Read(value.guid); }
Common::SfStatus FabricSerializationHelper::Write(Common::ErrorCode & value) { return Write(value.value_); }
Common::SfStatus FabricSerializationHelper::Read(Common::ErrorCode & value) { return Read(value.value_); }
Common::SfStatus FabricSerializationHelper::Write(Common::TimeSpan & value) { return Write(value.ticks_); }
Common::SfStatus FabricSerializationHelper::Read(Common::TimeSpan & value) { return Read(value.ticks_); }
Common::SfStatus FabricSerializationHelper::Write(Common::DateTime & value) { return Write(value.ticks_); }
Common::SfStatus FabricSerializationHelper::Read(Common::DateTime & value) { return Read(value.ticks_); }
Common::SfStatus FabricSerializationHelper::Write(Common::StopwatchTime & value) { return Write(value.ticks_); }
Common::SfStatus FabricSerializationHelper::Read(Common::StopwatchTime & value) { return Read(value.ticks_); }

Common::SfStatus FabricSerializationHelper::Write(Common::LargeInteger & value)
{
    auto status = Write(value.high_);
    return ktl::status::is_error(status) ? status : Write(value.low_);
}

Common::SfStatus FabricSerializationHelper::Read(Common::LargeInteger & value)
{
    auto status = Read(value.high_);
    return ktl::status::is_error(status) ? status : Read(value.low_);
}

namespace Common
{
    std::size_t SizeEstimatorHelper::EvaluateDynamicSize(LargeInteger const & value)
    {
        return EvaluateDynamicSize(value.Low) + EvaluateDynamicSize(value.High);
    }

    ErrorCode FabricSerializer::EstimateSize(Serialization::IFabricSerializable const & object, std::size_t & size)
    {
        Serialization::IFabricSerializableStreamUPtr stream;
        auto error = Serialize(&object, stream);
        if (!error.IsSuccess())
        {
            return error;
        }

        size = 0;
        Serialization::FabricIOBuffer buffer;
        bool isExtensionBuffer;
        SfStatus status;
        while (ktl::status::succeeded(status = stream->GetNextBuffer(buffer, isExtensionBuffer)))
        {
            if (isExtensionBuffer)
            {
                return NtStatusInterop::ToErrorCode(K_STATUS_OTHER_SERIALIZATION_ERRORS);
            }

            size += buffer.length;
        }

        if (status != static_cast<SfStatus>(K_STATUS_NO_MORE_EXTENSION_BUFFERS))
        {
            return NtStatusInterop::ToErrorCode(status);
        }

        return error;
    }

    ErrorCode FabricSerializer::Serialize(Serialization::IFabricSerializable const * serializable, ByteBuffer & bytes)
    {
        return Common::NtStatusInterop::ToErrorCode(FabricSerializer::InnerSerialize(serializable, bytes));
    }

    ErrorCode FabricSerializer::Serialize(Serialization::IFabricSerializable const * serializable, Serialization::IFabricSerializableStreamUPtr & streamUPtr, std::uint32_t maxGrowBy)
    {
        return Common::NtStatusInterop::ToErrorCode(FabricSerializer::InnerSerialize(serializable, streamUPtr, maxGrowBy));
    }

    ErrorCode FabricSerializer::Deserialize(Serialization::IFabricSerializable & serializable, ByteBuffer & bytes)
    {
        if (bytes.size() > UINT32_MAX) return NtStatusInterop::ToErrorCode(ktl::status::integer_overflow);
        return NtStatusInterop::ToErrorCode(InnerDeserialize(serializable, static_cast<std::uint32_t>(bytes.size()), bytes.data()));
    }

    ErrorCode FabricSerializer::Deserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, void * buffer)
    {
        return Common::NtStatusInterop::ToErrorCode(InnerDeserialize(serializable, size, buffer));
    }

    ErrorCode FabricSerializer::Deserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, std::vector<Serialization::FabricIOBuffer> const & buffers)
    {
        return Common::NtStatusInterop::ToErrorCode(InnerDeserialize(serializable, size, buffers));
    }

    ErrorCode FabricSerializer::GetOperationBuffersFromSerializableStream(Serialization::IFabricSerializableStreamUPtr const & streamUPtr, std::vector<FABRIC_OPERATION_DATA_BUFFER> & buffers, std::uint32_t & totalSize)
    {
        return Common::NtStatusInterop::ToErrorCode(InnerGetOperationBuffersFromSerializableStream(streamUPtr, buffers, totalSize));
    }

    SfStatus FabricSerializer::InnerGetOperationBuffersFromSerializableStream(Serialization::IFabricSerializableStreamUPtr const & streamUPtr, std::vector<FABRIC_OPERATION_DATA_BUFFER> & buffers, std::uint32_t & totalSize)
    {
        Serialization::FabricIOBuffer buffer;
        bool isExtensionBuffer;

        SfStatus status = streamUPtr->GetNextBuffer(buffer, isExtensionBuffer);

        while (ktl::status::succeeded(status))
        {
            if (isExtensionBuffer)
            {
                Common::Assert::TestAssert("Extension buffers not supported yet in fabric user mode"); 
                return K_STATUS_OTHER_SERIALIZATION_ERRORS;
            }

            if (buffer.length > UINT32_MAX - totalSize) return ktl::status::integer_overflow;
            FABRIC_OPERATION_DATA_BUFFER operationBuffer;
            operationBuffer.Buffer = reinterpret_cast<decltype(operationBuffer.Buffer)>(buffer.buffer);
            operationBuffer.BufferSize = buffer.length;

            buffers.push_back(operationBuffer);
            totalSize += buffer.length;

            status = streamUPtr->GetNextBuffer(buffer, isExtensionBuffer);
        }

        if (status != (SfStatus)K_STATUS_NO_MORE_EXTENSION_BUFFERS)
        {
            Common::Assert::TestAssert("GetNextBuffer returned an error other than K_STATUS_NO_MORE_EXTENSION_BUFFERS: {0}", status);
            return status;                
        }

        if (buffers.empty() || buffers[0].BufferSize == 0 || *buffers[0].Buffer != Serialization::FabricSerializationTypes::Object)
        {
            Common::Assert::TestAssert("Extension buffers not supported yet in fabric user mode");
            return K_STATUS_OTHER_SERIALIZATION_ERRORS;
        }

        return ktl::status::success;
    }

    SfStatus FabricSerializer::InnerSerialize(Serialization::IFabricSerializable const * serializable, Serialization::IFabricSerializableStreamUPtr & streamUPtr, std::uint32_t maxGrowBy)
    {
        if(serializable == nullptr)
        {
            Common::Assert::TestAssert("serializable can't be null");
            return K_STATUS_NULL_REF_POINTER;
        }

        Serialization::IFabricStream * innerStream = nullptr;
        SfStatus status = Serialization::FabricStream::Create(&innerStream, maxGrowBy);

        if (ktl::status::is_error(status) || innerStream == nullptr)
        {
            Common::Assert::TestAssert("Insufficient resources constructing an inner stream");
            return ktl::status::is_error(status)?status:K_STATUS_NULL_REF_POINTER;
        }

        Serialization::IFabricSerializableStream * stream = nullptr;
        status = Serialization::FabricSerializableStream::Create(&stream, Serialization::IFabricStreamUPtr(innerStream));
        Serialization::IFabricSerializableStreamUPtr streamInternalUPtr(stream);

        if (ktl::status::is_error(status) || stream == nullptr)
        {
            Common::Assert::TestAssert("Insufficient resources constructing a stream");
            return ktl::status::is_error(status)?status:K_STATUS_NULL_REF_POINTER;
        }

        status = streamInternalUPtr->WriteSerializable(const_cast<Serialization::IFabricSerializable*>(serializable));

        if (ktl::status::is_error(status))
        {
            Common::Assert::TestAssert("Writing object to stream failed: {0}", status);
            return status;
        }

        streamUPtr = std::move(streamInternalUPtr);

        return ktl::status::success;
    }

    ErrorCode FabricSerializer::Serialize(Serialization::IFabricSerializable const * serializable, KBuffer::SPtr & bytes)
    {
        SfStatus status = KBuffer::Create(0, bytes, GetSFDefaultPagedKAllocator());
        if (ktl::status::is_error(status))
        {
            return Common::NtStatusInterop::ToErrorCode(status);
        }

        return Common::NtStatusInterop::ToErrorCode(Serialize(serializable, *bytes));
    }

    Serialization::IFabricSerializableStreamUPtr FabricSerializer::CreateSerializableStream()
    {
        Serialization::IFabricSerializableStream* stream = nullptr;
        SfStatus status = Serialization::FabricSerializableStream::Create(&stream);
        Serialization::IFabricSerializableStreamUPtr streamUPtr(stream);

        // todo, consider setting failure status on message instead of assert
        ASSERT_IF(
            (ktl::status::is_error(status) || stream == nullptr),
            "Failed to construct a stream: status = {0:x}",
            status);
        return streamUPtr;
    }

    SfStatus FabricSerializer::CreateKBufferFromStream(Serialization::IFabricSerializableStream const& stream, KBuffer::SPtr& buffer)
    {
        Serialization::FabricIOBuffer bufferListOnStack[16];
        Serialization::FabricIOBuffer* bufferList = bufferListOnStack;
        std::unique_ptr<Serialization::FabricIOBuffer[]> bufferListInHeap;

        std::size_t count = std::size(bufferListOnStack);
        auto status = stream.GetAllBuffers(bufferList, count);
        // This sizing result is informational, so succeeded() alone cannot detect it.
        if (status == K_STATUS_BUFFER_TOO_SMALL)
        {
            bufferListInHeap = std::make_unique<Serialization::FabricIOBuffer[]>(count);
            bufferList = bufferListInHeap.get();

            status = stream.GetAllBuffers(bufferList, count);
        }
        if (status == K_STATUS_BUFFER_TOO_SMALL) return ktl::status::buffer_too_small;
        if (!ktl::status::succeeded(status)) return status;

        status = KBuffer::Create(stream.Size(), buffer, Serialization::FabricSerializationCommon::GetPagedKtlAllocator());
        if (!ktl::status::succeeded(status)) return status;

        auto pointer = static_cast<std::byte*>(buffer->GetBuffer());
        std::size_t offset = 0;
        for (auto const & segment : std::span(bufferList, count))
        {
            if (segment.length > buffer->QuerySize() - offset) return ktl::status::buffer_too_small;
            KMemCpySafe(pointer + offset, buffer->QuerySize() - offset, segment.buffer, segment.length);
            offset += segment.length;
        }

        return status;
    }

    SfStatus FabricSerializer::Serialize(Serialization::IFabricSerializable const * serializable, KBuffer & bytes)
    {
        Serialization::IFabricSerializableStreamUPtr streamUPtr;
        SfStatus status = InnerSerialize(serializable, streamUPtr);
        if (ktl::status::is_error(status))
        {
            return status;
        }

        status = bytes.SetSize(streamUPtr->Size());
        if (ktl::status::is_error(status))
        {
            return status;
        }

        std::byte* pointer = (std::byte*)bytes.GetBuffer();
        std::size_t size = 0;

        Serialization::FabricIOBuffer buffer;
        bool isExtensionBuffer;
        while (ktl::status::succeeded(status = streamUPtr->GetNextBuffer(buffer, isExtensionBuffer)))
        {
            if (isExtensionBuffer)
            {
                Common::Assert::TestAssert("Extension buffers not supported yet in fabric user mode"); 
                return K_STATUS_OTHER_SERIALIZATION_ERRORS;
            }         

            KMemCpySafe(pointer + size, bytes.QuerySize() - size, buffer.buffer, buffer.length);
            size += buffer.length;
        }

        if (status != (SfStatus)K_STATUS_NO_MORE_EXTENSION_BUFFERS)
        {
            Common::Assert::TestAssert("GetNextBuffer returned an error other than K_STATUS_NO_MORE_EXTENSION_BUFFERS: {0}", status);
            return status;
        }

        std::byte* bytePtr = (std::byte*)bytes.GetBuffer();
        if(bytePtr[0] != static_cast<std::byte>(Serialization::FabricSerializationTypes::Object))
        {
            Common::Assert::TestAssert("Extension buffers not supported yet in fabric user mode");
            return K_STATUS_OTHER_SERIALIZATION_ERRORS;
        }

        return ktl::status::success;
    }

    SfStatus FabricSerializer::InnerSerialize(Serialization::IFabricSerializable const * serializable, ByteBuffer & bytes)
    {
        Serialization::IFabricSerializableStreamUPtr streamUPtr;
        SfStatus status = InnerSerialize(serializable, streamUPtr);
        if (ktl::status::is_error(status))
        {
            return status;
        }

        bytes.resize(streamUPtr->Size());
        std::byte * pointer = bytes.data();
        std::size_t size = 0;

        Serialization::FabricIOBuffer buffer;
        bool isExtensionBuffer;
        while (ktl::status::succeeded(status = streamUPtr->GetNextBuffer(buffer, isExtensionBuffer)))
        {
            if (isExtensionBuffer)
            {
                Common::Assert::TestAssert("Extension buffers not supported yet in fabric user mode"); 
                return K_STATUS_OTHER_SERIALIZATION_ERRORS;
            }         

            KMemCpySafe(pointer + size, bytes.size() - size, buffer.buffer, buffer.length);
            size += buffer.length;
        }

        if (status != (SfStatus)K_STATUS_NO_MORE_EXTENSION_BUFFERS)
        {
            Common::Assert::TestAssert("GetNextBuffer returned an error other than K_STATUS_NO_MORE_EXTENSION_BUFFERS: {0}", status);
            return status;                
        }

        if(bytes[0] != static_cast<std::byte>(Serialization::FabricSerializationTypes::Object))
        {
            Common::Assert::TestAssert("Extension buffers not supported yet in fabric user mode");
            return K_STATUS_OTHER_SERIALIZATION_ERRORS;
        }

        return ktl::status::success;
    }

    SfStatus FabricSerializer::InnerDeserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, void * buffer)
    {
        Serialization::FabricIOBuffer ioBuffer;
        ioBuffer.buffer = static_cast<std::byte*>(buffer);
        ioBuffer.length = size;
            
        std::vector<Serialization::FabricIOBuffer> ioBuffers;
        ioBuffers.push_back(ioBuffer);

        return InnerDeserialize(serializable, size, ioBuffers);
    }

    SfStatus FabricSerializer::InnerDeserialize(Serialization::IFabricSerializable & serializable, std::uint32_t size, std::vector<Serialization::FabricIOBuffer> const & buffers)
    {
        KMemChannel::UPtr memoryStream = KMemChannel::UPtr(_new (WF_SERIALIZATION_TAG, GetSFDefaultNonPagedKAllocator()) KMemChannel(GetSFDefaultNonPagedKAllocator(), size));

        if (!memoryStream)
        {
            Common::Assert::TestAssert("Allocation of KMemChannel failed");
            return K_STATUS_NULL_REF_POINTER;                
        }

        SfStatus status = memoryStream->Status();

        if (ktl::status::is_error(status))
        {
            Common::Assert::TestAssert("KMemChannel constructor failed: {0}", status);
            return status;                
        }

        for (Serialization::FabricIOBuffer const & buffer : buffers)
        {
            status = memoryStream->CaptureBorrowed({buffer.buffer, buffer.length});

            if (ktl::status::is_error(status))
            {
                Common::Assert::TestAssert("Capture failed: {0}", status);
                return status;                
            }
        }

        Serialization::IFabricStream * receiveByteStream;

        status = Serialization::FabricStream::Create(&receiveByteStream, std::move(memoryStream));

        Serialization::IFabricStreamUPtr receiveByteStreamUPtr(receiveByteStream);

        if (ktl::status::is_error(status) || receiveByteStream == nullptr)
        {
            Common::Assert::TestAssert("Allocation of IFabricStream failed");
            return ktl::status::is_error(status)?status:K_STATUS_NULL_REF_POINTER;
        }

        Serialization::IFabricSerializableStream * readStream;
        status = Serialization::FabricSerializableStream::Create(&readStream, std::move(receiveByteStreamUPtr));

        Serialization::IFabricSerializableStreamUPtr readStreamUPtr(readStream);

        if (ktl::status::is_error(status) || readStream == nullptr)
        {
            Common::Assert::TestAssert("Allocation of FabricSerializableStream failed: {0}", status);
            return ktl::status::is_error(status)?status:K_STATUS_NULL_REF_POINTER;
        }

        status = readStreamUPtr->ReadSerializable(&serializable);

        if (ktl::status::is_error(status))
        {
            Common::Assert::TestAssert("Deserialization failed: {0}", status);
        }            

        return status;
    }
}
