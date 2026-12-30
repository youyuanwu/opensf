// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

//
// Handy macros
//
class KLoggerUtilities
{
    public:
    static inline std::uint32_t RoundUpTo4K(/* [in] */ std::uint32_t size)
    {
        return(((size) + 0xFFF) &(~0xFFF));
    }
    

    static bool IsOn4KBoundary(/* [in] */ std::uint32_t x)
    {
        return(  (RoundUpTo4K(x)) == (x) );
    }

    template<typename T> static KActivityId ActivityIdFromStreamId(/* [in] */ T s)
    {
        return((KActivityId)(s.Get().Data1));
    }   
};

class KLogicalLogInformation
{
    public:

    //
    // This is the fixed size of the metadata buffer used for any
    // writes
    //
    static const std::uint32_t FixedMetadataSize = 0x1000;
    
    //
    // This method returns the LogStreamType that is associated
    // with the SF logical log
    //
    static RvdLogStreamType const&    GetLogicalLogStreamType()
    {
        // {99847EB8-B2CA-47c5-8919-62D16F3694A8}
        static opensf::guid logicalLogLogStreamTypeGuid =
                 { 0x99847eb8, 0xb2ca, 0x47c5, { 0x89, 0x19, 0x62, 0xd1, 0x6f, 0x36, 0x94, 0xa8 } };
        return *(reinterpret_cast<RvdLogStreamType const*>(&logicalLogLogStreamTypeGuid));
    }        
    
    //
    // This struct precedes every stream block written and describes
    // the block of data. It is expected to be placed on an ULONGLONG
    // (8 byte boundary) and padded out to a ULONGLONG boundary. Any
    // data for the record immediately follows the stream block header
    // as it is padded to 8 bytes.
    //
    struct StreamBlockHeader
    {
        static const std::uint64_t Sig = 0xabcdef0000fedcba;
        
        std::uint64_t Signature;
        
        KtlLogStreamId StreamId;

        //
        // This is the stream offset to which the block is written
        //
        std::uint64_t StreamOffset;
        
        //
        // This is a CRC64 for the stream block header only. In
        // computing this the HeaderCRC64 field is 0.
        //
        std::uint64_t HeaderCRC64;

        //
        // This is a CRC64 for the data portion of the record. It is
        // computed from the data portion of the record that
        // immediately follows the stream block header for DataSize
        // bytes.
        //
        std::uint64_t DataCRC64;

        //
        // This is the highest operation id or version associated with
        // this record block
        //
        std::uint64_t HighestOperationId;

        // 
        // Value of the HeadTruncation Point when block was written
        //
        std::uint64_t HeadTruncationPoint;      // NOTE: Transparent to KTL Logger

        //
        // This is the number of bytes of data for this record block.
        // Note that DataSize may not correspond to filling every byte
        // of the metadata and data blocks. In fact DataSize may be
        // zero in which case it means that there is no data at this
        // stream offset.
        //
        std::uint32_t DataSize;

        //
        // Reserved, pad to 8 bytes
        //
        std::uint32_t Reserved;
    };

    //
    // This computes a CRC for the stream block header. It should be
    // called after the DataCRC64 is computed.
    //
    static std::uint64_t ComputeStreamBlockHeaderCRC(
        /* [in] */ KLogicalLogInformation::StreamBlockHeader* StreamBlockHdr
        )
    {
        StreamBlockHdr->HeaderCRC64 = 0;
        std::uint64_t crc64 = KChecksum::Crc64(StreamBlockHdr, sizeof(KLogicalLogInformation::StreamBlockHeader), 0);
        return(crc64);
    }

