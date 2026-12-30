// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define NTDEVICE_NAME_STRING      L"\\Device\\KtlLogger"
#define SYMBOLIC_NAME_STRING     L"\\DosDevices\\KtlLogger"
#define DEVICEFILE_NAME_STRING     L"\\\\.\\KtlLogger"

class RequestMarshaller : public KObject<RequestMarshaller>, public KShared<RequestMarshaller>
{
    K_FORCE_SHARED_WITH_INHERITANCE(RequestMarshaller);

    protected:        
        RequestMarshaller(
            /* [in] */ std::uint32_t AllocationTag
            );

    public:
        typedef enum 
        {
            NullObject, LogManager, LogContainer, LogStream
        } OBJECT_TYPE;

        static const opensf::utf16::code_unit* const KTLLOGGER_DEVICE_NAME;
        // Buffered read/write request, device 0x8000, function 1.
        static const std::uint32_t KTLLOGGER_DEVICE_IOCTL = 0x8000c004u;
        
    protected:
        inline bool IsValidObjectType(
            /* [in] */ OBJECT_TYPE ObjectType
        )
        {
            if ((ObjectType != NullObject) &&
                (ObjectType != LogManager) &&
                (ObjectType != LogContainer) &&
                (ObjectType != LogStream))
            {
                return(false);
            }
            return(true);
        }
        
        //
        // Data structures and helper routines used for passing from user to kernel
        //
        static const std::uint32_t REQUEST_VERSION_1 = 1;
        static const std::uint32_t REQUEST_VERSION_2 = 2;
        static const std::uint32_t REQUEST_VERSION_3 = 3;
        static const std::uint32_t REQUEST_VERSION_4 = 4;
        static const std::uint32_t REQUEST_VERSION_5 = 5;

        inline bool IsValidRequestVersion(
            /* [in] */ std::uint32_t RequestVersion
            )
        {
            return ((RequestVersion == REQUEST_VERSION_1)
                || (RequestVersion == REQUEST_VERSION_2)
                || (RequestVersion == REQUEST_VERSION_3)
                || (RequestVersion == REQUEST_VERSION_5)) ? true : false;
        }

    public:
        typedef enum 
        {
            CreateObjectRequest, DeleteObjectRequest, ObjectMethodRequest
        } REQUEST_TYPE;

    protected:
        inline bool IsValidRequestType(
            REQUEST_TYPE RequestType
            )
        {
            if ((RequestType != CreateObjectRequest) &&
                (RequestType != DeleteObjectRequest) &&
                (RequestType != ObjectMethodRequest))
            {
                return(false);
            }
            return(true);
        }

    public:
        typedef enum
        {
            ObjectMethodNone,
            
            CreateLogContainer, OpenLogContainer, DeleteLogContainer, EnumerateLogContainers,

            CreateLogStream, DeleteLogStream, OpenLogStream, AssignAlias, RemoveAlias, ResolveAlias, CloseContainer,

            QueryRecordRange, QueryRecord, QueryRecords, Write, Reservation, Read, Truncate, WriteMetadata, ReadMetadata, Ioctl, CloseStream, StreamNotification,

            // Introduced in REQUEST_VERSION_2
            MultiRecordRead,
                    
            // Introduced in REQUEST_VERSION_3
            ConfigureLogManager,

			// Introduced in REQUEST_VERSION_4
			EnumerateStreams,

            // Introduced in REQUEST_VERSION_5
            WriteAndReturnLogUsage
                    
        } OBJECT_METHOD;


#ifdef FORCE_REALLOC
        static const std::uint32_t DefaultPreAllocRecordMetadataSize = 0x1000;    // 4K
        static const std::uint32_t DefaultPreAllocMetadataSize = 0x1000;
        static const std::uint32_t DefaultPreAllocDataSize = 0x1000;
#else
        static const std::uint32_t DefaultPreAllocRecordMetadataSize = 0x4000;    // 16K
        static const std::uint32_t DefaultPreAllocMetadataSize = 0x20000;         // 128K
        static const std::uint32_t DefaultPreAllocDataSize = 0x100000;            // 1MB
#endif
        
        //
        // This specifies a NULL object
        //
        static const std::uint64_t OBJECTID_NULL = 0;
        
        typedef struct
        {
            OBJECT_TYPE ObjectType;
            std::uint64_t ObjectId;
        } OBJECT_TYPEANDID;

        //
        // Buffer Access methods
        //
        void* GetBuffer()
        {
            return(_Buffer);
        }

        std::uint32_t GetWriteSize()
        {
            return(_WriteIndex);
        }

