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
            ULONG AllocationTag
            );

    public:
        typedef enum 
        {
            NullObject, LogManager, LogContainer, LogStream
        } OBJECT_TYPE;

        static const PWCHAR KTLLOGGER_DEVICE_NAME;
        // Buffered read/write request, device 0x8000, function 1.
        static const ULONG KTLLOGGER_DEVICE_IOCTL = 0x8000c004u;
        
    protected:
        inline BOOLEAN IsValidObjectType(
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
        static const ULONG REQUEST_VERSION_1 = 1;
        static const ULONG REQUEST_VERSION_2 = 2;
        static const ULONG REQUEST_VERSION_3 = 3;
        static const ULONG REQUEST_VERSION_4 = 4;
        static const ULONG REQUEST_VERSION_5 = 5;

        inline BOOLEAN IsValidRequestVersion(
            ULONG RequestVersion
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
        inline BOOLEAN IsValidRequestType(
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
        static const ULONG DefaultPreAllocRecordMetadataSize = 0x1000;    // 4K
        static const ULONG DefaultPreAllocMetadataSize = 0x1000;
        static const ULONG DefaultPreAllocDataSize = 0x1000;
#else
        static const ULONG DefaultPreAllocRecordMetadataSize = 0x4000;    // 16K
        static const ULONG DefaultPreAllocMetadataSize = 0x20000;         // 128K
        static const ULONG DefaultPreAllocDataSize = 0x100000;            // 1MB
#endif
        
        //
        // This specifies a NULL object
        //
        static const ULONGLONG OBJECTID_NULL = 0;
        
        typedef struct
        {
            OBJECT_TYPE ObjectType;
            ULONGLONG ObjectId;
        } OBJECT_TYPEANDID;

        //
        // Buffer Access methods
        //
        PVOID GetBuffer()
        {
            return(_Buffer);
        }

        ULONG GetWriteSize()
        {
            return(_WriteIndex);
        }

        ULONG GetBufferSize()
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
            ULONG Version;
            OBJECT_TYPEANDID ObjectTypeAndId;
            ULONGLONG RequestId;
            NTSTATUS FinalStatus;
            ULONG SizeNeeded;
            char Data[1];
        } REQUEST_BUFFER;

    protected:
        __inline ULONG AlignmentNeeded(
            ULONG Value,
            ULONG Alignment
        )
        {
            return(((Value + (Alignment-1)) & (~(Alignment-1))) - Value);
        }

        static const ULONG BaseReturnBufferSize = FIELD_OFFSET(REQUEST_BUFFER, Data);
        static const ULONG ObjectReturnBufferSize =
                          (BaseReturnBufferSize) +
                          (((BaseReturnBufferSize + (sizeof(LONGLONG)-1)) & (~(sizeof(LONGLONG)-1))) - BaseReturnBufferSize) +
                          sizeof(OBJECT_TYPEANDID);
        
        //
        // Methods to write to the buffer
        //
        NTSTATUS SetWriteIndex(
            ULONG WriteIndex
        );

        NTSTATUS WriteBytes(
            /* ByteCount bytes */ PUCHAR Bytes,
            ULONG ByteCount,
            ULONG Alignment
        );

    public:
        
        template <typename T>
        NTSTATUS
        WriteData(T Data)
        {
            return(WriteBytes((PUCHAR)(&Data),
                              sizeof(T),
                              sizeof(T)));           
        }
        
        NTSTATUS WritePVOID(
            PVOID Pvoid
        )
        {
            ULONGLONG u = (ULONGLONG)Pvoid;
            
            return(WriteBytes((PUCHAR)(&u),
                              sizeof(ULONGLONG),
                              sizeof(ULONGLONG)));           
        }
        
        NTSTATUS WriteKBuffer(
            KBuffer::SPtr& Buffer
        );

        NTSTATUS WriteGuid(
            KGuid& Guid
        )
        {
            return(WriteBytes((PUCHAR)(&Guid),
                              sizeof(GUID),
                              sizeof(ULONG)));
        }
        
        NTSTATUS WriteKtlLogContainerId(
            KtlLogContainerId& Id
        )
        {
            return(WriteBytes((PUCHAR)(&Id),
                              sizeof(KtlLogContainerId),
                              sizeof(ULONG)));
        }

        NTSTATUS
        RequestMarshaller::WriteKtlLogContainerIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogId>& Array
        #else
            KArray<KtlLogContainerId>& Array
        #endif
        );      
        
        NTSTATUS WriteKtlLogStreamId(
            KtlLogStreamId& Id
        )
        {
            return(WriteBytes((PUCHAR)(&Id),
                              sizeof(KtlLogStreamId),
                              sizeof(ULONG)));
        }
        
        NTSTATUS
        RequestMarshaller::WriteKtlLogStreamIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStreamId>& Array
        #else
            KArray<KtlLogStreamId>& Array
        #endif
        );      
        
        NTSTATUS WriteKtlLogStreamType(
            KtlLogStreamType& Type
        )
        {
            return(WriteBytes((PUCHAR)(&Type),
                              sizeof(KtlLogStreamType),
                              sizeof(ULONG)));
        }
        
        NTSTATUS WriteRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
            RvdLogStream::RecordMetadata& Record