    static std::uint64_t ComputeDataBlockCRC(
        /* [in] */ KLogicalLogInformation::StreamBlockHeader* StreamBlockHdr,
        /* [in] */ KIoBuffer& IoData,
        /* [in] */ std::uint32_t IoDataOffset
        )
    {
        std::uint32_t totalDataSize = StreamBlockHdr->DataSize;
        std::uint64_t crc64 = 0;

        if ((IoDataOffset < KLogicalLogInformation::FixedMetadataSize) &&
            (IoDataOffset + totalDataSize) <= KLogicalLogInformation::FixedMetadataSize)
        {
            //
            // If all data is contained within metadata block then no need
            // to compute a data CRC
            //
            return(0);
        }

        
        std::uint8_t* dataPtr;
        std::uint32_t dataSize;

        if (IoDataOffset < KLogicalLogInformation::FixedMetadataSize)
        {
            //
            // First block to calculate is part of the metadata
            // block
            //
            dataPtr = (std::uint8_t*)StreamBlockHdr + sizeof(KLogicalLogInformation::StreamBlockHeader);
            dataSize = FixedMetadataSize - IoDataOffset;

            if (dataSize > totalDataSize)
            {
                dataSize = totalDataSize;
            }
            totalDataSize -= dataSize;

            crc64 = KChecksum::Crc64(dataPtr, dataSize, crc64);

            IoDataOffset = KLogicalLogInformation::FixedMetadataSize;
        }

        //
        // Now compute CRC for the data in the IoBuffer
        //
        KIoBufferElement* ioBufferElement;
        for (ioBufferElement = IoData.First();
             (ioBufferElement != NULL) && (totalDataSize > 0);
             ioBufferElement = IoData.Next(*ioBufferElement))
        {
            IoDataOffset = IoDataOffset - KLogicalLogInformation::FixedMetadataSize;
            dataPtr = (std::uint8_t*)ioBufferElement->GetBuffer() + IoDataOffset;
            dataSize = ioBufferElement->QuerySize() - IoDataOffset;

            if (dataSize > totalDataSize)
            {
                dataSize = totalDataSize;
            }
            totalDataSize -= dataSize;

            crc64 = KChecksum::Crc64(dataPtr, dataSize, crc64);

            IoDataOffset = KLogicalLogInformation::FixedMetadataSize;
        }
        
        return(crc64);
    }

    //
    // This header is part of the metadata that is written to a block
    // log store and follows the core logger and ktl shim metadata
    // header.
    //
    struct MetadataBlockHeader
    {
        //
        // This is the offset from the beginning of the metadata block.
        // If the value is less than FixedMetadataSize then the stream
        // header is contained within the metadata. If larger than
        // FixedMetadataSize then the stream header is in the IoData
        // block
        //
        std::uint32_t OffsetToStreamHeader;

        //
        // These are a set of flags that describe the physical record written
        //

        //
        // Indicates that the record written is the last record of a logical log record
        //
        static const std::uint32_t IsEndOfLogicalRecord = 0x00000001;

        //
        // Flags are used when the logical log writes from user mode
        // are sent to the driver and indicated that the record marker
        // is at the end of the record being written. Within the driver the
        // flag gets translated to RecordMarkerOffsetPlusOne which has
        // the actual offset of where the record marker is located. The
        // driver does this since multiple records written get
        // coalesced into a single larger record.
        //
        union
        {
            std::uint32_t Flags;

            //
            // If this is the last record of a logical log then this is the offset into the
            // record that indicates the marked location.
            //
            std::uint32_t RecordMarkerOffsetPlusOne;
        };
    };

