/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    InternalRvdLogger.h

    Description:
      Internal constant and log storage structure definitions.

    History:
      PengLi, Richhas    22-Oct-2010         Initial version.

--*/

#pragma once

#include <ktl.h>
#include <ktrace.h>
#include <kinstrumentop.h>
#include <mutex>
#include <unordered_map>

#include "../inc/KtlPhysicalLog.h"
#include "../inc/KtlLogPath.h"


// Common global (static) utility functions
class RvdLogUtility
{
public:
    static std::uint32_t const      AsciiGuidLength = 38;

    static void
    //* Convert a GUID to an array of ascii characters in the form of:
    //      {12345678-1234-1234-1234-123456789012} - 38 bytes
    //
    GuidToAcsii(const GUID& Guid, /* 38 bytes */ std::uint8_t* ResultArray);

    class AsciiGuid
    {
    public:
        AsciiGuid();
        AsciiGuid(const GUID& Guid);

        const char*
        Get();

        void
        Set(const GUID& Guid);

    private:
        void
        Init();

    private:
        std::uint8_t           _Value[RvdLogUtility::AsciiGuidLength + 1];
    };

    class AsciiTwinGuid
    {
    public:
        AsciiTwinGuid();
        AsciiTwinGuid(const GUID& Guid0, const GUID& Guid1);

        const char*
        Get();

        void
        Set(const GUID& Guid0, const GUID& Guid1);

    private:
        void
        Init();

    private:
        std::uint8_t           _Value[(RvdLogUtility::AsciiGuidLength * 2) + 2];
    };
};

// Strong id and scalar types used in the implementation
class LogFormatSignature : public KStrongType<LogFormatSignature, KGuid>
{
    K_STRONG_TYPE(LogFormatSignature, KGuid);
public:
    LogFormatSignature() {}
    ~LogFormatSignature() {}
};

#define NUMBER_SIGNATURE_ULONGS 4

class RvdLogConfig;

//** Global Rvd Log implmentation constants
// BUG, richhas, xxxxx, some of these definitions will need to become
// configuration variables.

//
// Version 1.1 - Added CreationFlags
//
class RvdDiskLogConstants
{
public:
    static std::uint16_t const             MajorFormatVersion = 1;
    static std::uint16_t const             MinorFormatVersion = 1;
    static std::uint16_t const             SignatureULongs = NUMBER_SIGNATURE_ULONGS;
    static std::uint16_t const             MaxCreationPathSize = 512;
    static std::uint32_t const              BlockSize = 4 * 1024;
    static std::uint32_t const              MasterBlockSize = BlockSize;

    // Directory and file name strings:
    //      Log file names have the following format: "Log{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}.log"
    //                                                 0123456789012345678901234567890123456789012345
    static __inline wchar_t const&  DirectoryName() {return *(L"/RvdLog/");}
    static __inline wchar_t const&  RawDirectoryName() {return *(L"RvdLog/");}
    static __inline wchar_t const&  RawDirectoryNameStr() {return *(L"RvdLog");}
    static __inline wchar_t const&  NamePrefix()    {return *(L"Log");}
    static std::uint32_t const              NamePrefixSize = 3;
    static __inline wchar_t const&  NameExtension() {return *(L".log");}
    static std::uint32_t const              NameExtensionSize = 4;
    static std::uint32_t const              LogFileNameLength = 45;
    static std::uint32_t const              LogFileNameGuidOffset = 3;
    static std::uint32_t const              LogFileNameExtensionOffset = 41;
    static std::uint32_t const              LogFileNameGuidStrLength = LogFileNameExtensionOffset - LogFileNameGuidOffset;

    //** Well known KGuid values
    // Special Free StreamInfo StreamId GUID: {00000000-0000-0000-0000-000000000000}
    static RvdLogStreamId const&    FreeStreamInfoStreamId()
    {
        static GUID const freeStreamInfoStreamId = {0x00000000, 0x0000, 0x0000, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&freeStreamInfoStreamId));
    }

    // Special Invalid StreamId GUID: {00000000-0000-0000-0000-000000000001}
    static RvdLogStreamId const&    InvalidLogStreamId()
    {
        static GUID const invalidStreamId = {0x00000000, 0x0000, 0x0000, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&invalidStreamId));
    }

    // Special StreamType used to indicate a stream is being deleted: {00000000-0000-0000-0000-000000000002}
    static RvdLogStreamType const&  DeletingStreamType()
    {
        static GUID const deletingStreamType = {0x00000000, 0x0000, 0x0000, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02}};
        return *(reinterpret_cast<RvdLogStreamType const*>(&deletingStreamType));
    }

    // A valid log master block must have this GUID: {1F1B95F3-4563-4530-A26A-8E17436EDE58}
    static LogFormatSignature const&    LogFormatGuid()
    {
        static GUID const logFormatGuid = {0x1f1b95f3, 0x4563, 0x4530, {0xa2, 0x6a, 0x8e, 0x17, 0x43, 0x6e, 0xde, 0x58}};
        return *(reinterpret_cast<LogFormatSignature const*>(&logFormatGuid));
    }

    // All internal checkpoint records use this GUID: {C9DC46E5-B669-4a25-A9E2-0DFF3D95C163}
    // as their LogStreamId.
    static RvdLogStreamId const&    CheckpointStreamId()
    {
        static GUID const checkpointStreamId = {0xc9dc46e5, 0xb669, 0x4a25, {0xa9, 0xe2, 0xd, 0xff, 0x3d, 0x95, 0xc1, 0x63}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&checkpointStreamId));
    }

    // All internal checkpoint records use this GUID: {4D92BFD4-169D-4cd7-8229-9E9BA0108D67}
    // as their LogStreamId.
    static RvdLogStreamType const&    CheckpointStreamType()
    {
        static GUID const checkpointStreamType = {0x4d92bfd4, 0x169d, 0x4cd7, {0x82, 0x29, 0x9e, 0x9b, 0xa0, 0x10, 0x8d, 0x67}};
        return *(reinterpret_cast<RvdLogStreamType const*>(&checkpointStreamType));
    }

    // Log records of this stream are valid but do not contain any real data.
    // They are used to fill holes in the log. GUID: {522A951E-C4CF-409b-A952-6D5C98660476}
    static RvdLogStreamId const&    DummyStreamId()
    {
        static GUID const dummyStreamId = {0x522a951e, 0xc4cf, 0x409b, {0xa9, 0x52, 0x6d, 0x5c, 0x98, 0x66, 0x4, 0x76}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&dummyStreamId));
    }

    // Dummy stream type. GUID: {EBB58FCA-9D68-498b-A8C9-96C125B7A27}
    static __inline RvdLogStreamType const&    DummyStreamType()
    {
        static GUID const dummyStreamType = {0xebb58fca, 0x9d68, 0x498b, {0xa8, 0xc9, 0x96, 0xc1, 0x25, 0xb7, 0xa2, 0x71}};
        return *(reinterpret_cast<RvdLogStreamType const*>(&dummyStreamType));
    }

    //
    // RvdOnDiskLog uses the diskId and logId as keys for identifying the logs. As Linux does not have a
    // concept of a diskId, we define a hardcoded disk id used on linux platform.    
    //
    static __inline GUID const&    HardCodedVolumeGuid()
    {
        // {3D88CD76-DE60-43cc-A6DE-D45FFA85D728}
        static const GUID hardcodedVolumeGuid = 
            { 0x3d88cd76, 0xde60, 0x43cc, { 0xa6, 0xde, 0xd4, 0x5f, 0xfa, 0x85, 0xd7, 0x28 } };
        
        return hardcodedVolumeGuid;
    }

private:
    RvdDiskLogConstants();      // Disallow construction

public:
    //** Common utility functions

    static ktl::StatusCode BuildFullyQualifiedLogName(const KGuid&, const RvdLogId& id, std::wstring& path)
    {
        try { path = ktl::log::default_path(id.Get()); }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
        return ktl::status::success;
    }

    static std::uint32_t __inline
    ToNumberOfBlocks(std::uint32_t SizeInBytes)
    {
        return (SizeInBytes + (BlockSize - 1)) / BlockSize;
    }

    static std::uint32_t __inline
    RoundUpToBlockBoundary(std::uint32_t SizeInBytes)
    {
        return ToNumberOfBlocks(SizeInBytes) * BlockSize;
    }

    static bool IsValidLogFileName(std::wstring_view name, KGuid& id);
    static ktl::StatusCode ValidatePath(std::wstring_view path);
};

//* Configuration class describing an RVD Log's geometric "constants"
class RvdLogOnDiskConfig
{
protected:
    static std::uint32_t const      _DefaultMaxRecordSize = 16 * 1024 * 1024;

private:
    static std::int64_t const   _MinMaxRecordsPerFile = 16;
    static std::uint32_t const      _DefaultMaxNumberOfStreams = 1024;
    static std::uint32_t const      _DefaultMaxQueuedWriteDepth = _DefaultMaxRecordSize;
    static std::uint32_t const      _DefaultMaxRecordsPerCheckpointInterval = 4;
    static std::uint32_t const      _DefaultMaxRecordsPerStreamCheckpointInterval = 8;
    static std::uint32_t const      _MinMaxRecordSize = RvdDiskLogConstants::BlockSize * 4;
    static std::uint32_t const      _DefaultMaxRecordMetadataFactor = 4;        // 1/4 MaxRecordSize

public:
    __inline RvdLogOnDiskConfig();
    __inline void Set(RvdLogOnDiskConfig& Other);
    __inline RvdLogOnDiskConfig(RvdLogOnDiskConfig& Other);
    __inline std::uint32_t GetMaxNumberOfStreams();
    __inline std::uint32_t GetMaxRecordSize();
    __inline std::uint32_t GetMaxQueuedWriteDepth();
    __inline std::uint8_t Is4KBoundary(std::uint32_t ValueInQuestion);
    __inline std::uint64_t GetMinFileSize();
    __inline std::uint64_t GetCheckpointInterval();
    __inline std::uint64_t GetStreamCheckpointInterval();
    __inline std::uint8_t IsValidConfig();
    __inline std::uint8_t IsValidConfig(std::uint64_t FileSize);
    __inline std::uint32_t GetMaxMetadataSize();
    __inline std::uint32_t GetMaxIoBufferSize();
    __inline std::uint32_t GetMaxUserMetadataSize();
    __inline std::uint64_t GetMinFreeSpace();
    __inline bool operator==(RvdLogOnDiskConfig& Other);
    __inline bool operator!=(RvdLogOnDiskConfig& Other);

public:
    static std::uint32_t const      DefaultMaxRecordSize = _DefaultMaxRecordSize;
    static std::uint32_t const      DefaultMaxNumberOfStreams = _DefaultMaxNumberOfStreams;

protected:
    std::uint32_t   _MaxNumberOfStreams;
    std::uint32_t   _MaxRecordSize;
    std::uint32_t   _MaxQueuedWriteDepth;

private:
    std::uint32_t   _Filler0;
};

class RvdLogConfig : public KObject<RvdLogConfig>, public RvdLogOnDiskConfig
{
public:
    __inline RvdLogConfig();
    __inline RvdLogConfig(RvdLogOnDiskConfig& OnDiskConfig);
    __inline RvdLogConfig(std::uint32_t Streams, std::uint32_t MaxRecordSize, std::uint32_t MaxQueuedWriteDepth);
    __inline RvdLogConfig(std::uint32_t Streams, std::uint32_t MaxRecordSize = _DefaultMaxRecordSize);
    __inline std::uint32_t const MaxUserRecordSize();

private:
    __inline static void Init(RvdLogConfig& This, std::uint32_t Streams, std::uint32_t MaxRecordSize, std::uint32_t MaxQueuedWriteDepth);
};

//** Log File Structure Definitions
class RvdLogLsn : public KStrongType<RvdLogLsn, std::int64_t volatile>
{
    K_STRONG_TYPE(RvdLogLsn, std::int64_t volatile);

public:
    RvdLogLsn() : KStrongType<RvdLogLsn, std::int64_t volatile>(RvdLogLsn::Null()) {}

    // All valid log LSNs must be between Null and Max, exclusively.
    static RvdLogLsn const&
    Null()
    {
        static RvdLogLsn const nullLsn((std::int64_t)-1);
        return nullLsn;
    }

    static RvdLogLsn const&
    Min()
    {
        static RvdLogLsn const minLsn((std::int64_t)0);
        return minLsn;
    }

    static RvdLogLsn const&
    Max()
    {
        static RvdLogLsn const maxLsn(INT64_MAX);
        return maxLsn;
    }

    std::uint8_t
    IsNull()
    {
        return (*this) == Null();
    }