#else
            RecordMetadata& Record
#endif
        );
        
        NTSTATUS WriteRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStream::RecordMetadata>& Array
#else
            KArray<RecordMetadata>& Array
#endif
        );
        
        NTSTATUS WriteString(
            KString::CSPtr String
            );
        
        //
        // Methods to read from the buffer
        //
    protected:
        
        NTSTATUS SetReadIndex(
            ULONG ReadIndex
        );

        NTSTATUS ReadBytes(
            /* ByteCount bytes */ PUCHAR Bytes,
            ULONG ByteCount,
            ULONG Alignment
        );

    public:
        template <typename T>
        NTSTATUS
        ReadData(T& Data)
        {
            return(ReadBytes((PUCHAR)(&Data),
                              sizeof(T),
                              sizeof(T)));           
        }

        NTSTATUS ReadObjectTypeAndId(                              
            OBJECT_TYPEANDID& ObjectTypeAndId
        );
                
        NTSTATUS ReadKtlLogContainerId(
            KtlLogContainerId& Id
        )
        {
            return(ReadBytes((PUCHAR)(&Id),
                             sizeof(KtlLogContainerId),
                             sizeof(ULONG)));
        }

        NTSTATUS
        RequestMarshaller::ReadKtlLogContainerIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogId>& Array
        #else
            KArray<KtlLogContainerId>& Array
        #endif
        );
        
        NTSTATUS ReadKtlLogStreamId(
            KtlLogStreamId& Id
        )
        {
            return(ReadBytes((PUCHAR)(&Id),
                             sizeof(KtlLogStreamId),
                             sizeof(ULONG)));
        }       
        
        NTSTATUS
        RequestMarshaller::ReadKtlLogStreamIdArray(
        #ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStreamId>& Array
        #else
            KArray<KtlLogStreamId>& Array
        #endif
        );
        
        
        NTSTATUS ReadKtlLogStreamType(
            KtlLogStreamType& Type
        )
        {
            return(ReadBytes((PUCHAR)(&Type),
                             sizeof(KtlLogStreamType),
                             sizeof(ULONG)));
        }       
        
        
        NTSTATUS ReadReadType(
            RvdLogStream::AsyncReadContext::ReadType& ReadType
        )
        {
            ReadType = RvdLogStream::AsyncReadContext::ReadTypeNotSpecified;
            return(ReadBytes((PUCHAR)(&ReadType),
                              sizeof(RvdLogStream::AsyncReadContext::ReadType),
                              sizeof(RvdLogStream::AsyncReadContext::ReadType)));
        }

        NTSTATUS ReadKBuffer(
            KBuffer::SPtr& Buffer
        );
        
        NTSTATUS ReadRecordDisposition(
#ifdef USE_RVDLOGGER_OBJECTS
            RvdLogStream::RecordDisposition& Disposition
#else
            KtlLogStream::RecordDisposition& Disposition
#endif
        )
        {
            return(ReadBytes((PUCHAR)(&Disposition),
#ifdef USE_RVDLOGGER_OBJECTS
                             sizeof(RvdLogStream::RecordDisposition),
                             sizeof(RvdLogStream::RecordDisposition)));
#else
                             sizeof(KtlLogStream::RecordDisposition),
                             sizeof(KtlLogStream::RecordDisposition)));
#endif
        }       

        NTSTATUS ReadRecordMetadata(
#ifdef USE_RVDLOGGER_OBJECTS
            RvdLogStream::RecordMetadata& Record
#else
            RecordMetadata& Record
#endif
        );
        
        NTSTATUS ReadRecordMetadataArray(
#ifdef USE_RVDLOGGER_OBJECTS
            KArray<RvdLogStream::RecordMetadata>& Array
#else
            KArray<RecordMetadata>& Array
#endif
        );
        
        NTSTATUS ReadGuid(
            KGuid& Guid
        )
        {
            return(ReadBytes((PUCHAR)(&Guid),
                             sizeof(GUID),
                             sizeof(ULONG)));
        }
        
        NTSTATUS ReadString(
            KString::CSPtr& String
        );
        
        NTSTATUS ReadString(
            KString::SPtr& String
        );

        NTSTATUS ReadPVOID(
            PVOID& Pvoid
        )
        {
            NTSTATUS status;
            
            ULONGLONG u = 0;
            status = ReadBytes((PUCHAR)(&u),
                             sizeof(ULONGLONG),
                             sizeof(ULONGLONG));
            if (ktl::status::succeeded(status))
            {
                Pvoid = (PVOID)(u);
            }
            
            return(status);
        }

    protected:
        PUCHAR _Buffer;
        ULONG _MaxIndex;
        ULONG _WriteIndex;
        ULONG _ReadIndex;
        BOOLEAN _ExtendBuffer;
        ULONGLONG _LogSize;
        ULONGLONG _LogSpaceRemaining;

        KBuffer::SPtr _KBuffer;
        ULONG _AllocationTag;     
};