    //
    // FindLogicalLogHeaders is a utility routine for parsing a
    // physical log record into the various headers and data pointers.
    // It will also do validation on the record to verify that the
    // headers are well formed.
    //
    // MetadataBuffer is a pointer to the record metadata
    //
    // IoBuffer is a pointer to the data Io buffer for the record
    //
    // ReservedMetadataSize is the size of any metadata that the
    //     physical logger reserves ahead of any metadata available to the
    //     user of the log. Typically this would be logStream->QueryReservedMetadataSize()
    //
    // MetadataHeader returns with a pointer to the MetadataBlockHeader
    //
    // StreamBlockHeader returns with a pointer to the
    //     StreamBlockHeader. Note that it may be in the metadata or io
    //     data buffers.
    //
    // DataSize returns with the size of the valid data for the record
    //
    // DataOffset returns with an offset pointing to the beginning of
    //     the data. If the offset is less than FixedMetadataSize then the
    //     beginning of the data is in the metadata buffer. If the offset
    //     is larger than FixedMetadataSize then the beginning of the data
    //     is in the io buffer. Note that data may cross from metadata
    //     buffer into data buffer.
    //
    static ktl::StatusCode FindLogicalLogHeaders(
        /* [in] */ std::uint8_t* MetadataBuffer,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ std::uint32_t ReservedMetadataSize,
        /* [out] */ KLogicalLogInformation::MetadataBlockHeader*& MetadataHeader,
        /* [out] */ KLogicalLogInformation::StreamBlockHeader*& StreamBlockHeader,
        /* [out] */ std::uint32_t& DataSize,
        /* [out] */ std::uint32_t& DataOffset
    )
    {
        ktl::StatusCode status = STATUS_SUCCESS;
        std::uint8_t* p = MetadataBuffer;
        std::uint32_t totalDataSpace;

        StreamBlockHeader = NULL;
        
        MetadataHeader = (KLogicalLogInformation::MetadataBlockHeader*)(p + ReservedMetadataSize);

        if (MetadataHeader->OffsetToStreamHeader < KLogicalLogInformation::FixedMetadataSize)
        {
            if (! ( (MetadataHeader->OffsetToStreamHeader + sizeof(KLogicalLogInformation::StreamBlockHeader)) <=
                        KLogicalLogInformation::FixedMetadataSize))
            {
                KDbgErrorWData(0, "KLogicalLogInformation::FindLogicalLogHeaders MetadataHeader",
                               STATUS_INVALID_PARAMETER,
                               MetadataHeader->OffsetToStreamHeader,
                               KLogicalLogInformation::FixedMetadataSize,
                               sizeof(KLogicalLogInformation::StreamBlockHeader),
                               0);
                return(STATUS_INVALID_PARAMETER);
            }

            StreamBlockHeader = (KLogicalLogInformation::StreamBlockHeader*)(p + MetadataHeader->OffsetToStreamHeader);
        } else {
            if (! ( (MetadataHeader->OffsetToStreamHeader + sizeof(KLogicalLogInformation::StreamBlockHeader) -
                         KLogicalLogInformation::FixedMetadataSize) <= IoBuffer.First()->QuerySize()) )
            {
                KDbgErrorWData(0, "KLogicalLogInformation::FindLogicalLogHeaders MetadataHeader2",
                               STATUS_INVALID_PARAMETER,
                               MetadataHeader->OffsetToStreamHeader,
                               KLogicalLogInformation::FixedMetadataSize,
                               sizeof(KLogicalLogInformation::StreamBlockHeader),
                               IoBuffer.First()->QuerySize());
                return(STATUS_INVALID_PARAMETER);
            }

            p = (std::uint8_t*)IoBuffer.First()->GetBuffer();
            StreamBlockHeader = (KLogicalLogInformation::StreamBlockHeader*)(p +
                                                    (MetadataHeader->OffsetToStreamHeader - KLogicalLogInformation::FixedMetadataSize));
        }

        DataSize = StreamBlockHeader->DataSize;
        DataOffset = MetadataHeader->OffsetToStreamHeader + sizeof(KLogicalLogInformation::StreamBlockHeader);

        //
        // Ensure there is enough room left in buffer for all declared
        // data
        //
        totalDataSpace = (KLogicalLogInformation::FixedMetadataSize + IoBuffer.QuerySize()) -
                         (MetadataHeader->OffsetToStreamHeader + sizeof(KLogicalLogInformation::StreamBlockHeader));
        if (DataSize > totalDataSpace)
        {
            KDbgErrorWData(0, "KLogicalLogInformation::FindLogicalLogHeaders SpaceForData",
                           STATUS_INVALID_PARAMETER,
                           MetadataHeader->OffsetToStreamHeader,
                           DataSize,
                           totalDataSpace,
                           IoBuffer.QuerySize());
            return(STATUS_INVALID_PARAMETER);
        }
        
        return(status);
    }

    static ktl::StatusCode FindLogicalLogHeaders(
        /* [in] */ KBuffer::SPtr MetadataBuffer,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ std::uint32_t ReservedMetadataSize,
        /* [out] */ KLogicalLogInformation::MetadataBlockHeader*& MetadataHeader,
        /* [out] */ KLogicalLogInformation::StreamBlockHeader*& StreamBlockHeader,
        /* [out] */ std::uint32_t& DataSize,
        /* [out] */ std::uint32_t& DataOffset
    )
    {
        ktl::StatusCode status;
        
        status = FindLogicalLogHeaders((std::uint8_t*)MetadataBuffer->GetBuffer(),
                              IoBuffer,
                              ReservedMetadataSize,
                              MetadataHeader,
                              StreamBlockHeader,
                              DataSize,
                              DataOffset);

        return(status);
    }