    __inline std::uint8_t
    SetIfLarger(std::int64_t newValue)
    {
        auto oldValue = __atomic_load_n(&_Value, __ATOMIC_SEQ_CST);
        while (newValue > oldValue)
        {
            if (__atomic_compare_exchange_n(&_Value, &oldValue, newValue, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
            {
                return true;
            }
        }

        return false;
    }

    __inline RvdLogLsn
    operator+=(const std::int64_t Right)
    {
        KAssert(Right > Null().Get());
        if (Right != 0)
        {
            while (!SetIfLarger(_Value + Right)) {};
        }
        return *this;
    }

    __inline RvdLogLsn
    operator+(const std::int64_t Right) const
    {
        return RvdLogLsn(_Value + Right);
    }

    __inline std::uint8_t
    SetIfLarger(RvdLogLsn& NewSuggestedLsn)
    {
        return SetIfLarger(NewSuggestedLsn.Get());
    }
};

// Valid record LSNs in a log stream are in the range of [LowestLsn, HighestLsn], inclusively.
// NextLsn is HighestLsn plus the size of the latest record in the stream.
//
// If there are no records in the stream, all three LSNs are identical,
// but may or may not be RvdLogLsn::Null().
//
// If there is only one record in the stream, LowestLsn is the same as HighestLsn,
// but smaller than NextLsn.
struct RvdLogStreamInformation
{
    RvdLogStreamId      LogStreamId;
    RvdLogStreamType    LogStreamType;
    RvdLogLsn           LowestLsn;      // Lower closed bound of the log stream LSN
    RvdLogLsn           HighestLsn;     // Higher closed bound of the log stream LSN
    RvdLogLsn           NextLsn;        // LSN immediately after the latest record

    std::uint8_t
    IsEmptyStream()
    {
        return HighestLsn == NextLsn;
    }

    RvdLogStreamInformation() {}
};

//** Common on-disk log record header.
//
// Each log record begins with this header, followed by IO buffer. The header is
// padded to the closest RvdDiskLogConstants::BlockSize boundary.
struct RvdLogRecordHeader
{
    RvdLogRecordHeader() {};

    union
    {
        #pragma warning(push)
        #pragma warning(disable:4201)   // C4201: nonstandard extension used : nameless struct/union
        struct
        {
            // LSN of this log record.
            RvdLogLsn   Lsn;

            // Any LSN less than HighestCompletedLsn have completed their log write
            // at the time of generating this log record header.
            RvdLogLsn   HighestCompletedLsn;

            // Lsn of the last internal checkpoint record.
            RvdLogLsn   LastCheckPointLsn;

            // Lsn of the previous log record in the same log stream.
            RvdLogLsn   PrevLsnInLogStream;
        };
        #pragma warning(pop)

        // NOTE: The purpose of the union is to support a two-phase chksum approach;
        //       first the entire header and meta-data is chksummed starting with LogId
        //       and then once Lsn assignments have occured the last chunck of the
        //       RvdLogRecordHeader (LsnChksumBlock) is then included in ThisBlockChecksum.
        std::uint8_t           LsnChksumBlock[4 * sizeof(RvdLogLsn)];
    };

    // Unique id of this log.
    // It is given when a log is created.
    RvdLogId            LogId;

    // Version of the on-disk log record data structure.
    std::uint16_t              MajorVersion;
    std::uint16_t              MinorVersion;

    std::uint32_t               Reserved1;              // Pad to 8-byte boundary

    // Signature unique to each physical log.
    // It is created at log creation time.
    // All valid log records in the log must have this signature.
    std::uint32_t               LogSignature[RvdDiskLogConstants::SignatureULongs];
    static const std::uint32_t  LogSignatureSize = RvdDiskLogConstants::SignatureULongs * sizeof(std::uint32_t);

    // Unique id of this log stream.
    RvdLogStreamId      LogStreamId;

    // Type of this log stream.
    RvdLogStreamType    LogStreamType;

    // On-disk size of this header in bytes, including MetaData.
    // ThisHeaderSize is always multiples of RvdDiskLogConstants::BlockSize.
    std::uint32_t               ThisHeaderSize;

    // Size of the IO buffer contained in this log record.
    // IoBufferSize is always multiples of RvdDiskLogConstants::BlockSize.
    std::uint32_t               IoBufferSize;

    // Size of MetaData in bytes that follow the RvdLogRecordHeader.
    std::uint32_t               MetaDataSize;

    std::uint32_t               Reserved2;              // Pad to 8-byte boundary

    // Checksum of this header, including MetaData. This value is formed (and validated) in two steps.
    // First the overall header (MetaDataSize + sizeof(RvdLogRecordHeader) - sizeof(LsnChksumBlock). Then
    // second, LsnChksumBlock is checkedsummed with the result from the phase.
    std::uint64_t           ThisBlockChecksum;

    //** Utility Functions
    void
    Initialize(
        RvdLogId const&         LogId1,
        /* LogSignatureSize elements */ std::uint32_t* const            LogSignature1,
        RvdLogStreamId const&   LogStreamId1,
        RvdLogStreamType const& LogStreamType1,
        std::uint32_t                   HeaderSize,
        std::uint32_t                   IoBufferSize1,
        std::uint32_t                   MetaDataSize1)
    {
        this->LogId = LogId1;
        KMemCpySafe(&this->LogSignature[0], sizeof(this->LogSignature), LogSignature1, LogSignatureSize);
        this->LogStreamId = LogStreamId1;
        this->LogStreamType = LogStreamType1;
        this->ThisHeaderSize = HeaderSize;
        this->IoBufferSize = IoBufferSize1;
        this->MetaDataSize = MetaDataSize1;
        this->MajorVersion = RvdDiskLogConstants::MajorFormatVersion;
        this->MinorVersion = RvdDiskLogConstants::MinorFormatVersion;
        this->ThisBlockChecksum = 0;
    }

    void
    InitializeLsnProperties(
        RvdLogLsn const    Lsn1,
        RvdLogLsn const    HighestCompletedLsn1,
        RvdLogLsn const    LastCheckPointLsn1,
        RvdLogLsn const    PrevLsnInLogStream1)
    {
        KAssert(Lsn1 > HighestCompletedLsn1);
        KAssert(Lsn1 > PrevLsnInLogStream1);
        KAssert(Lsn1 > LastCheckPointLsn1);

        this->Lsn = Lsn1;
        this->HighestCompletedLsn = HighestCompletedLsn1;
        this->LastCheckPointLsn = LastCheckPointLsn1;
        this->PrevLsnInLogStream = PrevLsnInLogStream1;
    }

    static std::uint64_t __inline
    ToFileAddress(RvdLogLsn Lsn, std::uint64_t LogFileLsnSpace)
    // Convert the given Lsn with in the provided LogFileLsnSpace into the mapped file offest.
    //
    {
        KAssert((Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()));
        return (Lsn.Get() % LogFileLsnSpace) + RvdDiskLogConstants::BlockSize; // Allow for log header
    }

    static std::uint64_t __inline
    ToFileAddress(
        RvdLogLsn Lsn,
        std::uint64_t LogFileLsnSpace,
        std::uint32_t const SizeToMap,
        std::uint32_t& FirstSegmentSize)
    //
    // Map an LSN and length (from that LSN) -> file offset and length of a first segment
    //
    // Parameters:
    //      Lsn             - Starting location in LSN-space
    //      LogFileLsnSpace - Size of the LSN-space to map to
    //      SizeToMap       - Length of the LSN-space
    //
    // Returns:              - File Offset of a first segment of the LSN-space [Lsn, Lsn + SizeToMap)
    //      FirstSegmentSize - size of the returned File Offset of the first segment of the LSN-space [Lsn, Lsn + SizeToMap).
    //                         NOTE: if this value is < SizeToMap; then the file space is wrapped
    //
    //
    {
        KAssert((Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()));
        KAssert(SizeToMap <= LogFileLsnSpace);

        std::uint64_t lsnSpaceOffset = Lsn.Get() % LogFileLsnSpace;
        std::uint64_t longFirstSegmentSize = ((lsnSpaceOffset + SizeToMap) > LogFileLsnSpace) ? (LogFileLsnSpace - lsnSpaceOffset)
                                                                                           : SizeToMap;
        KInvariant(longFirstSegmentSize <= UINT32_MAX);
        FirstSegmentSize = (std::uint32_t)longFirstSegmentSize;
        return lsnSpaceOffset + RvdDiskLogConstants::BlockSize; // Allow for log header
    }

    static std::uint64_t __inline
    ToFileAddressEx(
        RvdLogLsn Lsn,
        std::uint64_t LogFileLsnSpace,
        std::uint64_t const SizeToMap,
        std::uint64_t& FirstSegmentSize)
    //
    // Map an LSN and length (from that LSN) -> file offset and length of a first segment
    //
    // Parameters:
    //      Lsn             - Starting location in LSN-space
    //      LogFileLsnSpace - Size of the LSN-space to map to
    //      SizeToMap       - Length of the LSN-space
    //
    // Returns:              - File Offset of a first segment of the LSN-space [Lsn, Lsn + SizeToMap)
    //      FirstSegmentSize - size of the returned File Offset of the first segment of the LSN-space [Lsn, Lsn + SizeToMap).
    //                         NOTE: if this value is < SizeToMap; then the file space is wrapped
    //
    //
    {
        KAssert((Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()));
        KAssert(SizeToMap <= LogFileLsnSpace);

        std::uint64_t lsnSpaceOffset = Lsn.Get() % LogFileLsnSpace;
        FirstSegmentSize = ((lsnSpaceOffset + SizeToMap) > LogFileLsnSpace) ? (LogFileLsnSpace - lsnSpaceOffset)
                                                                            : SizeToMap;
        return lsnSpaceOffset + RvdDiskLogConstants::BlockSize; // Allow for log header
    }

    std::uint8_t
    IsBasicallyValid(
        RvdLogConfig& Config,
        std::uint64_t const CurrentFileOffset,
        RvdLogId& LogId1,
        std::uint32_t (&LogSignature1)[RvdDiskLogConstants::SignatureULongs],
        std::uint64_t LogFileLsnSpace,
        RvdLogLsn* const LsnToValidate = nullptr)
    {
        if ((this->MajorVersion != RvdDiskLogConstants::MajorFormatVersion)                                     ||
            (this->MinorVersion != RvdDiskLogConstants::MinorFormatVersion)                                     ||
            (this->LogId != LogId1)                                                                              ||
            (std::memcmp(LogSignature, LogSignature1, RvdLogRecordHeader::LogSignatureSize) != 0)               ||
            (RvdLogRecordHeader::ToFileAddress(this->Lsn, LogFileLsnSpace) != CurrentFileOffset)                ||
            (this->PrevLsnInLogStream >= this->Lsn)                                                             ||
            (this->LastCheckPointLsn >= this->Lsn)                                                              ||
            (this->HighestCompletedLsn >= this->Lsn)                                                            ||
            ((this->ThisHeaderSize % RvdDiskLogConstants::BlockSize) != 0)                                      ||
            ((this->IoBufferSize % RvdDiskLogConstants::BlockSize) != 0)                                        ||
            (this->MetaDataSize > this->ThisHeaderSize)                                                         ||
            ((this->ThisHeaderSize + this->IoBufferSize) > Config.GetMaxRecordSize())                           ||
            ((LsnToValidate != nullptr) && ((*LsnToValidate) != this->Lsn)))
        {
            return false;
        }

        return true;
    }

    ktl::StatusCode
    ChecksumIsValid(std::uint32_t BufferSize)
    {
        std::uint32_t       sizeToCheckSum = sizeof(RvdLogRecordHeader) + this->MetaDataSize;
        std::uint64_t   savedChksum = this->ThisBlockChecksum;

        if (sizeToCheckSum > BufferSize)
        {
            return K_STATUS_LOG_STRUCTURE_FAULT;
        }

        this->ThisBlockChecksum = 0;
        std::uint64_t   partialChksum = KChecksum::Crc64(
            ((std::uint8_t*)this) + sizeof(this->LsnChksumBlock),
            sizeToCheckSum - sizeof(this->LsnChksumBlock));
        this->ThisBlockChecksum = savedChksum;

        std::uint8_t b;
        b = (KChecksum::Crc64(this, sizeof(this->LsnChksumBlock), partialChksum) == savedChksum);
        return (b ? ktl::status::success : ktl::status::crc_error);
    }
};


//** On-disk record header structure common to both all records in a user log stream
struct RvdLogUserStreamRecordHeader : public RvdLogRecordHeader
{
    enum                    Type : std::uint32_t {UserRecord = 0, CheckPointRecord = 1};
    Type                    RecordType;
    std::uint32_t                   Reserved1;

    // The current log stream truncation point.
    RvdLogAsn               TruncationPoint;

    // If this record is a copy of another previous record,
    // this field is the LSN of that previous record.
    // This is used for copy-forward.
    RvdLogLsn               CopyRecordLsn;

    //** Utility Functions
    void
    Initialize(
        Type                    RecordType1,
        RvdLogId const&         LogId1,
        /* LogSignatureSize elements */ std::uint32_t* const            LogSignature1,
        RvdLogStreamId const&   LogStreamId1,
        RvdLogStreamType const& LogStreamType1,
        std::uint32_t                   HeaderSize1,
        std::uint32_t                   IoBufferSize1,
        std::uint32_t                   MetaDataSize1,
        RvdLogAsn               TruncationPoint1)
    {
        RvdLogRecordHeader::Initialize(
            LogId1,
            LogSignature1,
            LogStreamId1,
            LogStreamType1,
            HeaderSize1,
            IoBufferSize1,
            MetaDataSize1);

        this->RecordType = RecordType1;
        this->CopyRecordLsn = RvdLogLsn::Null();
        this->TruncationPoint = TruncationPoint1;
        this->Reserved1 = 0;
    }
};

//** Common on-disk header structure of all user defined stream records.
//      RecordType == UserRecord
#pragma warning(push)
#pragma warning(disable : 4200)

struct RvdLogUserRecordHeader : public RvdLogUserStreamRecordHeader
{
    // Asn of this log record.
    RvdLogAsn           Asn;

    // Version of this log record.
    std::uint64_t           AsnVersion;

    std::uint8_t               UserMetaData[];

    //** Supporting Utility Functions
    std::uint32_t __inline
    GetSizeOfUserMetaData()
    {
        KAssert(MetaDataSize >= (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader)));
        std::uint32_t       result = MetaDataSize - (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader));
        return result;
    }

    std::uint32_t static __inline
    ComputeMetaDataSize(std::uint32_t ForUserMetaDataSize)
    {
        std::uint32_t       result = ForUserMetaDataSize + (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader));
        return result;
    }

    static std::uint32_t
    ComputeSizeOnDisk(std::uint32_t MetaDataSize)
    //
    //  Compute size of header (including metadata) size on disk - rounded to next BlockSize
    //
    //  Returns: Size in bytes of the headers + metadata - always multiple of BlockSize
    {
        return RvdDiskLogConstants::RoundUpToBlockBoundary(MetaDataSize + sizeof(RvdLogUserRecordHeader));
    }

    static std::uint32_t
    ComputePaddingSize(std::uint32_t MetaDataSize)
    //
    //  Compute size of header padding at the end of the headers + metadata
    //
    //  Returns: Size in bytes of padding at the end of the header + metadata
    {
        return ComputeSizeOnDisk(MetaDataSize) - (MetaDataSize + sizeof(RvdLogUserRecordHeader));
    }
};
static_assert(
    sizeof(RvdLogUserRecordHeader) <= RvdDiskLogConstants::BlockSize,
    "RvdLogUserRecordHeader too large to fit in first block");

#pragma warning(pop)

// On-disk sub-structure array element for RvdLogCheckpointStreamRecords.
// It contains the mapping between <Asn, Version> and Lsn.
struct AsnLsnMappingEntry
{
    RvdLogAsn       RecordAsn;
    std::uint64_t       RecordAsnVersion;
    RvdLogLsn       RecordLsn;
    std::uint32_t           IoBufferSizeHint;   // Useful when fetching the operation data from log disk.
    std::uint32_t           Reserved1;

    AsnLsnMappingEntry() {};

    AsnLsnMappingEntry(RvdLogAsn Asn, std::uint64_t Version, RvdLogLsn Lsn, std::uint32_t IoBufferSizeHint)
        :   RecordAsn(Asn),
            RecordAsnVersion(Version),
            RecordLsn(Lsn),
            IoBufferSizeHint(IoBufferSizeHint)
    {
    }
};

// On-disk sub-structure array element for RvdLogCheckpointStreamRecords.
//
// This structure is used to track the LSN of a record in a user log stream.
struct RvdLogLsnEntry
{
    RvdLogLsn       Lsn;                            // Lsn
    std::uint32_t           HeaderAndMetaDataSize;
    std::uint32_t           IoBufferSize;
};

//** On-disk structure of internal checkpoint records carried in a user stream.
//      RecordType == CheckPointRecord
#pragma warning(push)
#pragma warning(disable : 4200)

struct RvdLogUserStreamCheckPointRecordHeader : public RvdLogUserStreamRecordHeader
{
    std::uint32_t                           NumberOfSegments;
    std::uint32_t                           SegmentNumber;                  // 0 - (NumberOfSegments - 1)
    std::uint32_t                           NumberOfAsnMappingEntries;
    std::uint32_t                           NumberOfLsnEntries;
    AsnLsnMappingEntry              AsnLsnMappingArray[0];

    AsnLsnMappingEntry* const
    GetAsnLsnMappingArray()
    {
        return (&AsnLsnMappingArray[0]);
    }

    // Entries in this list are ordered by their LSNs.
    // They can be accessed like array elements via zero-based indexes.
    // The assumption is that the number of log records is small,
    // i.e., max ~O(1000) so we can afford to track them in memory.
    //RvdLogLsnEntry                LsnEntryArray[NumberOfLsnEntries];

    RvdLogLsnEntry* const
    GetLsnEntryArray()
    {
        return (RvdLogLsnEntry*)(&AsnLsnMappingArray[NumberOfAsnMappingEntries]);
    }

