// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include <ktl.h>
#include <ktrace.h>
#include "minmax.h"

#include "KtlPhysicalLog.h"
#include "../inc/ktllogger.h"
#include "../inc/KLogicalLog.h"
#include "KtlLogMarshal.h"

import std;

//
// LLRecordObject
//
LLRecordObject::LLRecordObject(
    )
{
    Clear();
}

LLRecordObject::~LLRecordObject()
{
}

void LLRecordObject::Clear()
{
    _HeaderSkipOffset = 0;
    _CoreLoggerOverhead = 0;
    _TotalOverhead = 0;
    _MetadataBuffer = NULL;
    _MetadataBufferSize = 0;
    _IoBuffer = nullptr;
    _MetadataHeader = NULL;
    _StreamBlockHeader = NULL;
    _DataSize = 0;
    _DataOffset = 0;
    _MetadataBufferPtr = NULL;
    _MetadataBufferSizeLeft = 0;
    _IoBufferOffset = 0;
    _IoBufferSizeLeft = 0;
    _DataSizeInRecordMetadata = 0;
    _DataOffsetInRecordMetadata = 0;
    _DataSizeInRecordIoBuffer = 0;
    _DataOffsetInRecordIoBuffer = 0;
    _DataConsumed = 0;
}

ktl::StatusCode LLRecordObject::Initialize(
    /* [in] */ std::uint32_t HeaderSkipOffset,
    /* [in] */ std::uint32_t CoreLoggerOverhead,
    /* [in] */ void* MetadataBuffer,
    /* [in] */ std::uint32_t MetadataBufferSize,
    /* [in][optional] */ KIoBuffer* IoBuffer
    )
{
    _MetadataBuffer = (std::uint8_t*)MetadataBuffer;
    _MetadataBufferSize = MetadataBufferSize;
    _IoBuffer = IoBuffer;
    _CoreLoggerOverhead = CoreLoggerOverhead;
    _HeaderSkipOffset = HeaderSkipOffset;
    _TotalOverhead = (CoreLoggerOverhead + sizeof(KtlLogVerify::KtlMetadataHeader) + 7) & ~7;
    return(STATUS_SUCCESS);
}

ktl::StatusCode LLRecordObject::Initialize(
    /* [in] */ std::uint32_t HeaderSkipOffset,
    /* [in] */ std::uint32_t CoreLoggerOverhead,
    /* [in] */ KBuffer& MetadataBuffer,
    /* [in][optional] */ KIoBuffer* IoBuffer
    )
{
    return(Initialize(HeaderSkipOffset, CoreLoggerOverhead, (std::uint8_t*)MetadataBuffer.GetBuffer(), MetadataBuffer.QuerySize(), IoBuffer));
}