    static ktl::StatusCode FindLogicalLogHeadersWithCoreLoggerOffset(
        /* [in] */ KBuffer::SPtr MetadataBuffer,
        /* [in] */ std::uint32_t CoreLoggerOffset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ std::uint32_t ReservedMetadataSize,
        /* [out] */ KLogicalLogInformation::MetadataBlockHeader*& MetadataHeader,
        /* [out] */ KLogicalLogInformation::StreamBlockHeader*& StreamBlockHeader,
        /* [out] */ std::uint32_t& DataSize,
        /* [out] */ std::uint32_t& DataOffset
    )
    {
        ktl::StatusCode status;
        
        status = FindLogicalLogHeaders((std::uint8_t*)(MetadataBuffer->GetBuffer()) - CoreLoggerOffset,
                              IoBuffer,
                              ReservedMetadataSize + CoreLoggerOffset,
                              MetadataHeader,
                              StreamBlockHeader,
                              DataSize,
                              DataOffset);

        return(status);
    }


    static ktl::StatusCode FindLogicalLogHeadersWithCoreLoggerOffset(
        /* [in] */ std::uint8_t* MetadataBuffer,
        /* [in] */ std::uint32_t CoreLoggerOffset,
        /* [in] */ KIoBuffer& IoBuffer,
        /* [in] */ std::uint32_t ReservedMetadataSize,
        /* [out] */ KLogicalLogInformation::MetadataBlockHeader*& MetadataHeader,
        /* [out] */ KLogicalLogInformation::StreamBlockHeader*& StreamBlockHeader,
        /* [out] */ std::uint32_t& DataSize,
        /* [out] */ std::uint32_t& DataOffset
    )
    {
        ktl::StatusCode status;
        
        status = FindLogicalLogHeaders(MetadataBuffer - CoreLoggerOffset,
                              IoBuffer,
                              ReservedMetadataSize + CoreLoggerOffset,
                              MetadataHeader,
                              StreamBlockHeader,
                              DataSize,
                              DataOffset);

        return(status);
    }


    //
    // The logical log stream type plugin supports the following
    // controls that are sent using LogStream->StartIoctl()
    //
    //
    // ControlCode = QueryLogicalLogTailAsnAndHighestOperationCount
    //     InBuffer = NULL
    //     OutBuffer = struct LogicalLogTailAsnAndHighestOperation
    //
    //     returns the tail asn and other info useful for recovery
    //
    // ControlCode = WriteOnlyToDedicatedLog
    //     InBuffer = NULL
    //     OutBuffer = NULL
    //
    //     configured all writes to only to dedicated log
    //
    // ControlCode = WriteToSharedAndDedicatedLog
    //     InBuffer = NULL
    //     OutBuffer = NULL
    //
    //     configured all writes to both shared and dedicated log
    //
    // ControlCode = QueryCurrentWriteInformation
    //     InBuffer = NULL
    //     OutBuffer = CurrentWriteInformation
    //
    //     return information about the latest completed writes
    //
    // ControlCode = QueryCurrentBuildInformation
    //     InBuffer = NULL
    //     OutBuffer = CurrentBuildInformation
    //
    //     return information about the build version and type
    //
    // ControlCode = DelaySharedWrites
    //    InBuffer = NULL
    //    OutBuffer = NULL
    //
    //    Configures a delay when writing to shared log
    //
    // ControlCode = DelayDedicatedWrites
    //    InBuffer = NULL
    //    OutBuffer = NULL
    //
    //    Configures a delay when writing to dedicated log
    //
    // ControlCode = SetWriteThrottleThreshold
    //    InBuffer = WriteThrottleThreshold with new values
    //    OutBuffer = WriteThrottleThreshold with previous values
    //
    //    Set the write threshold for throttling for the current stream
    //
    // ControlCode = QueryCurrentLogUsage
    //     InBuffer = NULL
    //     OutBuffer = CurrentLogUsageInformation
    //
    //     return information about the build version and type
    //
    // ControlCode = SetSharedTruncationAsn
    //    InBuffer = SharedTruncationAsnStruct with new values
    //    OutBuffer = SharedTruncationAsnStruct with previous values
    //
    //    Set the shared truncating ASN for the current stream
    //
    // ControlCode = QueryLogicalLogReadInformation
    //     InBuffer = NULL
    //     OutBuffer = struct LogicalLogReadInformation
    //
    //     returns information used for reading the log
    //
    // ControlCode = QueryAcceleratedFlushMode
    //     InBuffer = NULL
    //     OutBuffer = struct AcceleratedFlushMode
    //
    //     returns information about accelerated flush mode
    //
    enum
    {
        QueryLogicalLogTailAsnAndHighestOperationControl = 1,
        WriteOnlyToDedicatedLog = 2,
        WriteToSharedAndDedicatedLog = 3,
        QueryCurrentWriteInformation = 4,
        QueryCurrentBuildInformation = 5,
        SetWriteThrottleThreshold = 6,
#if DBG
        DelayDedicatedWrites = 7,
        DelaySharedWrites = 8,
#endif
        QueryCurrentLogUsageInformation = 9,
        EnableCoalescingWrites = 10,
        DisableCoalescingWrites = 11,
        SetSharedTruncationAsn = 12,