    //** Supporting Utility Functions
    static std::uint32_t
    ComputeMaxSizeOnDisk(RvdLogConfig& Config)
    {
        return Config.GetMaxMetadataSize();
    }

    //static ULONG const MaxSinglePartRecordSize = RvdDiskLogConstants::MaxMetadataSize;
    static std::uint32_t __inline
    GetMaxSinglePartRecordSize(RvdLogConfig& Config)
    {
        return Config.GetMaxMetadataSize();
    };

    //static ULONG const MaxMultiPartRecordSize = MaxSinglePartRecordSize / 2;
    static std::uint32_t __inline
    GetMaxMultiPartRecordSize(RvdLogConfig& Config)
    {
        return Config.GetMaxMetadataSize() / 2;
    };

    static std::uint32_t
    //
    //  Compute size of record size on disk - rounded to next BlockSize
    //
    //  Returns:
    //          Size in bytes of all records (headers + metadata) - always multiple of BlockSize
    //          NumberOfRecords - Number of records needed to hold contents
    //
    ComputeSizeOnDisk(
        RvdLogConfig& Config,
        std::uint32_t NumberOfAsnMappingEntries,
        std::uint32_t NumberOfLsnEntries,
        std::uint32_t& NumberOfRecords)
    {
        std::uint32_t recordSize = (sizeof(RvdLogUserStreamCheckPointRecordHeader)) +
                           (sizeof(AsnLsnMappingEntry) * NumberOfAsnMappingEntries) +
                           (sizeof(RvdLogLsnEntry) * NumberOfLsnEntries);

        if (recordSize <= GetMaxSinglePartRecordSize(Config))
        {
            NumberOfRecords = 1;
            return RvdDiskLogConstants::RoundUpToBlockBoundary(recordSize);
        }

        // A single log record can't contain all the indicated entries; must calculate a
        // Multi-segment record layout: a series of MaxMultiPartRecordSize (max size) records.
        std::uint32_t const perRecSpace = GetMaxMultiPartRecordSize(Config) - sizeof(RvdLogUserStreamCheckPointRecordHeader);
        std::uint32_t const maxAsnEntriesPerRec = perRecSpace / sizeof(AsnLsnMappingEntry);
        std::uint32_t const maxLsnEntriesPerRec = perRecSpace / sizeof(RvdLogLsnEntry);

        std::uint32_t const fullRecsForAsnEntries = NumberOfAsnMappingEntries / maxAsnEntriesPerRec;
        std::uint32_t const numberOfAsnsInPartialRec = NumberOfAsnMappingEntries % maxAsnEntriesPerRec;
        std::uint32_t const freeSpaceInPartialRecAfterAsns = perRecSpace - (numberOfAsnsInPartialRec * sizeof(AsnLsnMappingEntry));
        std::uint32_t const numberOfLsnsInPartialRec = freeSpaceInPartialRecAfterAsns / sizeof(RvdLogLsnEntry);
        std::uint32_t const numberOfLsnsBeyondPartialRec = NumberOfLsnEntries - numberOfLsnsInPartialRec;
        std::uint32_t const fullRecsForRemainingLsnEntries = numberOfLsnsBeyondPartialRec / maxLsnEntriesPerRec;
        std::uint32_t const numberOfLsnEntriesInLastRec = NumberOfLsnEntries -
                                                  numberOfLsnsInPartialRec -
                                                  (fullRecsForRemainingLsnEntries * maxLsnEntriesPerRec);

        std::uint32_t       totalRecords    = fullRecsForAsnEntries + fullRecsForRemainingLsnEntries;
        std::uint64_t   totalSize       = totalRecords * GetMaxMultiPartRecordSize(Config);

        if (numberOfAsnsInPartialRec + numberOfLsnsInPartialRec > 0)
        {
            totalSize += RvdDiskLogConstants::RoundUpToBlockBoundary(
                                (numberOfAsnsInPartialRec * sizeof(AsnLsnMappingEntry)) +
                                (numberOfLsnsInPartialRec * sizeof(RvdLogLsnEntry)) +
                                sizeof(RvdLogUserStreamCheckPointRecordHeader));
            totalRecords++;
        }

        if (numberOfLsnEntriesInLastRec > 0)
        {
            totalSize += RvdDiskLogConstants::RoundUpToBlockBoundary(
                                (numberOfLsnEntriesInLastRec * sizeof(RvdLogLsnEntry)) +
                                sizeof(RvdLogUserStreamCheckPointRecordHeader));
            totalRecords++;
        }

        KAssert((totalSize % RvdDiskLogConstants::BlockSize) == 0);
        KInvariant(totalSize <= UINT32_MAX);

        NumberOfRecords = totalRecords;
        return (std::uint32_t)totalSize;
    }

    static std::uint32_t
    ComputeRecordPaddingSize(RvdLogConfig& Config, std::uint32_t NumberOfAsnMappingEntries, std::uint32_t NumberOfLsnEntries)
    //
    //  Compute size of header padding at the end of the headers
    //
    //  Returns: Size in bytes of padding at the end of the header
    {
        std::uint32_t recordSize = (sizeof(RvdLogUserStreamCheckPointRecordHeader)) +
                           (sizeof(AsnLsnMappingEntry) * NumberOfAsnMappingEntries) +
                           (sizeof(RvdLogLsnEntry) * NumberOfLsnEntries);

        std::uint32_t records = 0;

        recordSize = ComputeSizeOnDisk(Config, NumberOfAsnMappingEntries, NumberOfLsnEntries, records) - recordSize;
        KInvariant(records == 1);

        return recordSize;
    }
};
#pragma warning(pop)


//** On-disk and in-memory record structure for checkpoints protecting the
//   physical log file as a whole. These records are stored in the dedicated
//   checkpoint stream:
//      LogStreamId == RvdDiskLogConstants::CheckpointStreamId
#pragma warning(push)
#pragma warning(disable : 4200)

struct RvdLogPhysicalCheckpointRecord : public RvdLogRecordHeader
{
    std::uint32_t                   NumberOfLogStreams;
    std::uint32_t                   Reserved1;
    RvdLogStreamInformation LogStreamArray[0];

    //** Supporting Utility Functions
    static std::uint32_t
    ComputeSizeOnDisk(std::uint32_t NumberOfLogStreams)
    //
    //  Compute size of header size on disk - rounded to next BlockSize
    //
    //  Returns: Size in bytes of the headers + metadata - always multiple of BlockSize
    {
        std::uint32_t recordSize = (sizeof(RvdLogPhysicalCheckpointRecord)) +
                           (sizeof(RvdLogStreamInformation) * NumberOfLogStreams);

        return RvdDiskLogConstants::RoundUpToBlockBoundary(recordSize);
    }

    static std::uint32_t
    ComputePaddingSize(std::uint32_t NumberOfLogStreams)
    //
    //  Compute size of header padding at the end of the headers
    //
    //  Returns: Size in bytes of padding at the end of the header
    {
        std::uint32_t recordSize = (sizeof(RvdLogPhysicalCheckpointRecord)) +
                           (sizeof(RvdLogStreamInformation) * NumberOfLogStreams);

        return ComputeSizeOnDisk(NumberOfLogStreams) - recordSize;
    }

    static std::uint32_t
    ComputeMaxSizeOnDisk(RvdLogConfig& Config)
    {
        return ComputeSizeOnDisk(Config.GetMaxNumberOfStreams());
    }

    static std::uint32_t
    ComputeMaxSizeOnDisk(RvdLogOnDiskConfig* Config)
    {
        return ComputeSizeOnDisk(Config->GetMaxNumberOfStreams());
    }

};
#pragma warning(pop)


//** On disk log file configuration structure all-inline implementation
__inline
RvdLogOnDiskConfig::RvdLogOnDiskConfig()
    :   _MaxNumberOfStreams(_DefaultMaxNumberOfStreams),
        _MaxRecordSize(_DefaultMaxRecordSize),
        _MaxQueuedWriteDepth(_DefaultMaxQueuedWriteDepth),
        _Filler0(0)
{
    KAssert(IsValidConfig());
}

__inline void
RvdLogOnDiskConfig::Set(RvdLogOnDiskConfig& Other)
{
    _MaxNumberOfStreams = Other._MaxNumberOfStreams;
    _MaxRecordSize = Other._MaxRecordSize;
    _MaxQueuedWriteDepth = Other._MaxQueuedWriteDepth;
    _Filler0 = Other._Filler0;
    KInvariant(IsValidConfig());
}

__inline
RvdLogOnDiskConfig::RvdLogOnDiskConfig(RvdLogOnDiskConfig& Other)
{
    Set(Other);
}

__inline std::uint8_t
RvdLogOnDiskConfig::Is4KBoundary(std::uint32_t ValueInQuestion)
{
    return (ValueInQuestion & 0xFFF) == 0;
}

__inline std::uint8_t
RvdLogOnDiskConfig::IsValidConfig()
{
    // MaxQueuedWriteDepth guarentees that no more than that amount of stream data outstanding in write queues is pending
    // at any time so that the recovery logic can make this assumption when scanning backwards trying to find the last stable
    // (continous) region in LSN space. Thus no single record larger than MaxQueuedWriteDepth can be written.
    //
    // This condition also guarantees that if the log is full or wraps, there is at least one checkpoint log record.

    return  (_MaxRecordSize >= _MinMaxRecordSize) &&
        (_MaxRecordSize <= _MaxQueuedWriteDepth) &&
        Is4KBoundary(_MaxRecordSize) &&
        Is4KBoundary(_MaxQueuedWriteDepth) &&
        (GetCheckpointInterval() < GetMinFileSize()) &&
        (_MaxNumberOfStreams >= 2) &&
        (_Filler0 == 0) &&
        (GetCheckpointInterval() <= INT64_MAX) &&
        (GetStreamCheckpointInterval() <= INT64_MAX) &&
        (GetCheckpointInterval() >= _MaxQueuedWriteDepth) &&
        (GetStreamCheckpointInterval() >= _MaxQueuedWriteDepth) &&
        (RvdLogPhysicalCheckpointRecord::ComputeMaxSizeOnDisk(this) <= _MaxQueuedWriteDepth);
}

__inline std::uint8_t
RvdLogOnDiskConfig::IsValidConfig(std::uint64_t FileSize)
{
    return IsValidConfig() && (FileSize >= GetMinFileSize());
}

__inline std::uint32_t
RvdLogOnDiskConfig::GetMaxNumberOfStreams()
{
    return _MaxNumberOfStreams;
}

__inline std::uint32_t
RvdLogOnDiskConfig::GetMaxRecordSize()
{
    return _MaxRecordSize;
}

__inline std::uint32_t
RvdLogOnDiskConfig::GetMaxQueuedWriteDepth()
{
    return _MaxQueuedWriteDepth;
}

__inline std::uint64_t
RvdLogOnDiskConfig::GetMinFileSize()
{
    return _MinMaxRecordsPerFile * _MaxRecordSize;
}

__inline std::uint64_t
RvdLogOnDiskConfig::GetCheckpointInterval()
{
    return (std::uint64_t)_MaxRecordSize * _DefaultMaxRecordsPerCheckpointInterval;
}

__inline std::uint64_t
RvdLogOnDiskConfig::GetStreamCheckpointInterval()
{
    return (std::uint64_t)_MaxRecordSize * _DefaultMaxRecordsPerStreamCheckpointInterval;
}

// Max allowed metadata and IO buffer size of a log record.
__inline std::uint32_t
RvdLogOnDiskConfig::GetMaxMetadataSize()
{
    return _MaxRecordSize / _DefaultMaxRecordMetadataFactor;
}

__inline std::uint32_t
RvdLogOnDiskConfig::GetMaxIoBufferSize()
{
    return _MaxRecordSize - RvdDiskLogConstants::BlockSize;
}

// Max allowed user record limits
__inline std::uint32_t
RvdLogOnDiskConfig::GetMaxUserMetadataSize()
{
    return GetMaxMetadataSize() - RvdDiskLogConstants::BlockSize;
}

// Minimal reserved free space for copy-forward.
__inline std::uint64_t
RvdLogOnDiskConfig::GetMinFreeSpace()
{
    return (std::int64_t)_MaxRecordSize * 2;
}

__inline bool
RvdLogOnDiskConfig::operator==(RvdLogOnDiskConfig& Other)
{
    return  (_MaxRecordSize == Other._MaxRecordSize)                &&
            (_MaxQueuedWriteDepth == Other._MaxQueuedWriteDepth)    &&
            (_MaxNumberOfStreams == Other._MaxNumberOfStreams)      &&
            (_Filler0 == 0);
}

__inline bool
RvdLogOnDiskConfig::operator!=(RvdLogOnDiskConfig& Other)
{
    return !(*this == Other);
}


//** In-memory version of RvdLogOnDiskConfig - w/soft error detection and indication via KObject::Status()
__inline void
RvdLogConfig::Init(RvdLogConfig& This, std::uint32_t Streams, std::uint32_t MaxRecordSize, std::uint32_t MaxQueuedWriteDepth)
{
    This._MaxNumberOfStreams = Streams;
    This._MaxRecordSize = MaxRecordSize;
    This._MaxQueuedWriteDepth = MaxQueuedWriteDepth;

    if (!This.IsValidConfig())
    {
        This.SetConstructorStatus(ktl::status::invalid_parameter);
    }
}

_inline
RvdLogConfig::RvdLogConfig()
{
    KAssert(ktl::status::succeeded(Status()));
}

_inline
RvdLogConfig::RvdLogConfig(RvdLogOnDiskConfig& OnDiskConfig)
{
    Init(
        *this,
        OnDiskConfig.GetMaxNumberOfStreams(),
        OnDiskConfig.GetMaxRecordSize(),
        OnDiskConfig.GetMaxQueuedWriteDepth());
}

_inline
RvdLogConfig::RvdLogConfig(std::uint32_t Streams, std::uint32_t MaxRecordSize, std::uint32_t MaxQueuedWriteDepth)
{
    Init(*this, Streams, MaxRecordSize, MaxQueuedWriteDepth);
}

_inline
RvdLogConfig::RvdLogConfig(std::uint32_t Streams, std::uint32_t MaxRecordSize)
{
    Init(*this, Streams, MaxRecordSize, MaxRecordSize);
}

__inline std::uint32_t const
RvdLogConfig::MaxUserRecordSize()
{
    // The maximum user record size must consider the possibility of both a physical
    // and a stream level checkpoint records
    return _MaxRecordSize                       // Overall physical record limit
            - RvdDiskLogConstants::BlockSize    // The worst case header overhead
            - RvdLogUserStreamCheckPointRecordHeader::ComputeMaxSizeOnDisk(*this)
            - RvdLogPhysicalCheckpointRecord::ComputeMaxSizeOnDisk(*this);
}


//** On-disk master block data structure. It is padded to
// one RvdDiskLogConstants::BlockSize on disk.
//
// There are two master blocks per log container.
// One is at the beginning of the log container file,
// another is at the end.
struct RvdLogMasterBlock
{
    // Version of the on-disk log record data structure.
    std::uint16_t              MajorVersion;
    std::uint16_t              MinorVersion;

    // Reserved.
    std::uint32_t               Reserved1;

    // All logs must have this GUID.
    LogFormatSignature  LogFormatGuid;