        std::uint32_t GetBufferSize()
        {
            return(_MaxIndex);
        }

        //
        // This is the format of the request as it is passed through
        // the buffered IOCTL
        //
        typedef struct 
        {
            REQUEST_TYPE RequestType;
            std::uint32_t Version;
            OBJECT_TYPEANDID ObjectTypeAndId;
            std::uint64_t RequestId;
            ktl::StatusCode FinalStatus;
            std::uint32_t SizeNeeded;
            char Data[1];
        } REQUEST_BUFFER;

    protected:
        __inline std::uint32_t AlignmentNeeded(
            /* [in] */ std::uint32_t Value,
            /* [in] */ std::uint32_t Alignment
        )
        {
            return(((Value + (Alignment-1)) & (~(Alignment-1))) - Value);
        }

        static const std::uint32_t BaseReturnBufferSize = FIELD_OFFSET(REQUEST_BUFFER, Data);
        static const std::uint32_t ObjectReturnBufferSize =
                          (BaseReturnBufferSize) +
                          (((BaseReturnBufferSize + (sizeof(std::int64_t)-1)) & (~(sizeof(std::int64_t)-1))) - BaseReturnBufferSize) +
                          sizeof(OBJECT_TYPEANDID);
        
        //
        // Methods to write to the buffer
        //
        ktl::StatusCode SetWriteIndex(
            /* [in] */ std::uint32_t WriteIndex
        );

        ktl::StatusCode WriteBytes(
            /* [in][byte_count(ByteCount)] */ std::uint8_t* Bytes,
            /* [in] */ std::uint32_t ByteCount,
            /* [in] */ std::uint32_t Alignment
        );

    public:
        
        template <typename T>
        ktl::StatusCode
        WriteData(T Data)
        {
            return(WriteBytes((std::uint8_t*)(&Data),
                              sizeof(T),
                              sizeof(T)));           
        }
        
        ktl::StatusCode WritePVOID(
            /* [in] */ void* Pvoid
        )
        {
            std::uint64_t u = (std::uint64_t)Pvoid;
            
            return(WriteBytes((std::uint8_t*)(&u),
                              sizeof(std::uint64_t),
                              sizeof(std::uint64_t)));
        }
        
        ktl::StatusCode WriteKBuffer(
            /* [in] */ KBuffer::SPtr& Buffer
        );