        QueryLogicalLogReadInformation = 13,

        QueryTelemetryStatistics = 14,
                                         
        QueryLogSizeAndSpaceRemaining = 15,
        
        QueryAcceleratedFlushMode = 16,

        Last = 16
    } LogicalLogControlCodes;

    struct TelemetryStatistics
    {
        std::int64_t DedicatedWriteBytesOutstanding;
        std::int64_t DedicatedWriteBytesOutstandingThreshold;
        std::int64_t ApplicationBytesWritten;
        std::int64_t SharedBytesWritten;
        std::int64_t DedicatedBytesWritten;
    };
    
    struct LogicalLogTailAsnAndHighestOperation
    {
        std::uint64_t HighestOperationCount;
        std::uint64_t TailAsn;
        std::uint32_t     MaximumBlockSize;
        KLogicalLogInformation::StreamBlockHeader RecoveredLogicalLogHeader;
    };
    
    struct CurrentWriteInformation
    {
        std::uint64_t MaxAsnWrittenToBothLogs;
    };

    struct CurrentBuildInformation
    {
        // The stream query and the logical log must report the same SF build.
        static constexpr std::uint32_t ProductBuild = 10011;

        std::uint32_t BuildNumber;
        std::uint8_t IsFreeBuild;
    };

    struct WriteThrottleThreshold
    {
        //
        // This is the maximum number of bytes that can be outstanding before
        // throttling occurs. 
        //
        std::int64_t MaximumOutstandingBytes;
    };
    static const std::int64_t WriteThrottleThresholdMinimum = 16 * (1024 * 1024);
    static const std::int64_t WriteThrottleThresholdNoLimit = -1;

    struct CurrentLogUsageInformation
    {
        std::uint32_t PercentageLogUsage;
    };

    struct SharedTruncationAsnStruct
    {
        //
        // This is the current shared truncation ASN
        //
        RvdLogAsn SharedTruncationAsn;
    };

    struct LogicalLogReadInformation
    {
        std::uint32_t     MaximumReadRecordSize;
    };
    
    struct LogSizeAndSpaceRemaining
    {
        std::uint64_t LogSize;
        std::uint64_t SpaceRemaining;
    };

    struct AcceleratedFlushMode
    {
        std::uint8_t IsAccelerateInActiveMode;
    };
        
};


            
class LLRecordObject : public KObject<LLRecordObject>
{
    public:
        LLRecordObject();
        ~LLRecordObject();

        void Clear();

        ktl::StatusCode Initialize(
            /* [in] */ std::uint32_t HeaderSkipOffset,
            /* [in] */ std::uint32_t CoreLoggerOverhead,
            /* [in] */ void* MetadataBuffer,
            /* [in] */ std::uint32_t MetadataBufferSize,
            /* [in][optional] */ KIoBuffer* IoBuffer
        );

        ktl::StatusCode Initialize(
            /* [in] */ std::uint32_t HeaderSkipOffset,
            /* [in] */ std::uint32_t CoreLoggerOverhead,
            /* [in] */ KBuffer& MetadataBuffer,
            /* [in][optional] */ KIoBuffer* IoBuffer
            );
        