    // Unique id of this log.
    // It is given when a log is created.
    RvdLogId            LogId;

    // Signature unique to each physical log. It is created at log creation time.
    // All valid log records in the log must have this signature.
    std::uint32_t               LogSignature[RvdDiskLogConstants::SignatureULongs];

    // Size of the log container file in bytes.
    std::uint64_t           LogFileSize;

    // Location in logfile (should be either 0 or LogFileSize - MasterBlockSize)
    std::uint64_t           MasterBlockLocation;

    // Logfile configured geometry
    RvdLogOnDiskConfig  GeometryConfig;

    // LogFile creation path: empty if created (only) in the default location
    //      NOTE: If this directory does not contain a hardlink to the log file,
    //            the file will be deleted from the system by removing all hardlinks.
    wchar_t               CreationDirectory[RvdDiskLogConstants::MaxCreationPathSize];        // zero-term
    static const std::uint32_t  CreationDirectoryMaxSize = RvdDiskLogConstants::MaxCreationPathSize * sizeof(wchar_t);

    // LogFile type is limited to 32 WCHAR
    wchar_t               LogType[RvdLogManager::AsyncCreateLog::MaxLogTypeLength];
    static const std::uint32_t  LogTypeMaxSize = RvdLogManager::AsyncCreateLog::MaxLogTypeLength * sizeof(wchar_t);

    // Checksum of this header.
    std::uint64_t           ThisBlockChecksum;

    // Creation flags
    std::uint32_t                CreationFlags;

    //** Utility functions
    ktl::StatusCode
    Validate(
        RvdLogId& LogId1,
        std::uint64_t LogFileSize1,
        std::uint64_t MasterBlockLocation1,
        std::uint32_t(* const LogSignature1)[RvdDiskLogConstants::SignatureULongs] = nullptr)
    {
        if ((this->MajorVersion != RvdDiskLogConstants::MajorFormatVersion) ||
            (this->MinorVersion != RvdDiskLogConstants::MinorFormatVersion) ||
            (this->LogFormatGuid != RvdDiskLogConstants::LogFormatGuid())   ||
            (this->LogId != LogId1)                                         ||
            (this->LogFileSize != LogFileSize1)                             ||
            (this->MasterBlockLocation != MasterBlockLocation1)             ||
            (!this->GeometryConfig.IsValidConfig(this->LogFileSize)))
        {
            return K_STATUS_LOG_STRUCTURE_FAULT;
        }

        if (LogSignature1 != nullptr)
        {
            if (std::memcmp(LogSignature1, LogSignature, sizeof(LogSignature)) != 0)
            {
                return K_STATUS_LOG_STRUCTURE_FAULT;
            }
        }

        std::uint64_t savedChksum = this->ThisBlockChecksum;
        this->ThisBlockChecksum = 0;
        std::uint8_t checksumWorked = (KChecksum::Crc64(this, RvdDiskLogConstants::MasterBlockSize, 0) == savedChksum);
        this->ThisBlockChecksum = savedChksum;

        return (checksumWorked) ? ktl::status::success : K_STATUS_LOG_STRUCTURE_FAULT;
    }
};

static_assert(
    sizeof(RvdLogMasterBlock) <= RvdDiskLogConstants::MasterBlockSize,
    "RvdLogMasterBlock too large");


//** Convenient typedefs and forward defs
class RvdLogStreamImp;
class LogStreamDescriptor;
class AsyncDeleteLogStreamContextImp;
typedef KSharedPtr<KWeakRef<RvdLogStreamImp>> StreamWRef;

//** RvdLogLsnEntryTracker
class RvdLogLsnEntryTracker
{
public:
    RvdLogLsnEntryTracker(KAllocator& Allocator);
    ~RvdLogLsnEntryTracker();

    void
    Clear();

    //* This routine adds a new LSN to the tracking array. The new LSN must be higher than all previous LSNs.
    //  Arguments:
    //        Lsn                     - Supplies a pointer to the LSN.
    //        HeaderSize              - Supplies size of the record header (incuding meta data).
    //        IoBufferSize            - Supplies size of the record IO buffer.
    //
    //  Return Value:
    //      STATUS_SUCCESS
    //      STATUS_INSUFFICIENT_RESOURCES
    //
    ktl::StatusCode
    AddHigherLsnRecord(RvdLogLsn Lsn, std::uint32_t HeaderSize, std::uint32_t IoBufferSize);

    // Returns: Highest Lsn Removed
    RvdLogLsn
    RemoveHighestLsnRecord();

    //* This routine adds a new LSN to the tracking array. The new LSN must be lower than all previous LSNs.
    //  Arguments:
    //        Lsn                     - Supplies a pointer to the LSN.
    //        HeaderSize              - Supplies size of the record header (incuding meta data).
    //        IoBufferSize            - Supplies size of the record IO buffer.
    //
    //  Return Value:
    //      STATUS_SUCCESS
    //      STATUS_INSUFFICIENT_RESOURCES
    //
    ktl::StatusCode
    AddLowerLsnRecord(RvdLogLsn Lsn, std::uint32_t HeaderSize, std::uint32_t IoBufferSize);

    //* This routine truncates all LSNs up to NewLowestLsn. Any LSN lower than NewLowestLsn is
    //  removed from the tracking array.
    //
    //  Arguments:
    //       NewLowestLsn    - Supplies a reference to the new lowest LSN.
    //
    void
    Truncate(RvdLogLsn NewLowestLsn);

    //* This routine returns the number of log records in the tracking array.
    //
    std::uint32_t
    QueryNumberOfRecords();

    //* This routine gives caller the ability to read each LSN via an index, like an array.
    //  Valid indexes are from zero up to QueryNumberOfRecords() - 1. One can use this routine
    //  to access individual LSNs, or to enumerate all LSNs.
    //
    //  Arguments:
    //      LogRecordIndex  - Supplies index of the record in the tracking array.
    //      Lsn             - Returns LSN of the record.
    //      HeaderSize      - Optionally returns header (including meta data) size of the record.
    //      IoBufferSize    - Optionally returns IO buffer size of the record.
    //
    //  Return Value:
    //      STATUS_SUCCESS
    //      STATUS_INVALID_PARAMETER
    //
    ktl::StatusCode
    QueryRecord(
        std::uint32_t              LogRecordIndex,
        RvdLogLsn&        Lsn,
        std::uint32_t* const  HeaderAndMetadataSize,
        std::uint32_t* const  IoBufferSize);

    //* This routine returns the total size of all log records in the tracking array.
    //
    std::int64_t
    QueryTotalSize();

    //* This routine returns a copy of all log record LSN entries. It is more efficient than
    //  enumerating all records and copying them one by one.
    //
    //  Arguments:
    //      NumberOfEntries - On input, supplies the number of elements in LsnArray.
    //                        On output, returns the number of LSN entries copied
    //                        into LsnArray.
    //      LsnArray        - Returns the LSN entries. Enteries are returned in increasing
    //                        LSN order.
    //
    //  Return Value:
    //      STATUS_SUCCESS
    //      STATUS_INVALID_PARAMETER    - NumberOfEntries = # entries in table
    //
    ktl::StatusCode
    GetAllRecordLsns(
        std::uint32_t* const                            NumberOfEntries,
        /* *NumberOfEntries elements */ RvdLogLsnEntry*  ResultingLsnEntries);

    //* This routine returns a copy of all log record LSN entries into a supplied KIoBuffer; extending
    //  that KIoBuffer as needed.
    //
    //  Arguments:
    //      SegmentSize     - Size that limits the number of entries before PreableSize bytes are skipped.
    //      PreambleSize    - Number of bytes to skip at the front of each segment (except for the 1st).
    //      IoBuffer        - KIoBuffer[IoBufferOffset on entry] == RvdLogLsnEntry[NumberOfEntries] on
    //                        return. If multiple segments are generated (NumberOfSegments > 1), 1)  end of
    //                        segments are padded as needed such that a returned entry is not split across
    //                        4k page boundary AND PreambleSize space is skipped at the start of each segment
    //                        after the first.
    //
    //      IoBufferOffset      - Logical starting into IoBuffer that the first RvdLogLsnEntry will be stored.
    //      TotalNumberOfEntries- Returns the number of LSN entries copied into IoBuffer.
    //      NumberOfEntriesIn1stSegment - Returns number of entries stored in 1st segment at IoBufferOffset (if any)
    //      NumberOfSegments            - Returns total number of segments needed to store the results
    //
    //  Return Value:
    //      STATUS_SUCCESS
    //      STATUS_INSUFFICIENT_RESOURCES
    //
    ktl::StatusCode
    GetAllRecordLsnsIntoIoBuffer(
        std::uint32_t              SegmentSize,
        std::uint32_t              PreambleSize,
        KIoBuffer&         IoBuffer,
        std::uint32_t&          IoBufferOffset,
        std::uint32_t&            TotalNumberOfEntries,
        std::uint32_t&            NumberOfEntriesIn1stSegment,
        std::uint32_t&            NumberOfSegments);

    //* This routine, if successful, guarentees the next two calls to AddHigherLsnRecord()
    //  will succeed.
    //
    //  Return Value:
    //      STATUS_SUCCESS
    //      STATUS_INSUFFICIENT_RESOURCES
    //
    ktl::StatusCode
    GuarenteeAddTwoHigherRecords();

    //* Load the contents of an empty RvdLogLsnEntryTracker from another provided instance.
    //
    //
    //  Return Value:
    //      ....
    //
    //  NOTE: the contents of Src are cleared.
    //
    ktl::StatusCode
    Load(
        RvdLogLsnEntryTracker& Src,
        RvdLogLsn *const LowestLsn = nullptr,
        RvdLogLsn *const HighestLsn = nullptr);

private:

    // BUG, richhas, xxxxxx, Consider making RvdLogLsnEntryBlock a KNodeListShared<> derivation
    struct RvdLogLsnEntryBlock
    {
        static const std::uint32_t          _NumberOfEntriesPerBlock = 1024;
        KListEntry                  _BlockLinks;
        RvdLogLsnEntry              _Entries[_NumberOfEntriesPerBlock];
    };
    // BUG, richhas, xxxxxx, Consider constraining _NumberOfEntriesPerBlock so that sizeof(RvdLogLsnEntryBlock) is
    //                       <= sizeof(BlkSize). This, combined with the willingness to waste some disk space because
    //                       of empty/truncated entries in the first/last blks, would make production of a KIoBuffer
    //                       in GetAllRecordLsnsIntoIoBuffer() simpler. This would also require additional metadata
    //                       about the returned table (offset to first RvdLogLsnEntry) to be carried in cp records.

private:
    RvdLogLsnEntryTracker();

    __inline std::uint32_t
    ComputeTotalRecordSizeOnDisk(std::uint32_t HeaderAndMetaDataSize, std::uint32_t IoBufferSize)
    {
        HeaderAndMetaDataSize = RvdDiskLogConstants::RoundUpToBlockBoundary(HeaderAndMetaDataSize);
        KAssert(((IoBufferSize + HeaderAndMetaDataSize) % RvdDiskLogConstants::BlockSize) == 0);

        return IoBufferSize + HeaderAndMetaDataSize;
    }

    __inline void
    UnsafeAddRecord(
        RvdLogLsnEntry& Entry,
        RvdLogLsn Lsn,
        std::uint32_t HeaderAndMetaDataSize,
        std::uint32_t IoBufferSize)
    {
        Entry.Lsn = Lsn;
        Entry.IoBufferSize = IoBufferSize;
        Entry.HeaderAndMetaDataSize = HeaderAndMetaDataSize;
        _NumberOfEntires++;
        _TotalSize += ComputeTotalRecordSizeOnDisk(HeaderAndMetaDataSize, IoBufferSize);
    }

    ktl::StatusCode
    UnsafeAllocateRvdLogLsnEntryBlock(RvdLogLsnEntryBlock*& Result);


private:
    std::mutex                       _ThisLock;
    KAllocator&                     _Allocator;
    KNodeList<RvdLogLsnEntryBlock>  _Blocks;                // Lowest LSNs at Head; highest at Tail
    std::uint32_t                           _HeadBlockFirstEntryIx;
    std::uint32_t                           _TailBlockLastEntryIx;
    std::uint32_t                           _NumberOfEntires;
    std::uint64_t                       _TotalSize;
    RvdLogLsn                       _LowestLsn;
    RvdLogLsn                       _HighestLsn;
    RvdLogLsnEntryBlock*            _ReservedBlock;
};

//** RvdAsnIndex
class RvdAsnIndexEntry : public KShared<RvdAsnIndexEntry>
{
    K_FORCE_SHARED(RvdAsnIndexEntry);

public:
    static std::int32_t
    Comparator(RvdAsnIndexEntry& Left, RvdAsnIndexEntry& Right);

    static std::uint32_t
    GetLinksOffset();

    RvdAsnIndexEntry(RvdLogAsn Asn, std::uint64_t Version, std::uint32_t IoBufferSize);
    RvdAsnIndexEntry(
        RvdLogAsn Asn,
        std::uint64_t Version,
        std::uint32_t IoBufferSize,
        RvdLogStream::RecordDisposition Disposition,
        RvdLogLsn Lsn);

    __inline RvdLogAsn const    GetAsn()            { return _MappingEntry.RecordAsn; }
    __inline RvdLogLsn const    GetLsn()            { return _MappingEntry.RecordLsn; }
    __inline std::uint64_t const    GetVersion()        { return _MappingEntry.RecordAsnVersion; }
    __inline RvdLogStream::RecordDisposition
                                GetDisposition()    { return _Disposition; }
    __inline std::uint32_t              GetIoBufferSizeHint()
                                                    { return _MappingEntry.IoBufferSizeHint; }
    __inline std::uint8_t            IsIndexedByAsn()    { return _AsnIndexEntryLinks.IsInserted(); }
    __inline void               SetLowestLsnOfHigherASNs(RvdLogLsn Value)   { _LowestLsnOfHigherASNs = Value; }
    __inline RvdLogLsn          GetLowestLsnOfHigherASNs()                  { return _LowestLsnOfHigherASNs; }

#if DBG
    std::uint64_t          DebugContext;
#endif

public:
    class SavedState
    {
    public:

        SavedState();

        _inline RvdLogStream::RecordDisposition
        GetDisposition()
        {
            return _Disposition;
        }

        _inline
        AsnLsnMappingEntry&
        GetMappingEntry()
        {
            return _MappingEntry;
        }

        _inline
        RvdLogLsn
        GetLowestLsnOfHigherASNs()
        {
            return _LowestLsnOfHigherASNs;
        }

    private:
        friend class RvdAsnIndexEntry;
        RvdLogStream::RecordDisposition _Disposition;
        AsnLsnMappingEntry              _MappingEntry;
        RvdLogLsn                       _LowestLsnOfHigherASNs;
    };

private:
    friend class RvdAsnIndex;

    __inline void SetAsn(RvdLogAsn Asn)            { _MappingEntry.RecordAsn = Asn; }

    void
    Save(SavedState& To);

    void
    Restore(SavedState& From);

private:
    KTableEntry                     _AsnIndexEntryLinks;
    RvdLogStream::RecordDisposition _Disposition;
    AsnLsnMappingEntry              _MappingEntry;
    RvdLogLsn                       _LowestLsnOfHigherASNs;
};

