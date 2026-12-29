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
            std::uint32_t AllocationTag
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
            OBJECT_TYPE ObjectType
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
            std::uint32_t RequestVersion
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
            std::uint32_t Value,
            std::uint32_t Alignment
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
            std::uint32_t WriteIndex
        );

        ktl::StatusCode WriteBytes(
            /* ByteCount bytes */ std::uint8_t* Bytes,
            std::uint32_t ByteCount,
            std::uint32_t Alignment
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
            void* Pvoid
        )
        {
            std::uint64_t u = (std::uint64_t)Pvoid;
            
            return(WriteBytes((std::uint8_t*)(&u),
                              sizeof(std::uint64_t),
                              sizeof(std::uint64_t)));
        }
        
        ktl::StatusCode WriteKBuffer(
            KBuffer::SPtr& Buffer
        );

        ktl::StatusCode WriteGuid(
            KGuid& Guid
        )
        {
            return(WriteBytes((std::uint8_t*)(&Guid),
                              sizeof(opensf::guid),
                              sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode WriteKtlLogContainerId(
            KtlLogContainerId& Id
        )
        {
            return(WriteBytes((std::uint8_t*)(&Id),
                              sizeof(KtlLogContainerId),
                              sizeof(std::uint32_t)));
        }

        ktl::StatusCode
        RequestMarshaller::WriteKtlLogContainerIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogId>& Array
        #else
            KArray<KtlLogContainerId>& Array
        #endif
        );      
        
        ktl::StatusCode WriteKtlLogStreamId(
            KtlLogStreamId& Id
        )
        {
            return(WriteBytes((std::uint8_t*)(&Id),
                              sizeof(KtlLogStreamId),
                              sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode
        RequestMarshaller::WriteKtlLogStreamIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStreamId>& Array
        #else
            KArray<KtlLogStreamId>& Array
        #endif
        );      
        
        ktl::StatusCode WriteKtlLogStreamType(
            KtlLogStreamType& Type
        )
        {
            return(WriteBytes((std::uint8_t*)(&Type),
                              sizeof(KtlLogStreamType),
                              sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode WriteRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
            RvdLogStream::RecordMetadata& Record
#else
            RecordMetadata& Record
#endif
        );
        
        ktl::StatusCode WriteRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStream::RecordMetadata>& Array
#else
            KArray<RecordMetadata>& Array
#endif
        );
        
        ktl::StatusCode WriteString(
            KString::CSPtr String
            );
        
        //
        // Methods to read from the buffer
        //
    protected:
        
        ktl::StatusCode SetReadIndex(
            std::uint32_t ReadIndex
        );

        ktl::StatusCode ReadBytes(
            /* ByteCount bytes */ std::uint8_t* Bytes,
            std::uint32_t ByteCount,
            std::uint32_t Alignment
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
            OBJECT_TYPEANDID& ObjectTypeAndId
        );
                
        ktl::StatusCode ReadKtlLogContainerId(
            KtlLogContainerId& Id
        )
        {
            return(ReadBytes((std::uint8_t*)(&Id),
                             sizeof(KtlLogContainerId),
                             sizeof(std::uint32_t)));
        }

        ktl::StatusCode
        RequestMarshaller::ReadKtlLogContainerIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogId>& Array
        #else
            KArray<KtlLogContainerId>& Array
        #endif
        );
        
        ktl::StatusCode ReadKtlLogStreamId(
            KtlLogStreamId& Id
        )
        {
            return(ReadBytes((std::uint8_t*)(&Id),
                             sizeof(KtlLogStreamId),
                             sizeof(std::uint32_t)));
        }       
        
        ktl::StatusCode
        RequestMarshaller::ReadKtlLogStreamIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStreamId>& Array
        #else
            KArray<KtlLogStreamId>& Array
        #endif
        );
        
        
        ktl::StatusCode ReadKtlLogStreamType(
            KtlLogStreamType& Type
        )
        {
            return(ReadBytes((std::uint8_t*)(&Type),
                             sizeof(KtlLogStreamType),
                             sizeof(std::uint32_t)));
        }       
        
        
        ktl::StatusCode ReadReadType(
            RvdLogStream::AsyncReadContext::ReadType& ReadType
        )
        {
            ReadType = RvdLogStream::AsyncReadContext::ReadTypeNotSpecified;
            return(ReadBytes((std::uint8_t*)(&ReadType),
                              sizeof(RvdLogStream::AsyncReadContext::ReadType),
                              sizeof(RvdLogStream::AsyncReadContext::ReadType)));
        }

        ktl::StatusCode ReadKBuffer(
            KBuffer::SPtr& Buffer
        );
        
        ktl::StatusCode ReadRecordDisposition(
#ifdef USE_RVDLOGGER_OBJECTS
            RvdLogStream::RecordDisposition& Disposition
#else
            KtlLogStream::RecordDisposition& Disposition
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
            RvdLogStream::RecordMetadata& Record
#else
            RecordMetadata& Record
#endif
        );
        
        ktl::StatusCode ReadRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStream::RecordMetadata>& Array
#else
            KArray<RecordMetadata>& Array
#endif
        );
        
        ktl::StatusCode ReadGuid(
            KGuid& Guid
        )
        {
            return(ReadBytes((std::uint8_t*)(&Guid),
                             sizeof(opensf::guid),
                             sizeof(std::uint32_t)));
        }
        
        ktl::StatusCode ReadString(
            KString::CSPtr& String
        );
        
        ktl::StatusCode ReadString(
            KString::SPtr& String
        );

        ktl::StatusCode ReadPVOID(
            void*& Pvoid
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