        ktl::StatusCode Initialize(
            /* [in] */ std::uint32_t HeaderSkipOffset,
            /* [in] */ std::uint32_t CoreLoggerOverhead,
            /* [in] */ KIoBuffer& IoBuffer
            );

        ktl::StatusCode Initialize(
            /* [in] */ std::uint32_t HeaderSkipOffset,
            /* [in] */ std::uint32_t CoreLoggerOverhead,
            /* [in] */ KIoBuffer& MetadataIoBuffer,
            /* [in] */ KIoBuffer& IoBuffer
            );

        ktl::StatusCode InitializeExisting(
            /* [in] */ bool IgnoreDataSize
        );
        
        void InitializeSourceForCopy();
        void InitializeDestinationForCopy();
        
        ktl::StatusCode ValidateRecord();

        void UpdateValidationInformation();

        void UpdateHeaderInformation(
            /* [in] */ std::uint64_t StreamOffset,
            /* [in] */ std::uint64_t Version,
            /* [in] */ std::uint32_t DataSize,
            /* [in] */ std::uint64_t HeadTruncationPoint,
            /* [in] */ std::uint32_t Flags
            );

        void UpdateHeaderInformation(
            /* [in] */ std::uint64_t Version,
            /* [in] */ std::uint64_t HeadTruncationPoint,
            /* [in] */ std::uint32_t Flags
            );

        void UpdateHeaderInformation(
            /* [in] */ std::uint64_t StreamOffset,
            /* [in] */ std::uint64_t Version,
            /* [in] */ std::uint64_t HeadTruncationPoint
            );

        bool CopyFrom(
            /* [in][out] */ LLRecordObject& Source
            );

        bool CopyFrom(
            /* [in] */ std::uint8_t*& Source,
            /* [in] */ std::uint32_t& SourceOffset,
            /* [in] */ std::uint32_t& NumberOfBytes
            );

        bool CopyFrom(
            /* [in] */ KIoBuffer& Source,
            /* [in] */ std::uint32_t& SourceOffset,
            /* [in] */ std::uint32_t& NumberOfBytes
            );

        void InitializeHeadersForNewRecord(
            /* [in] */ KtlLogStreamId StreamId,
            /* [in] */ std::uint64_t StreamOffset,
            /* [in] */ std::uint64_t Version,
            /* [in] */ std::uint64_t HeadTruncationPoint = 0,
            /* [in] */ std::uint32_t Flags = 0
            );

        void TrimEndOfRecord(
            /* [in] */ std::uint32_t NewDataSize,
            /* [in] */ std::uint64_t Version,
            /* [in] */ std::uint64_t HeadTruncationPoint = 0,
            /* [in] */ std::uint32_t Flags = 0
            );

        ktl::StatusCode ExtendIoBuffer(
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ std::uint32_t IoBufferOffset,
            /* [in] */ std::uint32_t SizeToExtend
        );

        ktl::StatusCode TrimIoBufferToSizeNeeded();
        
        //
        // Source or Destination Accessors
        //
        bool IsInitialized()
        {
            return(_MetadataBuffer != NULL);
        }
        
        std::uint32_t GetRecordMarkerPlusOne()
        {
            return(_MetadataHeader->RecordMarkerOffsetPlusOne);
        }

        std::uint64_t GetStreamOffset()
        {
            return(_StreamBlockHeader->StreamOffset);
        }

        std::uint64_t GetVersion()
        {
            return(_StreamBlockHeader->HighestOperationId);
        }

        KIoBuffer* GetIoBuffer()
        {
            return(_IoBuffer.RawPtr());
        }

        std::uint8_t* GetMetadataBuffer()
        {
            return(_MetadataBuffer);
        }

        std::uint32_t GetMetadataBufferSize()
        {
            return(_MetadataBufferSize);
        }

        void SetRecordMarkerPlusOne(
            /* [in] */ std::uint32_t RecordMarkerPlusOne
        )
        {
            _MetadataHeader->RecordMarkerOffsetPlusOne = RecordMarkerPlusOne;
        }
        
        std::uint32_t GetDataSize(
            )
        {
            return(_DataSize);
        }

        void SetDataSize(/* [in] */ std::uint32_t DataSize)
        {
            _DataSize = DataSize;
            _StreamBlockHeader->DataSize = _DataSize;           
        }