class RvdAsnIndex : public KObject<RvdAsnIndex>
{
public:
    RvdAsnIndex(KAllocator& Allocator);
    ~RvdAsnIndex();

    void
    Clear();

    //  Either add a new RvdAsnIndexEntry or update an existing entry with a newer version
    //
    //  Parameters:
    //      IndexEntry          - New Entry to be added if no current entry OR information to update an existing
    //                            entry. If IndexEntry is used (added), it is add ref'd
    //
    //      ResultIndexEntry    - Receives the results of the operation:
    //                                  nullptr     - duplicate entry - status of STATUS_OBJECT_NAME_COLLISION returned.
    //                                  ~nullptr    - Either the address of RvdAsnIndexEntry iif a new entry was added
    //                                                OR the address of the existing (and updated) RvdAsnIndexEntry. If
    //                                                IndexEntry is used (ResultIndexEntry == IndexEntry), ownership of
    //                                                the memory backing IndexEntry is transfered from the caller.
    //      PreviousIndexEntryWasStored - Set TRUE on exit iif the a newer version was updated; FALSE if a new version was added
    //
    //      PreviousIndexEntryValue - Has a copy of the previous value iif PreviousIndexEntryWasStored is returned TRUE
    //
    //      DuplicateRecordAsnVersion - Returns version number of the duplicate record ASN
    //
    //  Returns:
    //      STATUS_SUCCESS               - Entry was added or updated - see ResultIndexEntry
    //      STATUS_OBJECT_NAME_COLLISION - Duplicate or attempt to update with an old version
    //
    ktl::StatusCode
    AddOrUpdate(
        RvdAsnIndexEntry::SPtr& IndexEntry,
        RvdAsnIndexEntry::SPtr& ResultIndexEntry,
        RvdAsnIndexEntry::SavedState& PreviousIndexEntryValue,
        std::uint8_t& PreviousIndexEntryWasStored,
        std::uint64_t& DuplicateRecordAsnVersion);

    //  Restore an RvdAsnIndexEntry to the supplied previous state
    //
    //  Parameters:
    //      IndexEntry          - Entry to be restored
    //
    //      ForVersion          - Only to the restoration if IndexEntry's version is this value
    //
    //      EntryStateToRestore - Value to be restored.
    //
    void
    Restore(
        RvdAsnIndexEntry::SPtr& IndexEntry,
        std::uint64_t ForVersion,
        RvdAsnIndexEntry::SavedState& EntryStateToRestore);

    //*
    // Retrieve the smallest LowestLsnOfHigherASNs value from all of the records
    //
    RvdLogLsn
        GetLowestLsnOfHigherASNs(RvdLogLsn HighestKnownLsn);

    //*
    // Remove IndexEntry from _Table iif ForVersion matches IndexEntry current version
    //
    void
        TryRemove(
        RvdAsnIndexEntry::SPtr& IndexEntry,
        std::uint64_t ForVersion);

    //*
    // Remove IndexEntry from _Table iif ForVersion matches IndexEntry current version
    //
    ktl::StatusCode
        TryRemoveForDelete(
        RvdLogAsn Asn,
        std::uint64_t ForVersion,
        RvdLogLsn& TruncatableLsn);

    //*
    //  Returns:    TRUE iif the RvdAsnIndexEntry is for the supplied version - ForVersion. If TRUE, the Disposition
    //              has been updated to NewDisposition.
    std::uint8_t
    UpdateDisposition(
        RvdAsnIndexEntry::SPtr& IndexEntry,
        std::uint64_t ForVersion,
        RvdLogStream::RecordDisposition NewDisposition);

    //*
    //  Returns:    TRUE iif the RvdAsnIndexEntry is for the supplied version - ForVersion. If TRUE, the Disposition and
    //              Lsn have been updated to NewDisposition and NewLsn.
    std::uint8_t
    UpdateLsnAndDisposition(
        RvdAsnIndexEntry::SPtr& IndexEntry,
        std::uint64_t ForVersion,
        RvdLogStream::RecordDisposition NewDisposition,
        RvdLogLsn NewLsn);

    //* Truncate all RvdAsnIndexEntrys up to (but not including) UpToAsn. Return the highest truncated
    //  LSN. If all RvdAsnIndexEntry are truncated and HighestKnownLsn is higher than any of those
    //  truncated entries, return HighestKnownLsn
    //
    RvdLogLsn
    Truncate(RvdLogAsn UpToAsn, RvdLogLsn HighestKnownLsn);

    //* This routine returns a copy of all AsnLsnMappingEntry(s) into a supplied KIoBuffer in a segmented
    //  fashion; extending that KIoBuffer as needed. Each segment will be the same size (SegmentSize) and
    //  will have a preamble (skipped) of PreableSize at the start of all but the first segment - it is
    //  assumed that the caller will consider any first preamble needs in the initial IoBufferOffset
    //  passed. Only record metadata w/Dispositions of Pending or Persisted are returned.
    //
    //  NOTE: Entries will not be split across a segment boundary - unused space
    //
    //  Arguments:
    //      SegmentSize     - Size that limits the number of entries before PreableSize bytes are skipped.
    //      PreambleSize    - Number of bytes to skip at the front of each segment (except for the first).
    //      IoBuffer        - KIoBuffer - Contents below initial IoBufferOffset value are not disturbed. On
    //                                    return IoBuffer has NumberOfEntries copied in the specified
    //                                    segmented format: [IoBufferOffset][Entries][pad][[Preabmle][Entries][pad]]...
    //      IoBufferOffset  - Logical starting point in IoBuffer that the first AsnLsnMappingEntry will be stored.
    //      NumberOfEntries - Returns the number of LSN entries copied into IoBuffer.
    //      TotalSegments   - Returns the total number of segments that AsnLsnMappingEntry were stored in.
    //
    //  Return Value:
    //      STATUS_SUCCESS  - Worked; else not
    //
    ktl::StatusCode
    GetAllEntriesIntoIoBuffer(
        KAllocator&        Allocator,
        std::uint32_t              SegmentSize,
        std::uint32_t              PreambleSize,
        KIoBuffer&      IoBuffer,
        std::uint32_t&          IoBufferOffset,
        std::uint32_t&            NumberOfEntries,
        std::uint32_t&            TotalSegments);

    //* This routine returns a range of RvdAsnIndexEntrys into a supplied KArray<RvdLogStream::RecordMetadata>
    //
    //  Arguments:
    //      LowestAsn - Supplies the lowest Asn of the record metadata to be returned.
    //
    //      HighestAsn - Supplies the highest Asn of the record metadata to be returned.
    //
    //      ResultsArray - Supplies the KArray<RecordMetadata> that the results of this
    //                     method will be returned.
    //
    //  Return Value:
    //      STATUS_SUCCESS  - Worked; else not
    //
    ktl::StatusCode
    GetEntries(
        RvdLogAsn LowestAsn,
        RvdLogAsn HighestAsn,
        KArray<RvdLogStream::RecordMetadata>& ResultsArray);

    void
    GetAsnRange(RvdLogAsn& LowestAsn, RvdLogAsn& HighestAsn, RvdLogAsn& HighestAsnObserved);