        ktl::StatusCode WriteGuid(
            /* [in] */ KGuid& Guid
        )
        {
            return(WriteBytes((std::uint8_t*)(&Guid),
                              sizeof(opensf::guid),
                              sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode WriteKtlLogContainerId(
            /* [in] */ KtlLogContainerId& Id
        )
        {
            return(WriteBytes((std::uint8_t*)(&Id),
                              sizeof(KtlLogContainerId),
                              sizeof(std::uint32_t)));
        }

        ktl::StatusCode
        RequestMarshaller::WriteKtlLogContainerIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ KArray<RvdLogId>& Array
        #else
            /* [in] */ KArray<KtlLogContainerId>& Array
        #endif
        );      
        
        ktl::StatusCode WriteKtlLogStreamId(
            /* [in] */ KtlLogStreamId& Id
        )
        {
            return(WriteBytes((std::uint8_t*)(&Id),
                              sizeof(KtlLogStreamId),
                              sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode
        RequestMarshaller::WriteKtlLogStreamIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ KArray<RvdLogStreamId>& Array
        #else
            /* [in] */ KArray<KtlLogStreamId>& Array
        #endif
        );      
        
        ktl::StatusCode WriteKtlLogStreamType(
            /* [in] */ KtlLogStreamType& Type
        )
        {
            return(WriteBytes((std::uint8_t*)(&Type),
                              sizeof(KtlLogStreamType),
                              sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode WriteRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ RvdLogStream::RecordMetadata& Record
#else
            /* [in] */ RecordMetadata& Record
#endif
        );
        
        ktl::StatusCode WriteRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ KArray<RvdLogStream::RecordMetadata>& Array
#else
            /* [in] */ KArray<RecordMetadata>& Array
#endif
        );
        
        ktl::StatusCode WriteString(
            /* [in] */ KString::CSPtr String
            );
        
        //
        // Methods to read from the buffer
        //
    protected:
        
        ktl::StatusCode SetReadIndex(
            /* [in] */ std::uint32_t ReadIndex
        );

        ktl::StatusCode ReadBytes(
            /* [in][byte_count(ByteCount)] */ std::uint8_t* Bytes,
            /* [in] */ std::uint32_t ByteCount,
            /* [in] */ std::uint32_t Alignment
        );

    public:
        template <typename T>
        ktl::StatusCode
        ReadData(T& Data)
        {
            return(ReadBytes((std::uint8_t*)(&Data),
                              sizeof(T),
                              sizeof(T)));           
        }

        ktl::StatusCode ReadObjectTypeAndId(
            /* [out] */ OBJECT_TYPEANDID& ObjectTypeAndId
        );
                
        ktl::StatusCode ReadKtlLogContainerId(
            /* [out] */ KtlLogContainerId& Id
        )
        {
            return(ReadBytes((std::uint8_t*)(&Id),
                             sizeof(KtlLogContainerId),
                             sizeof(std::uint32_t)));
        }

        ktl::StatusCode
        RequestMarshaller::ReadKtlLogContainerIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ KArray<RvdLogId>& Array
        #else
            /* [in] */ KArray<KtlLogContainerId>& Array
        #endif
        );
        
        ktl::StatusCode ReadKtlLogStreamId(
            /* [out] */ KtlLogStreamId& Id
        )
        {
            return(ReadBytes((std::uint8_t*)(&Id),
                             sizeof(KtlLogStreamId),
                             sizeof(std::uint32_t)));
        }       
        
        ktl::StatusCode
        RequestMarshaller::ReadKtlLogStreamIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ KArray<RvdLogStreamId>& Array
        #else
            /* [in] */ KArray<KtlLogStreamId>& Array
        #endif
        );
        
        
        ktl::StatusCode ReadKtlLogStreamType(
            /* [out] */ KtlLogStreamType& Type
        )
        {
            return(ReadBytes((std::uint8_t*)(&Type),
                             sizeof(KtlLogStreamType),
                             sizeof(std::uint32_t)));
        }       
        
        
        ktl::StatusCode ReadReadType(
            /* [out] */ RvdLogStream::AsyncReadContext::ReadType& ReadType
        )
        {
            ReadType = RvdLogStream::AsyncReadContext::ReadTypeNotSpecified;
            return(ReadBytes((std::uint8_t*)(&ReadType),
                              sizeof(RvdLogStream::AsyncReadContext::ReadType),
                              sizeof(RvdLogStream::AsyncReadContext::ReadType)));
        }

        ktl::StatusCode ReadKBuffer(
            /* [out] */ KBuffer::SPtr& Buffer
        );
        
        ktl::StatusCode ReadRecordDisposition(
#ifdef USE_RVDLOGGER_OBJECTS
            /* [out] */ RvdLogStream::RecordDisposition& Disposition
#else
            /* [out] */ KtlLogStream::RecordDisposition& Disposition
#endif
        )
        {
            return(ReadBytes((std::uint8_t*)(&Disposition),
#ifdef USE_RVDLOGGER_OBJECTS
                             sizeof(RvdLogStream::RecordDisposition),
                             sizeof(RvdLogStream::RecordDisposition)));
#else
                             sizeof(KtlLogStream::RecordDisposition),
                             sizeof(KtlLogStream::RecordDisposition)));
#endif
        }       

        ktl::StatusCode ReadRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ RvdLogStream::RecordMetadata& Record
#else
            /* [in] */ RecordMetadata& Record
#endif
        );
        
        ktl::StatusCode ReadRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
            /* [in] */ KArray<RvdLogStream::RecordMetadata>& Array
#else
            /* [in] */ KArray<RecordMetadata>& Array
#endif
        );
        
        ktl::StatusCode ReadGuid(
            /* [out] */ KGuid& Guid
        )
        {
            return(ReadBytes((std::uint8_t*)(&Guid),
                             sizeof(opensf::guid),
                             sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode ReadString(
            /* [out] */ KString::CSPtr& String
        );
        
        ktl::StatusCode ReadString(
            /* [out] */ KString::SPtr& String
        );

        ktl::StatusCode ReadPVOID(
            /* [out] */ void*& Pvoid
        )
        {
            ktl::StatusCode status;
            
            std::uint64_t u = 0;
            status = ReadBytes((std::uint8_t*)(&u),
                             sizeof(std::uint64_t),
                             sizeof(std::uint64_t));
            if (ktl::status::succeeded(status))
            {
                Pvoid = (void*)(u);
            }
            
            return(status);
        }

    protected:
        std::uint8_t* _Buffer;
        std::uint32_t _MaxIndex;
        std::uint32_t _WriteIndex;
        std::uint32_t _ReadIndex;
        bool _ExtendBuffer;
        std::uint64_t _LogSize;
        std::uint64_t _LogSpaceRemaining;

        KBuffer::SPtr _KBuffer;
        std::uint32_t _AllocationTag;
};