        std::uint32_t GetDataOffset(
            )
        {
            return(_DataOffset);
        }

        KLogicalLogInformation::StreamBlockHeader* GetStreamBlockHeader(
            )
        {
            return(_StreamBlockHeader);
        }

        KLogicalLogInformation::MetadataBlockHeader* GetMetadataBlockHeader(
            )
        {
            return(_MetadataHeader);
        }

        std::uint32_t GetTrimmedIoBufferSize()
        {
            return(KLoggerUtilities::RoundUpTo4K(_IoBuffer->QuerySize() - _IoBufferSizeLeft));
        }

        std::uint32_t GetCoreLoggerOverhead()
        {
            return(_CoreLoggerOverhead);
        }

        void SetCoreLoggerOverhead(/* [in] */ std::uint32_t CoreLoggerOverhead)
        {
            _CoreLoggerOverhead = CoreLoggerOverhead;
        }

        std::uint32_t GetHeaderSkipOffset()
        {
            return(_HeaderSkipOffset);
        }

        //
        // Source accessors
        //
        std::uint32_t GetDataConsumed()
        {
            return(_DataConsumed);
        }
        
        std::uint32_t GetDataLeftInSource()
        {
            return(_DataSizeInRecordMetadata + _DataSizeInRecordIoBuffer);
        }

        //
        // Destination Accessors
        //
        std::uint32_t GetSpaceLeftInDestination()
        {
            return(_MetadataBufferSizeLeft + _IoBufferSizeLeft);
        }

        std::uint32_t GetIoBufferSpaceLeftInDestination()
        {
            return(_IoBufferSizeLeft);
        }
        
        std::uint32_t GetMetadataSpaceLeftInDestination()
        {
            return(_MetadataBufferSizeLeft);
        }

        std::uint32_t GetIoBufferOffsetInDestination()
        {
            return(_IoBufferOffset);
        }       
        

    private:
        std::uint32_t _HeaderSkipOffset;
        std::uint32_t _CoreLoggerOverhead;
        std::uint32_t _TotalOverhead;
        std::uint8_t* _MetadataBuffer;
        std::uint32_t _MetadataBufferSize;
        KIoBuffer::SPtr _IoBuffer;

        KLogicalLogInformation::MetadataBlockHeader* _MetadataHeader;
        KLogicalLogInformation::StreamBlockHeader* _StreamBlockHeader;
        std::uint32_t _DataSize;
        std::uint32_t _DataOffset;

        //
        // Used for destination of copy
        //
        std::uint8_t* _MetadataBufferPtr;
        std::uint32_t _MetadataBufferSizeLeft;
        std::uint32_t _IoBufferOffset;
        std::uint32_t _IoBufferSizeLeft;
        
        //
        // Used for source of copy
        //
        std::uint32_t _DataSizeInRecordMetadata;
        std::uint32_t _DataOffsetInRecordMetadata;
        std::uint32_t _DataSizeInRecordIoBuffer;
        std::uint32_t _DataOffsetInRecordIoBuffer;
        
        std::uint32_t _DataConsumed;
};

            


class KtlLogVerify
{
    public:
        //
        // Record verification support
        //
        static const std::uint64_t VerificationDataSignature = 0xabbadaba;

        struct KtlVerificationData
        {
            std::uint64_t Signature;
            std::uint64_t DataCrc64;
        };

        struct KtlMetadataHeader
        {
            KtlVerificationData VerificationData;
            std::uint32_t ActualMetadataSize;
        };

    public:
        static void
        ComputeCrc64ForIoBuffer(
            /* [in] */ const KIoBuffer::SPtr& IoBuffer,
            /* [in] */ std::uint32_t NumberBytesToChecksum,
            /* [in][out] */ std::uint64_t& Crc64
            );

        static void
        ComputeRecordVerification(
            /* [out] */ KtlLogVerify::KtlVerificationData& VerificationData,
            /* [in] */ KtlLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version,
            /* [in] */ std::uint32_t MetaDataLength,
            /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer
            );
        
        static ktl::StatusCode
        VerifyRecordCallback(
            /* [in][byte_count(MetaDataBufferSize)] */ std::uint8_t const *const MetaDataBuffer,
            /* [in] */ std::uint32_t MetaDataBufferSize,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer
            );                      
};