ktl::StatusCode LLRecordObject::Initialize(
    /* [in] */ std::uint32_t HeaderSkipOffset,
    /* [in] */ std::uint32_t CoreLoggerOverhead,
    /* [in] */ KIoBuffer& IoBuffer
    )
{
    ktl::StatusCode status;
    KIoBuffer::SPtr metadataIoBuffer;
    KIoBuffer::SPtr dataIoBuffer;

    status = KIoBuffer::CreateEmpty(metadataIoBuffer, IoBuffer.GetThisAllocator(), IoBuffer.GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    status = metadataIoBuffer->AddIoBufferReference(IoBuffer,
                                                    0,
                                                    KLogicalLogInformation::FixedMetadataSize);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = KIoBuffer::CreateEmpty(dataIoBuffer, IoBuffer.GetThisAllocator(), IoBuffer.GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    status = dataIoBuffer->AddIoBufferReference(IoBuffer,
                                                KLogicalLogInformation::FixedMetadataSize,
                                                IoBuffer.QuerySize() - KLogicalLogInformation::FixedMetadataSize);
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    status = Initialize(HeaderSkipOffset, CoreLoggerOverhead, *metadataIoBuffer, *dataIoBuffer);
    
    return(status);
}

ktl::StatusCode LLRecordObject::Initialize(
    /* [in] */ std::uint32_t HeaderSkipOffset,
    /* [in] */ std::uint32_t CoreLoggerOverhead,
    /* [in] */ KIoBuffer& MetadataIoBuffer,
    /* [in] */ KIoBuffer& IoBuffer
    )
{
    ktl::StatusCode status;

    status = Initialize(HeaderSkipOffset,
                        CoreLoggerOverhead,
                        (void*)MetadataIoBuffer.First()->GetBuffer(),
                        KLogicalLogInformation::FixedMetadataSize,
                        &IoBuffer);

    return(status);
}

ktl::StatusCode LLRecordObject::InitializeExisting(
    /* [in] */ bool IgnoreDataSize
    )
{
    ktl::StatusCode status;

    KInvariant(! IgnoreDataSize);
    status = KLogicalLogInformation::FindLogicalLogHeadersWithCoreLoggerOffset(_MetadataBuffer,
                                                                               _CoreLoggerOverhead,
                                                                               *_IoBuffer,
                                                                               _TotalOverhead - _CoreLoggerOverhead,
                                                                               _MetadataHeader,
                                                                               _StreamBlockHeader,
                                                                               _DataSize,
                                                                               _DataOffset);
    
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    return(STATUS_SUCCESS);
}

ktl::StatusCode LLRecordObject::ValidateRecord(
    )
{
    ktl::StatusCode status;
    
    status = InitializeExisting(false);
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    status = KtlLogVerify::VerifyRecordCallback(_MetadataBuffer+_CoreLoggerOverhead, _MetadataBufferSize-_CoreLoggerOverhead, _IoBuffer);
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    InitializeSourceForCopy();
    InitializeDestinationForCopy(); 
    
    return(STATUS_SUCCESS);
}

void LLRecordObject::UpdateValidationInformation(
    )
{
    struct KtlLogVerify::KtlMetadataHeader* metaDataHeader =
        (KtlLogVerify::KtlMetadataHeader*)(_MetadataBuffer + _CoreLoggerOverhead);

    metaDataHeader->ActualMetadataSize = _MetadataBufferSize;

    //
    // Add verification information to the metadata header
    //
    KtlLogVerify::ComputeRecordVerification(metaDataHeader->VerificationData,
                                            _StreamBlockHeader->StreamOffset,
                                            _StreamBlockHeader->HighestOperationId,
                                            _MetadataBufferSize,
                                            nullptr,                // Not used by function
                                            _IoBuffer);

#if DBG
    _StreamBlockHeader->DataCRC64 = KLogicalLogInformation::ComputeDataBlockCRC(_StreamBlockHeader,
                                                                                *_IoBuffer,
                                                                                 _DataOffset);
    _StreamBlockHeader->HeaderCRC64 = KLogicalLogInformation::ComputeStreamBlockHeaderCRC(_StreamBlockHeader);
#endif
}

void LLRecordObject::UpdateHeaderInformation(
    /* [in] */ std::uint64_t StreamOffset,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint64_t HeadTruncationPoint
    )
{
    _StreamBlockHeader->StreamOffset = StreamOffset;
    _StreamBlockHeader->HeadTruncationPoint = HeadTruncationPoint;
    _StreamBlockHeader->HighestOperationId = Version;
}

void LLRecordObject::UpdateHeaderInformation(
    /* [in] */ std::uint64_t StreamOffset,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t DataSize,
    /* [in] */ std::uint64_t HeadTruncationPoint,
    /* [in] */ std::uint32_t Flags
    )
{
    _MetadataHeader->Flags = Flags;
    _StreamBlockHeader->StreamOffset = StreamOffset;
    _StreamBlockHeader->HeadTruncationPoint = HeadTruncationPoint;
    _StreamBlockHeader->HighestOperationId = Version;
    _StreamBlockHeader->DataSize = DataSize;

    _DataSize = DataSize;

    UpdateValidationInformation();
}

void LLRecordObject::UpdateHeaderInformation(
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint64_t HeadTruncationPoint,
    /* [in] */ std::uint32_t Flags
    )
{
    _MetadataHeader->Flags = Flags;
    _StreamBlockHeader->HeadTruncationPoint = HeadTruncationPoint;
    _StreamBlockHeader->HighestOperationId = Version;
    _StreamBlockHeader->DataSize = _DataSize;

    UpdateValidationInformation();
}

void LLRecordObject::InitializeHeadersForNewRecord(
    /* [in] */ KtlLogStreamId StreamId,
    /* [in] */ std::uint64_t StreamOffset,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint64_t HeadTruncationPoint,
    /* [in] */ std::uint32_t Flags
    )
{
    ktl::StatusCode status;
    
    KLogicalLogInformation::MetadataBlockHeader* metadataBlockHeader;
    KLogicalLogInformation::StreamBlockHeader* streamBlockHeader;

    metadataBlockHeader = (KLogicalLogInformation::MetadataBlockHeader*)(_MetadataBuffer + _TotalOverhead);
    std::uint32_t offsetToStreamBlockHeader = _TotalOverhead + sizeof(KLogicalLogInformation::MetadataBlockHeader);
    metadataBlockHeader->OffsetToStreamHeader = offsetToStreamBlockHeader + _HeaderSkipOffset;
    metadataBlockHeader->Flags = Flags;

    streamBlockHeader = (KLogicalLogInformation::StreamBlockHeader*)(_MetadataBuffer + offsetToStreamBlockHeader);
    std::memset(streamBlockHeader, 0, sizeof(KLogicalLogInformation::StreamBlockHeader));

    streamBlockHeader->Signature = KLogicalLogInformation::StreamBlockHeader::Sig;
    streamBlockHeader->StreamId = StreamId;
    streamBlockHeader->StreamOffset = StreamOffset;
    streamBlockHeader->HighestOperationId = Version;
    streamBlockHeader->DataSize = 0;
    streamBlockHeader->HeadTruncationPoint = HeadTruncationPoint;

    status = KLogicalLogInformation::FindLogicalLogHeadersWithCoreLoggerOffset(_MetadataBuffer, _HeaderSkipOffset, *_IoBuffer, _TotalOverhead,
                                                           _MetadataHeader, _StreamBlockHeader, _DataSize, _DataOffset);
    KInvariant(ktl::status::succeeded(status));

    InitializeSourceForCopy();
    InitializeDestinationForCopy(); 
}

void LLRecordObject::InitializeDestinationForCopy()
{
    std::uint32_t numberBytesInMetadata = KLogicalLogInformation::FixedMetadataSize - _DataOffset;

    if (_DataSize < numberBytesInMetadata)
    {
        _MetadataBufferPtr = _MetadataBuffer + (_DataOffset - _HeaderSkipOffset) + _DataSize;
        _MetadataBufferSizeLeft = numberBytesInMetadata - _DataSize;
        _IoBufferOffset = 0;
        _IoBufferSizeLeft = _IoBuffer->QuerySize();
    } else {
        std::uint32_t numberBytesInIoBuffer = _DataSize - numberBytesInMetadata;
        _MetadataBufferPtr = _MetadataBuffer + numberBytesInMetadata;
        _MetadataBufferSizeLeft = 0;
        _IoBufferOffset = numberBytesInIoBuffer;
        _IoBufferSizeLeft = _IoBuffer->QuerySize() - numberBytesInIoBuffer;
    }
}

void LLRecordObject::InitializeSourceForCopy()
{
    _DataConsumed = 0;
    _DataSizeInRecordMetadata = KLogicalLogInformation::FixedMetadataSize - _DataOffset;
    _DataOffsetInRecordMetadata = _DataOffset - _HeaderSkipOffset;
    _DataOffsetInRecordIoBuffer = 0;

    if (_DataSize <= _DataSizeInRecordMetadata)
    {
        _DataSizeInRecordMetadata = _DataSize;
        _DataSizeInRecordIoBuffer = 0;
    }
    else
    {
        _DataSizeInRecordIoBuffer = _DataSize - _DataSizeInRecordMetadata;
    }
}

ktl::StatusCode LLRecordObject::TrimIoBufferToSizeNeeded()
{
    ktl::StatusCode status;
	KIoBuffer::SPtr trimmedIoBuffer;
    std::uint32_t trimmedIoBufferSize = GetTrimmedIoBufferSize();

    _StreamBlockHeader->DataSize = _DataSize;

    if (trimmedIoBufferSize < _IoBuffer->QuerySize())
    {
        //
        // If there is extra space at the end of the io buffer then we
        // need to trim it back
        //
		status = KIoBuffer::CreateEmpty(trimmedIoBuffer, _IoBuffer->GetThisAllocator(), _IoBuffer->GetThisAllocationTag());
        if (!ktl::status::succeeded(status))
        {
            return(status);
        }

        if (trimmedIoBufferSize > 0)
        {
			status = trimmedIoBuffer->AddIoBufferReference(*_IoBuffer, 0, trimmedIoBufferSize, _IoBuffer->GetThisAllocationTag());
            if (!ktl::status::succeeded(status))
            {
                return(status);
            }
        }

        _IoBuffer = trimmedIoBuffer;
    }
    return(STATUS_SUCCESS);
}

void LLRecordObject::TrimEndOfRecord(
    /* [in] */ std::uint32_t NewDataSize,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint64_t HeadTruncationPoint,
    /* [in] */ std::uint32_t Flags
    )
{
    UpdateHeaderInformation(_StreamBlockHeader->StreamOffset, Version, NewDataSize, HeadTruncationPoint, Flags);
    InitializeDestinationForCopy(); 
}

bool LLRecordObject::CopyFrom(
    /* [in][out] */ LLRecordObject& Source
    )
{    
    //
    // Copy data from the source into this buffer
    //
    std::uint32_t bytesToCopy;
    std::uint8_t* recordDataPtr;
    
    if (_MetadataBufferSizeLeft > 0)
    {
        //
        // If there is room to write into the output metadata, start there with the record metadata
        //
        bytesToCopy = _MetadataBufferSizeLeft;
        if (Source._DataSizeInRecordMetadata < bytesToCopy)
        {
            bytesToCopy = Source._DataSizeInRecordMetadata;
        }

        recordDataPtr = (std::uint8_t*)(Source._MetadataBuffer) + Source._DataOffsetInRecordMetadata;
        KMemCpySafe(_MetadataBufferPtr, _MetadataBufferSizeLeft, recordDataPtr, bytesToCopy);

        _DataSize += bytesToCopy;
        _MetadataBufferPtr += bytesToCopy;
        _MetadataBufferSizeLeft -= bytesToCopy;

        Source._DataOffsetInRecordMetadata += bytesToCopy;
        Source._DataSizeInRecordMetadata -= bytesToCopy;
        Source._DataConsumed += bytesToCopy;
    }

    if ((_MetadataBufferSizeLeft > 0) && (Source._DataSizeInRecordIoBuffer > 0))
    {
        //
        // If there is still room to write into the output metadata, try to fill with IoBuffer
        //
        bytesToCopy = _MetadataBufferSizeLeft;
        if (Source._DataSizeInRecordIoBuffer < bytesToCopy)
        {
            bytesToCopy = Source._DataSizeInRecordIoBuffer;
        }

        KIoBufferStream recordDataStream(*Source._IoBuffer, Source._DataOffsetInRecordIoBuffer);
        recordDataStream.Pull(_MetadataBufferPtr, bytesToCopy);

        _DataSize += bytesToCopy;
        _MetadataBufferPtr += bytesToCopy;
        _MetadataBufferSizeLeft -= bytesToCopy;

        Source._DataOffsetInRecordIoBuffer += bytesToCopy;
        Source._DataSizeInRecordIoBuffer -= bytesToCopy;
        Source._DataConsumed += bytesToCopy;
    }

    if (Source._DataSizeInRecordMetadata > 0)
    {
        //
        // If there is still data in the record metadata then move into IoBuffer
        //
        bytesToCopy = _IoBufferSizeLeft;
        if (Source._DataSizeInRecordMetadata < bytesToCopy)
        {
            bytesToCopy = Source._DataSizeInRecordMetadata;
        }

        if (bytesToCopy > 0)
        {
            std::uint32_t zero = 0;
            std::uint32_t bytesToCopyCopy = bytesToCopy;
            recordDataPtr = (std::uint8_t*)(Source._MetadataBuffer) + (Source._DataOffsetInRecordMetadata);
            CopyFrom(recordDataPtr, zero, bytesToCopyCopy);

            // _IoBuffer* updated in CopyFrom

            Source._DataOffsetInRecordMetadata += bytesToCopy;
            Source._DataSizeInRecordMetadata -= bytesToCopy;
            Source._DataConsumed += bytesToCopy;
        }
    }

    if (Source._DataSizeInRecordIoBuffer > 0)
    {
        //
        // If there is data in the IoBuffer then move it
        //
        bytesToCopy = _IoBufferSizeLeft;
        if (Source._DataSizeInRecordIoBuffer < bytesToCopy)
        {
            bytesToCopy = Source._DataSizeInRecordIoBuffer;
        }

        std::uint32_t bytesToCopyCopy = bytesToCopy;
        std::uint32_t dataOffsetInRecordIoBuffer = Source._DataOffsetInRecordIoBuffer;
        CopyFrom(*Source._IoBuffer, dataOffsetInRecordIoBuffer, bytesToCopyCopy);

        // _IoBuffer* updated in CopyFrom

        Source._DataSizeInRecordIoBuffer -= bytesToCopy;
        Source._DataOffsetInRecordIoBuffer += bytesToCopy;
        Source._DataConsumed += bytesToCopy;
    }

    return((_MetadataBufferSizeLeft + _IoBufferSizeLeft) == 0);
}


bool LLRecordObject::CopyFrom(
    /* [in] */ std::uint8_t*& Source,
    /* [in] */ std::uint32_t& SourceOffset,
    /* [in] */ std::uint32_t& NumberOfBytes
    )
{
    //
    // Copy data from the source into this buffer
    //
    std::uint32_t bytesToCopy;
    std::uint8_t* recordDataPtr;

    Source = Source + SourceOffset;

    if (_MetadataBufferSizeLeft > 0)
    {
        //
        // If there is room to write into the output metadata, start there with the record metadata
        //
        bytesToCopy = _MetadataBufferSizeLeft;
        if (NumberOfBytes < bytesToCopy)
        {
            bytesToCopy = NumberOfBytes;
        }

        recordDataPtr = Source;
        KMemCpySafe(_MetadataBufferPtr, _MetadataBufferSizeLeft, recordDataPtr, bytesToCopy);

        _DataSize += bytesToCopy;
        _MetadataBufferPtr += bytesToCopy;
        _MetadataBufferSizeLeft -= bytesToCopy;

        NumberOfBytes -= bytesToCopy;
        Source += bytesToCopy;
    }

    if (NumberOfBytes > 0)
    {
        //
        // If there is still data in the record metadata then move into IoBuffer
        //
        bytesToCopy = _IoBufferSizeLeft;
        if (NumberOfBytes < bytesToCopy)
        {
            bytesToCopy = NumberOfBytes;
        }

        if (bytesToCopy > 0)
        {
            KIoBufferStream::CopyTo(*_IoBuffer, _IoBufferOffset, bytesToCopy, Source);

            _DataSize += bytesToCopy;
            _IoBufferOffset += bytesToCopy;
            _IoBufferSizeLeft -= bytesToCopy;

            NumberOfBytes -= bytesToCopy;
            Source += bytesToCopy;
        }
    }

    Source -= SourceOffset;
    return((_MetadataBufferSizeLeft + _IoBufferSizeLeft) == 0);
}

bool LLRecordObject::CopyFrom(
    /* [in] */ KIoBuffer& Source,
    /* [in] */ std::uint32_t& SourceOffset,
    /* [in] */ std::uint32_t& NumberOfBytes
    )
{
    std::uint32_t numberElements = Source.QueryNumberOfIoBufferElements();
    std::uint32_t elementsOffsetLow = 0;
    std::uint32_t elementsOffsetHigh = 0;
    KIoBufferElement::SPtr element;
    bool isDestinationFull = false;

    element = Source.First();
    for (std::uint32_t i = 0; (i < numberElements) && (NumberOfBytes > 0) && (! isDestinationFull); i++)
    {

        elementsOffsetHigh = elementsOffsetLow + element->QuerySize();
        if ((SourceOffset >= elementsOffsetLow) && (SourceOffset < elementsOffsetHigh))
        {
            std::uint32_t elementLength = elementsOffsetHigh - elementsOffsetLow;
            std::uint32_t bytesToCopy, bytesCopied;
            std::uint8_t* p;

            p = (std::uint8_t*)(element->GetBuffer()) + (SourceOffset - elementsOffsetLow);
            bytesToCopy = NumberOfBytes;
            if (bytesToCopy > elementLength)
            {
                bytesToCopy = elementLength;
            }

            std::uint32_t zero = 0;
            bytesCopied = bytesToCopy;
            isDestinationFull = CopyFrom(p, zero, bytesCopied);

            bytesCopied = bytesToCopy - bytesCopied;
            SourceOffset += bytesCopied;
            NumberOfBytes -= bytesCopied;
        }

        elementsOffsetLow = elementsOffsetHigh;
        element = Source.Next(*element);
    }

    return(isDestinationFull);
}


ktl::StatusCode LLRecordObject::ExtendIoBuffer(
    /* [in] */ KIoBuffer& IoBuffer,
    /* [in] */ std::uint32_t IoBufferOffset,
    /* [in] */ std::uint32_t SizeToExtend
)
{
    ktl::StatusCode status;

    KInvariant(KLoggerUtilities::IsOn4KBoundary(IoBufferOffset));
    KInvariant(KLoggerUtilities::IsOn4KBoundary(SizeToExtend));
    KInvariant((IoBufferOffset + SizeToExtend) <= IoBuffer.QuerySize());


    status = _IoBuffer->AddIoBufferReference(IoBuffer, IoBufferOffset, SizeToExtend);
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    _IoBufferSizeLeft += SizeToExtend;
    return(status);
}

//
// Verification computation and callback
//
void
KtlLogVerify::ComputeCrc64ForIoBuffer(
    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
    /* [in] */ std::uint32_t NumberBytesToChecksum,
    /* [in][out] */ std::uint64_t& Crc64
    )
{
    KIoBufferElement::SPtr ioBufferElement;
    std::uint32_t bytesLeft = NumberBytesToChecksum;
    
    for (ioBufferElement = IoBuffer->First();
         ((ioBufferElement) && (bytesLeft > 0));
         ioBufferElement = IoBuffer->Next(*ioBufferElement))
    {
        std::uint32_t bytesToChecksum = MIN(ioBufferElement->QuerySize(), bytesLeft);
        bytesLeft -= bytesToChecksum;
        
        Crc64 = KChecksum::Crc64(ioBufferElement->GetBuffer(),
                                 bytesToChecksum,
                                 Crc64);
    }
    
    KInvariant(bytesLeft == 0);
}

void
KtlLogVerify::ComputeRecordVerification(
    /* [out] */ KtlLogVerify::KtlVerificationData& VerificationData,
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t MetaDataLength,
    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer
    )
{
    static_cast<void>(RecordAsn);
    static_cast<void>(Version);
    static_cast<void>(MetaDataLength);
    static_cast<void>(MetaDataBuffer);
    
    std::memset(&VerificationData, 0, sizeof(VerificationData));
    VerificationData.Signature = KtlLogVerify::VerificationDataSignature;
    ComputeCrc64ForIoBuffer(IoBuffer,
                            IoBuffer->QuerySize(),
                            VerificationData.DataCrc64);    
}

ktl::StatusCode
KtlLogVerify::VerifyRecordCallback(
    /* [in][byte_count(MetaDataBufferSize)] */ std::uint8_t const *const MetaDataBuffer,
    /* [in] */ std::uint32_t MetaDataBufferSize,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer
)
{
    ktl::StatusCode status;
    
    if (MetaDataBufferSize < sizeof(KtlLogVerify::KtlMetadataHeader))
    {
        //
        // Metadata buffer is too small so it must be wrong
        //
        status = K_STATUS_LOG_STRUCTURE_FAULT;
        return(status);
    }

    const struct KtlLogVerify::KtlMetadataHeader* metaDataHeader = (struct KtlLogVerify::KtlMetadataHeader*)MetaDataBuffer;   
    const struct KtlLogVerify::KtlVerificationData* verificationData = &metaDataHeader->VerificationData;
    
    if (verificationData->Signature != KtlLogVerify::VerificationDataSignature)
    {
        //
        // Signature doesn't match
        //
        status = K_STATUS_LOG_STRUCTURE_FAULT;
        return(status);
    }

    std::uint64_t crc64 = 0;
    ComputeCrc64ForIoBuffer(IoBuffer,
                            IoBuffer->QuerySize(),
                            crc64);

    if (crc64 != verificationData->DataCrc64)
    {
        //
        // CRC doesn't match !
        //
        status = K_STATUS_LOG_STRUCTURE_FAULT;
        return(status);     
    }
    
    return(STATUS_SUCCESS);
}