    void
    GetAsnInformation(
        RvdLogAsn                          Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetPreviousAsnInformation(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetNextAsnInformation(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetNextAsnInformationFromNearest(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetPreviousAsnInformationFromNearest(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetContainingAsnInformation(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetNextFromSpecificAsnInformation(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    void
    GetPreviousFromSpecificAsnInformation(
        RvdLogAsn&                      Asn,
        std::uint64_t&                        Version,
        RvdLogStream::RecordDisposition&  RecordDisposition,
        RvdLogLsn&                        CurrentLsn,
        std::uint32_t&                            IoBufferSizeHint);

    std::uint8_t
    CheckForRecordsWithHigherVersion(
        RvdLogAsn Asn,
        std::uint64_t Version,
        std::uint64_t& HigherVersion);

    RvdAsnIndexEntry::SPtr
    UnsafeFirst();

    RvdAsnIndexEntry::SPtr
    UnsafeLast();

    RvdAsnIndexEntry::SPtr
    UnsafeNext(RvdAsnIndexEntry::SPtr& Current);

    RvdAsnIndexEntry::SPtr
    UnsafePrev(RvdAsnIndexEntry::SPtr& Current);

    std::uint32_t _inline
    GetNumberOfEntries()
    {
        return _Table.Count();
    }

    ktl::StatusCode
    Load( RvdAsnIndex& Src);

    std::uint8_t
    Validate();

private:
    //
    // Updates IndexEntry's _LowestLsnOfHigherASNs.
    //
    // The update will either capture IndexEntry's assigned LSN is there are no higher RvdAsnIndexEntrys,
    // OR it will be set to the next higher RvdAsnIndexEntry's _LowestLsnOfHigherASN. This latter condition
    // arises because log stream writes can be issued (or at least be processed) out of ASN order and as
    // such the ASN order of the written records can't be assumed to match the ordering from an LSN spatial
    // assignment point of view.
    void
    UnsafeUpdateLowestLsnOfHigherASNs(RvdAsnIndexEntry& IndexEntry);

    ktl::StatusCode
    UnsafeAddOrUpdate(
        RvdAsnIndexEntry::SPtr& IndexEntry,
        RvdAsnIndexEntry::SPtr& ResultIndexEntry,
        RvdAsnIndexEntry::SavedState& PreviousIndexEntryValue,
        std::uint8_t& PreviousIndexEntryWasStored,
        std::uint64_t& DuplicateRecordAsnVersion);

    _inline void
    UnsafeAccountForNewItem(RvdLogStream::RecordDisposition Disposition)
    {
        _CountsOfDispositions[Disposition]++;
        KAssert((_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count());
    }

    _inline void
    UnsafeAccountForRemovedItem(RvdLogStream::RecordDisposition Disposition)
    {
        _CountsOfDispositions[Disposition]--;
        KAssert((_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count());
    }

    _inline void
    UnsafeAccountForChangedDisposition(
        RvdLogStream::RecordDisposition OldDisposition,
        RvdLogStream::RecordDisposition NewDisposition)
    {
        _CountsOfDispositions[OldDisposition]--;
        _CountsOfDispositions[NewDisposition]++;
        KAssert((_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count());
    }

    static _inline std::uint8_t
    UnsafeIsAllocatedLsnDisposition(RvdLogStream::RecordDisposition Disposition)
    {
        return (Disposition == RvdLogStream::RecordDisposition::eDispositionPending) ||
               (Disposition == RvdLogStream::RecordDisposition::eDispositionPersisted);
    }

private:
    std::mutex                       _ThisLock;
    KNodeTable<RvdAsnIndexEntry>    _Table;
    RvdAsnIndexEntry::SPtr          _LookupKey;



    // State to track count of types of RecordDispositions. A count Pending + Persisted (vs. None) is all that's needed.
    // This is being done this way for perf and simplicity.
    static_assert(
        ((RvdLogStream::RecordDisposition::eDispositionNone > RvdLogStream::RecordDisposition::eDispositionPending)  &&
         (RvdLogStream::RecordDisposition::eDispositionNone > RvdLogStream::RecordDisposition::eDispositionPersisted) &&
         (RvdLogStream::RecordDisposition::eDispositionNone > 0)),
         "Relative RvdLogStream::RecordDisposition values incorrect");

    std::uint32_t                           _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone + 1];
};

//** RvdLogManager implementation class
class RvdLogManagerImp : public RvdLogManager
{
    K_FORCE_SHARED(RvdLogManagerImp);

public:
    ktl::StatusCode
    Activate(
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    void
    Deactivate();

    ktl::StatusCode
    CreateAsyncEnumerateLogsContext(AsyncEnumerateLogs::SPtr& Context);
    
    ktl::StatusCode
    CreateAsyncCreateLogContext(AsyncCreateLog::SPtr& Context);

    ktl::StatusCode
    CreateAsyncOpenLogContext(AsyncOpenLog::SPtr& Context);

    ktl::StatusCode
    CreateAsyncQueryLogIdContext(AsyncQueryLogId::SPtr& Context);

    ktl::StatusCode
    CreateAsyncDeleteLogContext(AsyncDeleteLog::SPtr& Context);

    ktl::StatusCode
    RegisterVerificationCallback(
        const RvdLogStreamType& LogStreamType,
        VerificationCallback Callback);

    VerificationCallback
    UnRegisterVerificationCallback(const RvdLogStreamType& LogStreamType);

    VerificationCallback
    QueryVerificationCallback(const RvdLogStreamType& LogStreamType);

    // forward define strongly typed DiskLog derivation of RvdLog
    class RvdOnDiskLog;

private:
    // Forward define private async operation implementations
    class AsyncOpenLogImp;
    class AsyncQueryLogIdImp;
    class AsyncEnumerateLogsImp;
    class AsyncCreateLogImp;
    class AsyncDeleteLogImp;
    class DiskRecoveryOp;

    // Friendly relations
    friend ktl::StatusCode RvdLogManager::Create(
        std::uint32_t AllocationTag,
        KAllocator& Allocator,
        RvdLogManager::SPtr& Result);

    RvdLogManagerImp(std::uint32_t MaxNumberOfLogsHint);

    void
    OnStart();

    void
    OnCancel();

    std::uint8_t __inline
    TryAcquireActivity();

    void __inline
    ReleaseActivity();

    ktl::StatusCode
    FindOrCreateLog(
        std::uint8_t const MustCreate,
        KGuid& DiskId,
        RvdLogId& LogId,
        std::wstring_view OptionalLoggerPath,
        KSharedPtr<RvdOnDiskLog>& ResultRvdLog);

    ktl::StatusCode                // Returns STATUS_PENDING iif async recovery is taking place
    TryDiskRecovery(
        KGuid DiskId,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    void
    DiskLogDestructed();

    enum ActiveState : std::uint32_t
    {
        Inactive,
        Active,
        Deactivating
    };

    // RvdOnDiskLog weak ref index entry
    typedef KSharedPtr<KWeakRef<RvdOnDiskLog>> DiskLogWRef;
    struct KeyedDiskLogWRef
    {
        RvdLogId Key;
        DiskLogWRef WRef;
    };

private:
    // This count control the overall life time of an RvdLogManagerImp. It MUST be 0 when Activate() is called;
    // Activate() increments it to reflect there is a activity - the instance being active. Deactivate causes
    // this value to be decremented. Any operations being performed on a RvdLogManagerImp will cause this value
    // to be incremented by one for the duration of the activity. All RvdLog making reference to an RvdLogManagerImp
    // also are reflected in this count; which is decremented when such and RvdLog instance destructs. At any point
    // when this value is dec'd to zero, Complete() is called.
    std::atomic<std::int32_t>                       _ActivityCount;
    std::atomic<std::uint8_t>                    _IsActive;

    std::mutex                          _Lock;      // Protects:
        std::vector<KeyedDiskLogWRef>                _OnDiskLogObjectArray;
        struct StreamTypeHash
        {
            size_t operator()(GUID const& id) const { return K_DefaultHashFunction(id); }
        };
        std::unordered_map<GUID, VerificationCallback, StreamTypeHash> _callbacks;
};

std::uint8_t __inline
RvdLogManagerImp::TryAcquireActivity()
//
// Try and acquire the right to use this instance. Once _ActivityCount reaches zero, no
// such right will be granted as the instance is in a deactivating state.
//
// Returns: FALSE - iif _ActivityCount has been latched at zero - only another Activate()
//                  will allow TRUE to be returned beyond that point.
//          TRUE  - _ActivityCount has been incremented safely and zero was not touched
{
    auto value = _ActivityCount.load();
    while (value > 0 && _IsActive)
    {
        std::int32_t newValue = value + 1;
        if (_ActivityCount.compare_exchange_strong(value, newValue))
        {
            // We did a safe interlocked inc of _ActivityCount
            return true;
        }
    }

    return false;
}

void __inline
RvdLogManagerImp::ReleaseActivity()
//
// Release the right of usage acquired via TryAcquireActivity().
//
// Completes operation cycle when _ActivityCount goes to zero.
//
{
    KAssert(_ActivityCount > 0);
    if (--_ActivityCount == 0)
    {
        // API is locked and there is no other activity in this instance - complete the
        // operation cycle started with Activate()
        KInvariant(Complete(ktl::status::success));
    }
}


//** Class to contain a snapshot the entire metadata state for a Log; used in unit tests.
//   Generated by LogValidator and RvdLogManagerImp::RvdOnDiskLog classes.

class LogState : public KObject<LogState>, public KShared<LogState>
{
    K_FORCE_SHARED(LogState);

public:
    static ktl::StatusCode
    Create(std::uint32_t AllocationTag, KAllocator& Allocator, LogState::SPtr& Result);

    class StreamDescriptor
    {
    public:
        RvdLogStreamInformation     _Info;
        RvdAsnIndex*                _AsnIndex;
        RvdLogLsnEntryTracker*      _LsnIndex;
        RvdLogAsn                   _TruncationPoint;

    public:
        StreamDescriptor()
            :   _AsnIndex(nullptr),
                _LsnIndex(nullptr)
        {}

        StreamDescriptor(const StreamDescriptor&) = delete;
        StreamDescriptor& operator=(const StreamDescriptor&) = delete;

        ~StreamDescriptor()
        {
            // _Info is not deleted because it references _StreamInfos
            _delete(_AsnIndex);
            _delete(_LsnIndex);
        }
    };

public:
    RvdLogConfig                _Config;
    std::uint32_t                       _LogSignature[RvdDiskLogConstants::SignatureULongs];
    static const std::uint32_t          LogSignatureSize = RvdDiskLogConstants::SignatureULongs * sizeof(std::uint32_t);
    std::uint64_t                   _LogFileSize;
    std::uint64_t                   _LogFileLsnSpace;           // total available LSN-space within _LogFileSize
    std::uint64_t                   _MaxCheckPointLogRecordSize;
    std::uint64_t                   _LogFileFreeSpace;          // Current available free space in the LOG

    RvdLogLsn                   _LowestLsn;                 // All physical space mapped below this may be reclaimed
    RvdLogLsn                   _NextLsnToWrite;            // aka HighestLsn; active space = [_LowestLsn, _NextLsnToWrite)
    RvdLogLsn                   _HighestCompletedLsn;       // _HighestCompletedLsn < _NextLsnToWrite
    RvdLogLsn                   _HighestCheckpointLsn;

    std::uint32_t                       _NumberOfStreams;
    std::vector<StreamDescriptor>    _StreamDescs;
    wchar_t                       _CreationDirectory[RvdDiskLogConstants::MaxCreationPathSize];
    wchar_t                       _LogType[RvdLogManager::AsyncCreateLog::MaxLogTypeLength];
};


//** RvdLogStreamImp class
class RvdLogStreamImp : public RvdLogStream, public KWeakRefType<RvdLogStreamImp>
{
    K_FORCE_SHARED(RvdLogStreamImp);

public:
    std::int64_t
    QueryLogStreamUsage() override ;

    void
    QueryLogStreamType(RvdLogStreamType& LogStreamType) override;

    void
    QueryLogStreamId(RvdLogStreamId& LogStreamId) override;

    ktl::StatusCode
    QueryRecordRange(
        RvdLogAsn* const LowestAsn,
        RvdLogAsn* const HighestAsn,
        RvdLogAsn* const LogTruncationAsn) override;

    std::uint64_t
    QueryCurrentReservation() override
    {
        return _ReservationHeld;
    }

    ktl::StatusCode
    CreateAsyncWriteContext(RvdLogStream::AsyncWriteContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncReadContext(RvdLogStream::AsyncReadContext::SPtr& Context) override;

    ktl::StatusCode
    CreateUpdateReservationContext(RvdLogStream::AsyncReservationContext::SPtr& Context) override;

    ktl::StatusCode
    QueryRecord(
        RvdLogAsn RecordAsn,
        std::uint64_t* const Version,
        RecordDisposition* const Disposition,
        std::uint32_t* const IoBufferSize,
        std::uint64_t* const DebugInfo1) override;

    ktl::StatusCode
    QueryRecord(
        RvdLogAsn& RecordAsn,
        RvdLogStream::AsyncReadContext::ReadType Type,
        std::uint64_t* const Version,
        RecordDisposition* const Disposition,
        std::uint32_t* const IoBufferSize,
        std::uint64_t* const DebugInfo1) override;

    ktl::StatusCode
    QueryRecords(
        RvdLogAsn LowestAsn,
        RvdLogAsn HighestAsn,
        KArray<RecordMetadata>& ResultsArray) override;

    ktl::StatusCode
    DeleteRecord(
        RvdLogAsn RecordAsn,
        std::uint64_t Version) override;

    void
    Truncate(RvdLogAsn TruncationPoint, RvdLogAsn PreferredTruncationPoint) override;

    void
    TruncateBelowVersion(RvdLogAsn TruncationPoint, std::uint64_t Version) override;

    ktl::StatusCode
    SetTruncationCompletionEvent(KAsyncEvent* const EventToSignal) override;
        
    //** Test support API

#define GetRvdLogStreamActivityId() ((KActivityId)_LogStreamDescriptor.Info.LogStreamId.Get().Data1)
                
    void
    GetPhysicalExtent(RvdLogLsn& Lowest, RvdLogLsn& Highest);

    LogStreamDescriptor&
    UnsafeGetLogStreamDescriptor()
    {
        return _LogStreamDescriptor;
    }

    //** API supporting RvdLogManagerImp::RvdOnDiskLog
    RvdLogStreamImp(
        RvdLogManagerImp::RvdOnDiskLog& Log,
        LogStreamDescriptor& StreamDesc,
        std::uint32_t UniqueInstanceId);

    LogStreamDescriptor& GetLogStreamDescriptor() { return _LogStreamDescriptor; };

    // Forward define the private imp classes for RvdLogStream::AsyncWriteContext
    // and RvdLogStream::AsyncReadContext abstractions
    class AsyncWriteStream;
    class AsyncReadStream;
    class AsyncReserveStream;

    typedef KDelegate<void()> StreamDestructionCallback;

    void
    SetStreamDestructionCallback(const StreamDestructionCallback& Callback)
    {
        if (Callback)
        {
            KAssert(!_DestructionCallback);
        }

        _DestructionCallback = Callback;
    }

private:

    void
        InitiateTruncationWrite(
        );

    void
    OnTruncationComplete(
        KAsyncContextBase* const Parent,
        KAsyncContextBase&       CompletingSubOp);

private:
    // BUG, richhas, xxxxx, revisit what state needs to be carried here - e.g. does _StreamId need to be here given
    //                      _StreamInfo is here? Fix this once the deletion logic/approach is reworked.
    KSharedPtr<RvdLogManagerImp::RvdOnDiskLog>  _Log;
    LogStreamDescriptor&                        _LogStreamDescriptor;
    std::uint32_t const                                 _ThisInstanceId;
    StreamDestructionCallback                   _DestructionCallback;   // !null means there is a pending delete or create
                                                                        // to be continued by the dtor - _State MUST == Deleted
    std::uint64_t                                   _ReservationHeld;
    KSharedPtr<AsyncWriteStream>                _AutoCloseReserveOp;

    KAsyncContextBase::CompletionCallback       _TruncationCompletion;
    std::mutex                                   _ThisLock;
    KAsyncEvent*                                _TruncationCompletionEvent;
};

//** LogStreamDescriptor - all streams carried within a log are represented by an
//   instance of this class - no matter if that stream is open for access by the
//   log user or not.
class LogStreamDescriptor : public KObject<LogStreamDescriptor>
{
public:
    KListEntry                  Links;
    KAsyncLock                  OpenCloseDeleteLock;
    // BUG, richhas, xxxxx, consider only tracking Deleting here and move the opened indication
    //                      into the underlying RvdLogStreamImp. Background thinking: if Deleting
    //                      is indicated here, that is a one way state in that the Stream marked
    //                      as such WILL be deleted at some point from _Streams and all open/create
    //                      /delete ops finding such a mark will fail. This means that an Opened
    //                      indication will be carried in the related RvdLogStreamImp and that will
    //                      protected by the OpenCloseDeleteLock here.
    //                          - Pull SerialNumber
    //                          - Pull StreamClosed()
    //
    enum OpenState
    {
        Closed,
        Opened,
        Deleting
    };

    OpenState                       State;
    std::uint32_t                           SerialNumber;       // Incremented everytime a new StreamImp
                                                        // is created for a given Stream obj
    RvdLogStreamInformation&        Info;
    RvdAsnIndex                     AsnIndex;
    RvdLogLsnEntryTracker           LsnIndex;
    StreamWRef                      WRef;               // WeakRef to (optional) API stream component if this stream is
                                                        // in use by a user

    KSharedPtr<RvdLogStreamImp::AsyncWriteStream> CheckPointRecordWriteOp;      // Each Stream can have 1 outstanding CP write op

    std::atomic<std::int32_t>                   StreamTruncateWriteOpsRequested;            // > 0 means StreamTruncateWriteOp is active
        KSharedPtr<RvdLogStreamImp::AsyncWriteStream> StreamTruncateWriteOp;    // Each Stream can have 1 outstanding truncate op

    // Logical Stream Level Asn and Lsn Cursors - NOTE: Physical Log file stream related limits are carried in Info and are
    // tightly maintained by the physical stream write path logic - see RvdLofStreamImp::AsyncWriteStream
    RvdLogAsn                       MaxAsnWritten;
    RvdLogAsn                       TruncationPoint;
    RvdLogLsn                       HighestLsn;
    RvdLogLsn                       LastCheckPointLsn;
    RvdLogLsn                       LsnTruncationPointForStream;

    KInstrumentedComponent::SPtr    _InstrumentedComponent; 
public:
    LogStreamDescriptor(KAllocator& Allocator, RvdLogStreamInformation& StreamInfo);

    ktl::StatusCode
    BuildStreamCheckPointRecordTables(
        KAllocator& Allocator,
        KIoBuffer& RecordBuffer,
        RvdLogConfig& Config,
        std::uint32_t& SizeWrittenInRecordBuffer);

    std::uint8_t
    Truncate(RvdLogAsn UpToAsn);    // returns TRUE if UpToAsn caused LsnTruncationPointForStream to advance

    void
    GetAsnRange(RvdLogAsn& LowestAsn, RvdLogAsn& HighestAsn);

private:
    LogStreamDescriptor();
};


//** Disk-based Log derivation of the RvdLog abstraction
class RvdLogManagerImp::RvdOnDiskLog : public RvdLog, public KWeakRefType<RvdOnDiskLog>
{
    K_FORCE_SHARED(RvdOnDiskLog);

public:
    //
    // This is the size that is used for the readahead cache in
    // KBlockDevice. Any reads less than this size will read this size
    // and cache the whole block in case a subsequent read is done.
    // Setting to 0 disables any readahead behavior
    //
    static const std::uint32_t ReadAheadSize = 0;

    const wchar_t* LogContainerText = L"LogContainer";

    ktl::StatusCode
    QueryLogType(std::wstring& LogType);

    void
    QueryLogId(KGuid& DiskId, RvdLogId& LogId);

    void
    QuerySpaceInformation(std::uint64_t* const TotalSpace, std::uint64_t* const FreeSpace);

    std::uint64_t QueryReservedSpace() override ;

    void
    QueryCacheSize(std::int64_t* const ReadCacheSizeLimit, std::int64_t* const ReadCacheUsage);

    std::uint64_t
    QueryCurrentReservation() override
    {
        return _LogFileReservedSpace;
    }

    std::uint32_t
    QueryMaxAllowedStreams() override
    {
        return _Config.GetMaxNumberOfStreams();
    }

    std::uint32_t
    QueryMaxRecordSize() override
    {
        return _Config.GetMaxRecordSize();
    }

    std::uint32_t
    QueryMaxUserRecordSize() override
    {
        return _Config.GetMaxUserMetadataSize();
    }

    std::uint32_t
    QueryUserRecordSystemMetadataOverhead() override
    {
        return sizeof(RvdLogUserRecordHeader);
    }

    void
    QueryLsnRangeInformation(
        std::int64_t& LowestLsn,
        std::int64_t& HighestLsn,
        RvdLogStreamId& LowestLsnStreamId
        ) override ;
    
    void
    SetCacheSize(std::int64_t CacheSizeLimit);

    ktl::StatusCode
    CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context);

    ktl::StatusCode
    CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context);

    ktl::StatusCode
    CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context);

    ktl::StatusCode
    UnsafeSnapLogState(LogState::SPtr& Result, std::uint32_t const AllocationTag, KAllocator& Allocator);

    ktl::StatusCode
    PopulateLogState(LogState::SPtr& State);

    //** Test support API
    std::uint8_t
    IsStreamIdValid(RvdLogStreamId StreamId);

    std::uint8_t
    GetStreamState(
        RvdLogStreamId StreamId,
        std::uint8_t * const IsOpen = nullptr,
        std::uint8_t * const IsClosed = nullptr,
        std::uint8_t * const IsDeleted = nullptr);

    std::uint8_t
    IsLogFlushed();

    void
    GetPhysicalExtent(std::int64_t& Lowest, std::int64_t& NextLsn);

    std::uint64_t
    GetAvailableLsnSpace()
    {
        return _LogFileLsnSpace;
    }

    std::uint64_t
    RemainingLsnSpaceToEOF();

    std::uint32_t
    GetNumberOfStreams();

    std::uint32_t
    GetStreams(std::uint32_t MaxResults, RvdLogStreamId* Streams);

    std::uint64_t
    GetQuotaGateState();

    KBlockDevice::SPtr
    GetBlockDevice()
    {
        return _BlockDevice;
    }

    void
    SetBlockDevice(KBlockDevice& BlockDevice)
    {
        _BlockDevice = &BlockDevice;
    }

    RvdLogConfig&
    GetConfig()
    {
        return _Config;
    }

    //** API supporting RvdLogManagerImp
    class AsyncMountLog : public KAsyncContextBase
    {
        K_FORCE_SHARED(AsyncMountLog);

    public:
        AsyncMountLog(RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

        //
        // This method asynchronously mounts a log.
        //
        // Mounting a log involves building any neccessary in-memory data structures,
        // and running crash recovery. It should only be invoked by the owning RvdLogManager.
        //
        // Parameters:
        //  ParentAsyncContext  - Supplies an optional parent async context.
        //  CallbackPtr         - Supplies an optional callback delegate to be notified
        //                        when the physical log is mounted.
        //
        // Completion status:
        //  STATUS_SUCCESS                  - The operation completed successfully.
        //  STATUS_NOT_FOUND                - The speficied log does not exist.
        //  STATUS_CRC_ERROR                - The log file failed CRC verification.
        //  K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
        //  K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log id is incorrect
        //
        void
        StartMount(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart();

        void
        DoComplete(ktl::StatusCode Status);

        void
        GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& LockAttempted);

        void
        LogFileCheckCreationFlags(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        LogFileReadMasterBlock(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        LogFileOpenComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        RecoveryComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

    private:
        class Recovery;

    private:
        KIoBuffer::SPtr             _IoBuffer;
        RvdOnDiskLog::SPtr          _Owner;
        KSharedPtr<Recovery>        _RecoveryState;
    };

    ktl::StatusCode
    CreateAsyncMountLog(AsyncMountLog::SPtr& Context);

    class AsyncCreateLog : public KAsyncContextBase
    {
        K_FORCE_SHARED(AsyncCreateLog);

    public:
        AsyncCreateLog(RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

        // This method asynchronously creates and mounts a log.
        //
        // This involves creation of an empty log structure on disk, building any
        // neccessary in-memory data structures. It should only be invoked by the
        // owning RvdLogManager.
        //
        // Parameters:
        //  ParentAsyncContext  - Supplies an optional parent async context.
        //  CallbackPtr         - Supplies an optional callback delegate to be notified
        //                        when the physical log is mounted.
        //
        // Completion status:
        //  STATUS_SUCCESS      - The operation completed successfully.
        //  STATUS_NOT_FOUND    - The speficied log does not exist.
        //  STATUS_CRC_ERROR    - The log file failed CRC verification.
        //
        void
        StartCreateLog(
            RvdLogConfig& Config,
            std::wstring_view LogType,
            std::int64_t const LogSize,
            bool hasCustomPath,
            std::uint32_t CreationFlags,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart();

        void
        GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& LockAttempted);

        void
        DoComplete(ktl::StatusCode Status);

        void
        DoCompleteWithDelete(ktl::StatusCode Status);

        void
        LogDirCreateComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        OnLogDirCreateComplete();

        void
        LogFileCreateComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        HeaderWriteComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        TrailerWriteComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

        void
        LogFileDeleteComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

    private:
        RvdOnDiskLog::SPtr  _Owner;
        ktl::log::LogType _LogType;
        std::int64_t            _LogSize;
        RvdLogConfig        _ConfigParams;
        bool                _HasCustomPath;
        KIoBuffer::SPtr     _MasterBlkIoBuffer;
        ktl::StatusCode            _DoCompleteWithDeleteStatus;
        std::uint32_t               _CreationFlags;
    };

    ktl::StatusCode
    CreateAsyncCreateLog(AsyncCreateLog::SPtr& Context);

    class AsyncDeleteLog : public KAsyncContextBase
    {
        K_FORCE_SHARED(AsyncDeleteLog);

    public:
        AsyncDeleteLog(RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

        //
        // This method asynchronously deletes a log.
        //
        // Parameters:
        //  ParentAsyncContext  - Supplies an optional parent async context.
        //  CallbackPtr         - Supplies an optional callback delegate to be notified
        //                        when the physical log is mounted.
        //
        // Completion status:
        //  STATUS_SUCCESS      - The operation completed successfully.
        //  STATUS_NOT_FOUND    - The speficied log does not exist.
        //  K_STATUS_FILE_BUSY  - The log file is already opened.
        //
        void
        StartDelete(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart();

        void
        DoComplete(ktl::StatusCode Status);

        void
        GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& LockAttempted);

        void
        LogFileDeleteComplete(
            KAsyncContextBase* const Parent,
            KAsyncContextBase& CompletingSubOp);

    private:
        RvdOnDiskLog::SPtr          _Owner;
    };

    ktl::StatusCode
    CreateAsyncDeleteLog(AsyncDeleteLog::SPtr& Context);

    HRESULT
    SetShutdownEvent(KAsyncEvent* const EventToSignal) override;

    RvdOnDiskLog(
        RvdLogManagerImp* const LogManager,
        KGuid& DiskId,
        RvdLogId& LogId,
        std::wstring&& FullyQualifiedLogName);

private:
    friend class RvdLogStreamImp;

    // Private API supporting the friend Async*LogStreamContextImps:
    friend class AsyncCreateLogStreamContextImp;
    friend class AsyncOpenLogStreamContextImp;
    friend class AsyncDeleteLogStreamContextImp;

    ktl::StatusCode
    CompleteActivation(RvdLogConfig& Config);

    ktl::StatusCode
    FindOrCreateStream(
        std::uint8_t const MustCreate,
        const RvdLogStreamId& LogStreamId,
        const RvdLogStreamType& LogStreamType,
        KSharedPtr<RvdLogStreamImp>& ResultStream,
        LogStreamDescriptor*& ResultStreamDesc);

    std::uint32_t
    UnsafeAllocateStreamInfo();

    void
    UnsafeDeallocateStreamInfo(RvdLogStreamInformation& EntryToFree);

    ktl::StatusCode
    UnsafeAllocateLogStreamDescriptor(
        const RvdLogStreamId& LogStreamId,
        const RvdLogStreamType& LogStreamType,
        LogStreamDescriptor*& Result);

    std::uint32_t
    SnapSafeCopyOfStreamsTable(RvdLogStreamInformation* DestLocation);

    ktl::StatusCode
    StartDeleteStream(
        RvdLogStreamId& LogStreamId,
        KSharedPtr<RvdLogStreamImp>& ResultStreamSPtr,
        LogStreamDescriptor*& ResultStream);

    void
    FinishDeleteStream(LogStreamDescriptor* const LogStreamDescriptor);

    void
    StreamClosed(LogStreamDescriptor& LogStreamDescriptor, std::uint32_t StreamImpInstanceId);

    RvdLogLsn
    ComputeLowestUsedLsn();

    void
        ComputeUnusedFileRanges(
        std::uint64_t& FromRange1,
        std::uint64_t& ToRange1,
        std::uint64_t& FromRange2,
        std::uint64_t& ToRange2
        );

    ktl::StatusCode
    EnqueueStreamWriteOp(RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue);

    void
    IncomingStreamWriteDequeueCallback(
        KAsyncContextBase* const ParentAsync,
        KAsyncContextBase& CompletingSubOp);

    void
    SuspendIncomingStreamWriteDequeuing();

    void
    ResumeIncomingStreamWriteDequeuing();

    ktl::StatusCode
    EnqueueCompletedStreamWriteOp(RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue);

    std::uint8_t
    IsIncomingStreamWriteOpQueueDispatched()
    {
        return _IncomingStreamWriteOpQueueRefCount > 0;
    }

    void
    CompletingStreamWriteLsnOrderedGateCallback(
        KAsyncContextBase* const ParentAsync,
        KAsyncContextBase& CompletingSubOp);

    // LSN/File Space Related Utility Functions
    std::uint64_t
    ToFileAddress(RvdLogLsn Lsn)
    {
        return RvdLogRecordHeader::ToFileAddress(Lsn, _LogFileLsnSpace);
    }

    std::uint64_t
    ToFileAddress(
        RvdLogLsn Lsn,
        std::uint32_t const SizeToMap,
        std::uint32_t& FirstSegmentSize)
    //
    // Map an LSN and length (from that LSN) -> file offset and length of a first segment
    //
    // Parameters:
    //      Lsn         - Starting location in LSN-space
    //      SizeToMap   - Length of the LSN-space
    //
    // Returns:              - File Offset of a first segment of the LSN-space [Lsn, Lsn + SizeToMap)
    //      FirstSegmentSize - size of the returned File Offset of the first segment of the LSN-space [Lsn, Lsn + SizeToMap).
    //                         NOTE: if this value is < SizeToMap; then the file space is wrapped
    //
    //
    {
        return RvdLogRecordHeader::ToFileAddress(Lsn, _LogFileLsnSpace, SizeToMap, FirstSegmentSize);
    }

private:
    KSharedPtr<RvdLogManagerImp>    _LogManager;
    KGuid                           _DiskId;
    RvdLogId                        _LogId;
    std::wstring                    _FullyQualifiedLogName;
    std::uint32_t                           _CreationFlags;
    std::uint8_t                         _IsLogFailed;
    RvdLogConfig                    _Config;
    KAsyncEvent*                    _ShutdownEvent;
    wchar_t                           _LogType[RvdLogManager::AsyncCreateLog::MaxLogTypeLength];

    KAsyncLock                      _CreateOpenDeleteGate;      // Used to serialize all log open/close/del ops
    std::uint8_t                         _IsOpen;
        KBlockDevice::SPtr                  _BlockDevice;               // must be !nullptr if _IsOpen
        std::uint32_t                               _LogSignature[RvdDiskLogConstants::SignatureULongs];
        __declspec(align(8)) std::uint64_t      _LogFileSize;
        __declspec(align(8)) std::uint64_t      _LogFileLsnSpace;           // total available LSN-space within _LogFileSize
        std::uint64_t                           _LogFileMinFreeSpace;
        std::uint64_t                           _MaxCheckPointLogRecordSize;
        LogStreamDescriptor*                _CheckPointStream;

        KSharedPtr<RvdLogStreamImp::AsyncWriteStream>
                                            _PhysicalCheckPointWriteOp;   // Should only exist iif there is at least 1 user stream opened

    std::mutex                           _ThisLock;      // Protects:
        KNodeList<LogStreamDescriptor>  _Streams;       // BUG, richhas, xxxxx, consider a better data structure aimed at
                                                        //                      1000's of streams per log
                                                        // BUG, richhas, xxxxx, consider using KSharedNodeList
        std::vector<RvdLogStreamInformation> _LogStreamInfoArray;
        std::uint32_t                           _FreeLogStreamInfoCount;
        std::uint32_t                           _LastUsedLogStreamInfoIx;       // Only valid iif _FreeLogStreamInfoCount < MaxNumberOfStreams

    KBuffer::SPtr                       _EmptyBuffer;
    KIoBuffer::SPtr                     _EmptyIoBuffer;

    typedef KAsyncQueue<RvdLogStreamImp::AsyncWriteStream> AsyncWriteStreamQueue;
    typedef KAsyncOrderedGate<RvdLogStreamImp::AsyncWriteStream, RvdLogLsn> AsyncWriteStreamGate;

    KSharedPtr<KQuotaGate>                  _StreamWriteQuotaGate;

    KSharedPtr<AsyncWriteStreamQueue>       _IncomingStreamWriteOpQueue;
    // The following are protected by _IncomingStreamWriteOpQueue:
        __declspec(align(8)) std::uint64_t      _LogFileFreeSpace;          // Current available free space in the LOG
        __declspec(align(8)) std::uint64_t      _LogFileReservedSpace;      // Current reserve (against free space) in the LOG
        __declspec(align(8)) RvdLogLsn      _LowestLsn;                 // All physical space mapped below this may be reclaimed
        __declspec(align(8)) RvdLogLsn      _NextLsnToWrite;            // aka HighestLsn; active space = [_LowestLsn, _NextLsnToWrite)
                             std::atomic<std::int32_t>  _IncomingStreamWriteOpQueueRefCount;    // FALSE or > FALSE

    KSharedPtr<AsyncWriteStreamQueue::DequeueOperation> _IncomingStreamWriteDequeueOp;

    KSharedPtr<AsyncWriteStreamGate>        _CompletingStreamWriteLsnOrderedGate;
        // The following is protected by _CompletingStreamWriteLsnOrderedGate:
        __declspec(align(8)) RvdLogLsn      _HighestCompletedLsn;       // _HighestCompletedLsn < _NextLsnToWrite
        std::uint8_t                             _CompletingStreamWriteLsnOrderedGateDispatched;

    KAsyncContextBase::CompletionCallback   _CompletingStreamWriteLsnOrderedGateCallback;
    KAsyncContextBase::CompletionCallback   _IncomingStreamWriteDequeueCallback;

public:
    // State supporting debugging
    std::atomic<std::int32_t>                           _CountOfOutstandingWrites;
    std::uint8_t                                 _DebugDisableAutoCheckpointing;
    std::uint8_t                                 _DebugDisableTruncateCheckpointing;
    std::uint8_t                                 _DebugDisableAssertOnLogFull;
    std::uint8_t                                 _DebugDisableHighestCompletedLsnUpdates;
};


//** RvdLogStreamImp::AsyncWriteStream class.
//   This class is used for four different kinds of "writes" (really log mutation):
//      1) Normal user initiated LogStream writes
//      2) Generation of internal writes to the dedicated CheckPoint Stream,
//      3) Writes of logical checkpoint records into a user log stream,
//      4) Log truncation operations
//      5) Log reservations
//
// BUG, richhas, xxxxxx, todo: refactor this class once the QuotaGate
//                             has been put into place.
//
class RvdLogStreamImp::AsyncWriteStream : public RvdLogStream::AsyncWriteContext
{
    K_FORCE_SHARED(AsyncWriteStream);

public:
    //** UserWriteOp specific API
    void
    StartWrite(
        RvdLogAsn RecordAsn,
        std::uint64_t Version,
        const KBuffer::SPtr& MetaDataBuffer,
        const KIoBuffer::SPtr& IoBuffer,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartWrite(
        std::uint8_t LowPriorityIO,
        RvdLogAsn RecordAsn,
        std::uint64_t Version,
        const KBuffer::SPtr& MetaDataBuffer,
        const KIoBuffer::SPtr& IoBuffer,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartReservedWrite(
        std::uint64_t ReserveToUse,
        RvdLogAsn RecordAsn,
        std::uint64_t Version,
        const KBuffer::SPtr& MetaDataBuffer,
        const KIoBuffer::SPtr& IoBuffer,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartReservedWrite(
        std::uint64_t ReserveToUse,
        RvdLogAsn RecordAsn,
        std::uint64_t Version,
        const KBuffer::SPtr& MetaDataBuffer,
        const KIoBuffer::SPtr& IoBuffer,
        std::uint64_t& LogSize,
        std::uint64_t& LogSpaceRemaining,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
        StartReservedWrite(
        std::uint8_t LowPriorityIO,
        std::uint64_t ReserveToUse,
        RvdLogAsn RecordAsn,
        std::uint64_t Version,
        const KBuffer::SPtr& MetaDataBuffer,
        const KIoBuffer::SPtr& IoBuffer,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;


    void
    StartForcedCheckpointWrite(
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    //** TruncateWriteOp specific API
    void
    StartTruncation(
        std::uint8_t ForceTruncation,
        RvdLogLsn LsnTruncationPointForStream,
        RvdLogManagerImp::RvdOnDiskLog::SPtr& Log,             // This is passed because TruncateWriteOps don't keep
        KAsyncContextBase *const ParentAsyncContext,       // a sptr ref to its Log while its ts not an active operation.
        KAsyncContextBase::CompletionCallback CallbackPtr);

    //** UpdateReservationOp specific API
    void
    StartUpdateReservation(
        std::int64_t DeltaReserve,                                 // Amount to adjust the current reserve by
        KAsyncContextBase *const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    //** Methods required by KAsyncOrderedGate<>
    RvdLogLsn
    GetAsyncOrderedGateKey();

    RvdLogLsn
    GetNextAsyncOrderedGateKey();

    //** Test support methods
    std::uint8_t
    IoWrappedEOF()
    {
        return _WriteWrappedEOF;
    }

private:
    friend class RvdLogManagerImp::RvdOnDiskLog;
    friend class RvdLogStreamImp;
    friend class AsyncCreateLogStreamContextImp;
    friend class AsyncDeleteLogStreamContextImp;
    friend ktl::StatusCode RvdLogStreamImp::CreateAsyncWriteContext(RvdLogStream::AsyncWriteContext::SPtr&);

    //*** Extended API to support special write forms
    enum Type
    {
        UserWriteOp,
        LogicalCheckPointWriteOp,
        LogicalCheckPointSegmentWriteOp,
        PhysicalCheckPointWriteOp,
        TruncateWriteOp,
        UpdateReservationOp
    };

    //** UpdateReservationOp specific API
    static ktl::StatusCode CreateUpdateReservationAsyncWriteContext(
        KAllocator& Allocator,
        RvdLogStreamImp& Owner,
        KSharedPtr<AsyncWriteStream>& Context);

    static ktl::StatusCode CreateUpdateReservationAsyncWriteContext(
        KAllocator& Allocator,
        RvdLogManagerImp::RvdOnDiskLog& Log,
        LogStreamDescriptor& LogStreamDescriptor,
        KSharedPtr<AsyncWriteStream>& Context);

    void
    OnStartUpdateReservation();

    ktl::StatusCode
    OnContinueUpdateReservation();

    //** UserWriteOp specific API
    AsyncWriteStream(RvdLogStreamImp* const Owner);
    AsyncWriteStream(RvdLogManagerImp::RvdOnDiskLog& Log, LogStreamDescriptor& ForStreamDesc);

    void
    UserWriteOpCtorInit(RvdLogManagerImp::RvdOnDiskLog& Log);

    //** TruncateWriteOp specific API
    static ktl::StatusCode CreateTruncationAsyncWriteContext(
        KAllocator& Allocator,
        RvdLogManagerImp::RvdOnDiskLog& Log,
        LogStreamDescriptor& ForStreamDesc,
        KSharedPtr<AsyncWriteStream>& Context);

    //** PhysicalCheckPointWriteOp specific API
    static ktl::StatusCode CreateCheckpointStreamAsyncWriteContext(
        KAllocator& Allocator,
        RvdLogManagerImp::RvdOnDiskLog& Log,
        KSharedPtr<AsyncWriteStream>& Context);

    AsyncWriteStream(RvdLogManagerImp::RvdOnDiskLog& Log);

    void
    PrepareForPhysicalCheckPointWrite(
        RvdLogManagerImp::RvdOnDiskLog& Log,
        RvdLogLsn WriteAt,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn LastCheckPointStreamLsn,
        RvdLogLsn PreviousLsnInStream,
        std::uint64_t& ResultingLsnSpace,
        RvdLogLsn& HighestLsnGenerated);

    void
    CancelPrepareForPhysicalCheckPointWrite();

    void
    StartPhysicalCheckPointWrite(
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    //** LogicalCheckPointWriteOp specific API
    static ktl::StatusCode CreateCheckpointRecordAsyncWriteContext(
        KAllocator& Allocator,
        RvdLogManagerImp::RvdOnDiskLog& Log,
        LogStreamDescriptor& ForStreamDesc,
        KSharedPtr<AsyncWriteStream>& Context);

    ktl::StatusCode
    PrepareForCheckPointRecordWrite(
        RvdLogManagerImp::RvdOnDiskLog& Log,
        RvdLogLsn WriteAt,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn LastCheckPointStreamLsn,
        RvdLogLsn PreviousLsnInStream,
        std::uint32_t& ResultingLsnSpace,
        RvdLogLsn& HighestRecordLsnGenerated);

    void
    CancelPrepareForCheckPointRecordWrite();

    void
    StartCheckPointRecordWrite(
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    //** LogicalCheckPointSegmentWriteOp specific API
    static ktl::StatusCode CreateCheckpointAsyncSegmentWriteContext(
        KAllocator& Allocator,
        RvdLogManagerImp::RvdOnDiskLog& Log,
        LogStreamDescriptor& ForStreamDesc,
        KSharedPtr<AsyncWriteStream>& Context);

    void
    StartCheckPointRecordSegmentWrite(
        RvdLogManagerImp::RvdOnDiskLog& Log,
        RvdLogLsn WriteAt,
        KIoBuffer::SPtr BaseIoBuffer,
        std::uint32_t BaseIoBufferOffset,
        std::uint32_t SizeToWrite,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn LastCheckPointStreamLsn,
        RvdLogLsn PreviousLsnInStream,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

    //** Common imp methods
    AsyncWriteStream(
        RvdLogManagerImp::RvdOnDiskLog& Log,
        LogStreamDescriptor& StreamDesc,
        AsyncWriteStream::Type InstanceType);

    ktl::StatusCode
    CommonCtorInit(RvdLogManagerImp::RvdOnDiskLog& Log);

    void
    OnStart() override;

    void
    OnCompleted() override;

    void
    DoCommonComplete(ktl::StatusCode Status);

    void
    RelieveAsyncActivity();

    void
    QuantaAcquiredCompletion(KAsyncContextBase* const Parent, KAsyncContextBase& CompletingSubOp);

    ktl::StatusCode
    ContinueRecordWrite();

    ktl::StatusCode
    ComputePhysicalWritePlan(
        KIoBuffer& CompleteRecordBuffer,
        std::uint64_t& FirstSegmentFileOffset,
        std::uint64_t& SecondSegmentFileOffset);

    void
    LogFileWriteCompletion(KAsyncContextBase* const Parent, KAsyncContextBase& CompletingSubOp);

    ktl::StatusCode
    ContinueRecordWriteCompletion();

    void
    CommonRecordWriteCompletion();

    //** AsyncWriteStream::Type specific imp
    //*     UserWriteOp specific
    void
    OnStartUserRecordWrite();

    void
    OnCompletedUserRecordWrite();

    void
    DoUserRecordWriteComplete(ktl::StatusCode Status);

    void
    OnUserRecordWriteQuantaAcquired();

    ktl::StatusCode
    OnContinueUserRecordWrite();

    ktl::StatusCode
    OnUserRecordWriteCompletion();

    static void
    SubCheckpointWriteCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    ForcedCheckpointWriteCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    //*     TruncateWriteOp specific
    void
    OnStartTruncation();

    void
    OnCompletedTruncation();

    void
    OnTruncationQuantaAcquired();

    void
    DoTruncationComplete(ktl::StatusCode Status);

    ktl::StatusCode
    OnContinueTruncation();

    void
    TruncateTrimComplete(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    ReleaseTruncateActivity();

    void
    TruncateCheckPointWriteComplete(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    TruncationCompleted();

    //*     LogicalCheckPointWriteOp specific
    void
    OnCheckPointRecordWriteStart();

    void
    DoCheckPointRecordWriteComplete(ktl::StatusCode Status);

    void
    OnCheckpointSegmentWriteCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    ScheduleNextSegmentWrite(AsyncWriteStream& SegWriteOp);

    //*     LogicalCheckPointSegmentWriteOp specific
    void
    OnCheckPointRecordSegmentWriteStart();

    void
    DoCheckPointRecordSegmentWriteComplete(ktl::StatusCode Status);

    ktl::StatusCode
    OnCheckPointRecordSegmentWriteCompletion();

    //*     PhysicalCheckPointWriteOp specific
    void
    OnStartPhysicalCheckPointWrite();

    void
    DoPhysicalCheckPointWriteComplete(ktl::StatusCode Status);

    ktl::StatusCode
    OnPhysicalCheckPointWriteCompletion();


    //** Common checkpoint-related imp methods
    ktl::StatusCode
    CommonCheckpointCtorInit();

    void
    CompleteHeaderAndStartWrites(KIoBuffer& FullRecordBuffer, std::uint32_t FullRecordSize);

private:
    KListEntry                              _WriteQueueLinks;

    KInstrumentedOperation                  _InstrumentedOperation;
    
    // Common "const" state
    AsyncWriteStream::Type const            _Type;
    KAsyncContextBase::SPtr                 _WriteOp0;              // Two are needed when log wrapping occurs
    KAsyncContextBase::SPtr                 _WriteOp1;
    KIoBuffer::SPtr                         _WorkingIoBuffer0;      // Two are needed when log wrapping occurs
    KIoBuffer::SPtr                         _WorkingIoBuffer1;
    CompletionCallback                      _WriteCompletion;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _Log;                   // The following reference validity is maintained
        LogStreamDescriptor&                _StreamDesc;            // because these are sub-structs of RvdOnDiskLog
        RvdLogStreamInformation&            _StreamInfo;
    KQuotaGate::AcquireContext::SPtr        _QuantaAcquireOp;
    CompletionCallback                      _QuantaAcquiredCompletion;
    std::uint64_t                               _QuantaAcquired;

    // UserWriteOp and UpdateReservationOp specific "const" state:
    RvdLogStreamImp::SPtr                   _OwningStream;  // can be null - used only to keep alive a parent Stream
                                                            // API object - not used for internal delete stream related
                                                            // write ops

    // UserWriteOp specific "const" state:
    RvdAsnIndex* const                      _AsnIndex;      // Protected by _Log
    KIoBuffer::SPtr                         _CombinedUserRecordIoBuffer;
    CompletionCallback                      _SubCheckpointWriteCompletion;
    CompletionCallback                      _ForcedCheckpointWriteCompletion;
    std::uint8_t                                 _WriteWrappedEOF;

    // Common "const" state for PhysicalCheckPointWriteOp and LogicalCheckPointWriteOp:
    KIoBuffer::SPtr                         _CommonCheckpointRecordIoBuffer;

    // PhysicalCheckPointWriteOp specific "const" state:
    KIoBufferElement::SPtr                  _PhysicalCheckpointRecordBuffer;
        RvdLogPhysicalCheckpointRecord*     _PhysicalCheckpointRecord;

    // LogicalCheckPointWriteOp specific "const" state:
    AsyncWriteStream::SPtr                  _CheckpointSegmentWriteOp0;
    AsyncWriteStream::SPtr                  _CheckpointSegmentWriteOp1;
    std::uint8_t                                 _IsInputOpQueueSuspended;
    CompletionCallback                      _OnCheckpointSegmentWriteCompletion;


    // LogicalCheckPointSegmentWriteOp specific "const" state:
    KIoBufferView::SPtr                     _SegmentView;

    // TruncateWriteOp specific "const" state:
    AsyncWriteStream::SPtr                  _TruncateCheckPointOp;
    CompletionCallback                      _TruncateCheckPointWriteCompletion;

    CompletionCallback                      _TruncateTrimCompletion;


    // Per operation parameters - UpdateReservationOp:
    std::int64_t                                _ReservationDelta;

    // Per operation parameters - UserWriteOp:
    std::uint8_t                                 _ForcedCheckpointWrite;
        AsyncWriteStream::SPtr              _DedicatedForcedCheckpointWriteOp;

    RvdLogAsn                               _RecordAsn;
    std::uint64_t                               _Version;
    KBuffer::SPtr                           _MetaDataBuffer;
    KIoBuffer::SPtr                         _IoBuffer;
    std::uint64_t                               _ReserveToUse;
    std::uint8_t                                 _LowPriorityIO;
    std::uint32_t                                   _WriteSize;
    std::uint64_t*                              _CurrentLogSize;
    std::uint64_t*                              _CurrentLogSpaceRemaining;

    // Per operation parameters - TruncateWriteOp:
    RvdLogLsn                               _LsnTruncationPointForStream;
    std::uint8_t                                 _ForceTruncation;

    std::uint64_t                               _TrimFrom1;
    std::uint64_t                               _TrimTo1;
    std::uint64_t                               _TrimFrom2;
    std::uint64_t                               _TrimTo2;

    // Per operation parameters - Common to LogicalCheckPointWriteOp, LogicalCheckPointSegmentWriteOp,
    //                            and PhysicalCheckPointWriteOp:
    RvdLogLsn                               _CheckPointHighestCompletedLsn;
    RvdLogLsn                               _CheckPointLastCheckPointStreamLsn;
    RvdLogLsn                               _CheckPointPreviousLsnInStream;

    // Per operation parameters - LogicalCheckPointSegmentWriteOp:
    KIoBuffer::SPtr                         _CheckpointSegmentWriteIoBuffer;
    std::uint32_t                                   _CheckpointSegmentWriteOffset;

    // Common per operation working state
    RvdLogLsn                               _AssignedLsn;
    std::uint32_t                                   _SizeToWrite;
    std::atomic<std::int32_t>                           _AsyncActivitiesLeft;
    std::atomic<std::int32_t>                           _WriteOpFailureCount;

    // UserWriteOp per operation working state
    RvdAsnIndexEntry::SPtr                  _AsnIndexEntry;
    RvdAsnIndexEntry::SavedState            _SavedAsnIndexEntry;
    std::uint8_t                                 _IsSavedAsnIndexEntryValid;
    std::uint8_t                                 _TryDeleteAsnIndexEntryOnCompletion;

    // LogicalCheckPointWriteOp per operation working state
    std::uint32_t                                   _SegmentsToWrite;
    std::uint32_t                                   _SegmentsWritten;
    std::uint32_t                                   _NextSegmentToWrite;

public:
    // Test support
    std::uint8_t                                 _WroteMultiSegmentStreamCheckpoint;

    std::uint8_t                                 _ForceStreamCheckpoint;

    // TEMP
    std::uint64_t                               _DebugFileWriteOffset0;
    std::uint32_t                                   _DebugFileWriteLength0;
    std::uint64_t                               _DebugFileWriteOffset1;
    std::uint32_t                                   _DebugFileWriteLength1;
};

//** RvdLogStreamImp::AsyncReserveStream imp
class RvdLogStreamImp::AsyncReserveStream : public RvdLogStream::AsyncReservationContext
{
    K_FORCE_SHARED(AsyncReserveStream);

public:
    void
    StartUpdateReservation(
        std::int64_t Delta,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;

    AsyncReserveStream(RvdLogStreamImp& Owner);

private:
    void OnReserveUpdated(KAsyncContextBase* const Parent, KAsyncContextBase& SubOp);
    void OnStart() override;

private:
    RvdLogStreamImp::SPtr                   _Owner;
    RvdLogStreamImp::AsyncWriteStream::SPtr _BackingOp;
    std::int64_t                                _Delta;
};


//** AsyncParseLogFilename
class AsyncParseLogFilename : public KAsyncContextBase
{
    K_FORCE_SHARED(AsyncParseLogFilename);

public:
    static ktl::StatusCode
    Create(
        std::uint32_t AllocationTag,
        KAllocator& Allocator,
        AsyncParseLogFilename::SPtr& Result);

    void
    StartParseFilename(
        std::wstring_view Filename,
        KGuid& DiskId,
        RvdLogId& LogId,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr);

private:
    void OnStart() override;
    void OnCompleted() override;

    void
    OnStartContinue();
    
    void
    OnLogFileAliasOpenComplete(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    OnLogFileHeaderReadComplete(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);
    
    //
    // Parameters
    //
    std::wstring_view _Filename; // Owned by the parent operation.
    KGuid* _DiskId;
    RvdLogId* _LogId;
    
    //
    // Work variables
    //
    KBlockFile::SPtr                        _LogFileHandle;
    KIoBuffer::SPtr                         _LogFileHeaderBuffer;
    RvdLogMasterBlock*                      _LogFileHeader;
};

