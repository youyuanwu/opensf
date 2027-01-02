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
import opensf.ktl.instrumentation;
#include <cstddef>
#include <mutex>
#include <unordered_map>

import opensf.ktl.physical_log;


// Common global (static) utility functions
class RvdLogUtility
{
public:
    static std::uint32_t const      AsciiGuidLength = 38;

    static void
    //* Convert a GUID to an array of ascii characters in the form of:
    //      {12345678-1234-1234-1234-123456789012} - 38 bytes
    //
    GuidToAcsii(/* [in] */ const opensf::guid& Guid, /* [out][byte_count(38)] */ char* ResultArray);

    class AsciiGuid
    {
    public:
        AsciiGuid();
        AsciiGuid(/* [in] */ const opensf::guid& Guid);

        const char*
        Get();

        void
        Set(/* [in] */ const opensf::guid& Guid);

    private:
        void
        Init();

    private:
        char _Value[RvdLogUtility::AsciiGuidLength + 1];
    };

    class AsciiTwinGuid
    {
    public:
        AsciiTwinGuid();
        AsciiTwinGuid(/* [in] */ const opensf::guid& Guid0, /* [in] */ const opensf::guid& Guid1);

        const char*
        Get();

        void
        Set(/* [in] */ const opensf::guid& Guid0, /* [in] */ const opensf::guid& Guid1);

    private:
        void
        Init();

    private:
        char _Value[(RvdLogUtility::AsciiGuidLength * 2) + 2];
    };
};

// Strong id and scalar types used in the implementation
class LogFormatSignature : public KStrongType<LogFormatSignature, KGuid>
{
public:
    using KStrongType::KStrongType;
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
        static opensf::guid const freeStreamInfoStreamId = {0x00000000, 0x0000, 0x0000, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&freeStreamInfoStreamId));
    }

    // Special Invalid StreamId GUID: {00000000-0000-0000-0000-000000000001}
    static RvdLogStreamId const&    InvalidLogStreamId()
    {
        static opensf::guid const invalidStreamId = {0x00000000, 0x0000, 0x0000, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&invalidStreamId));
    }

    // Special StreamType used to indicate a stream is being deleted: {00000000-0000-0000-0000-000000000002}
    static RvdLogStreamType const&  DeletingStreamType()
    {
        static opensf::guid const deletingStreamType = {0x00000000, 0x0000, 0x0000, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02}};
        return *(reinterpret_cast<RvdLogStreamType const*>(&deletingStreamType));
    }

    // A valid log master block must have this GUID: {1F1B95F3-4563-4530-A26A-8E17436EDE58}
    static LogFormatSignature const&    LogFormatGuid()
    {
        static opensf::guid const logFormatGuid = {0x1f1b95f3, 0x4563, 0x4530, {0xa2, 0x6a, 0x8e, 0x17, 0x43, 0x6e, 0xde, 0x58}};
        return *(reinterpret_cast<LogFormatSignature const*>(&logFormatGuid));
    }

    // All internal checkpoint records use this GUID: {C9DC46E5-B669-4a25-A9E2-0DFF3D95C163}
    // as their LogStreamId.
    static RvdLogStreamId const&    CheckpointStreamId()
    {
        static opensf::guid const checkpointStreamId = {0xc9dc46e5, 0xb669, 0x4a25, {0xa9, 0xe2, 0xd, 0xff, 0x3d, 0x95, 0xc1, 0x63}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&checkpointStreamId));
    }

    // All internal checkpoint records use this GUID: {4D92BFD4-169D-4cd7-8229-9E9BA0108D67}
    // as their LogStreamId.
    static RvdLogStreamType const&    CheckpointStreamType()
    {
        static opensf::guid const checkpointStreamType = {0x4d92bfd4, 0x169d, 0x4cd7, {0x82, 0x29, 0x9e, 0x9b, 0xa0, 0x10, 0x8d, 0x67}};
        return *(reinterpret_cast<RvdLogStreamType const*>(&checkpointStreamType));
    }

    // Log records of this stream are valid but do not contain any real data.
    // They are used to fill holes in the log. GUID: {522A951E-C4CF-409b-A952-6D5C98660476}
    static RvdLogStreamId const&    DummyStreamId()
    {
        static opensf::guid const dummyStreamId = {0x522a951e, 0xc4cf, 0x409b, {0xa9, 0x52, 0x6d, 0x5c, 0x98, 0x66, 0x4, 0x76}};
        return *(reinterpret_cast<RvdLogStreamId const*>(&dummyStreamId));
    }

    // Dummy stream type. GUID: {EBB58FCA-9D68-498b-A8C9-96C125B7A27}
    static __inline RvdLogStreamType const&    DummyStreamType()
    {
        static opensf::guid const dummyStreamType = {0xebb58fca, 0x9d68, 0x498b, {0xa8, 0xc9, 0x96, 0xc1, 0x25, 0xb7, 0xa2, 0x71}};
        return *(reinterpret_cast<RvdLogStreamType const*>(&dummyStreamType));
    }

    //
    // RvdOnDiskLog uses the diskId and logId as keys for identifying the logs. As Linux does not have a
    // concept of a diskId, we define a hardcoded disk id used on linux platform.    
    //
    static __inline opensf::guid const&    HardCodedVolumeGuid()
    {
        // {3D88CD76-DE60-43cc-A6DE-D45FFA85D728}
        static const opensf::guid hardcodedVolumeGuid =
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
    ToNumberOfBlocks(/* [in] */ std::uint32_t SizeInBytes)
    {
        return (SizeInBytes + (BlockSize - 1)) / BlockSize;
    }

    static std::uint32_t __inline
    RoundUpToBlockBoundary(/* [in] */ std::uint32_t SizeInBytes)
    {
        return ToNumberOfBlocks(SizeInBytes) * BlockSize;
    }

    static bool IsValidLogFileName(/* [in] */ std::wstring_view name, /* [out] */ KGuid& id);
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
    __inline void Set(/* [in] */ RvdLogOnDiskConfig& Other);
    __inline RvdLogOnDiskConfig(/* [in] */ RvdLogOnDiskConfig& Other);
    __inline std::uint32_t GetMaxNumberOfStreams();
    __inline std::uint32_t GetMaxRecordSize();
    __inline std::uint32_t GetMaxQueuedWriteDepth();
    __inline bool Is4KBoundary(/* [in] */ std::uint32_t ValueInQuestion);
    __inline std::uint64_t GetMinFileSize();
    __inline std::uint64_t GetCheckpointInterval();
    __inline std::uint64_t GetStreamCheckpointInterval();
    __inline bool IsValidConfig();
    __inline bool IsValidConfig(/* [in] */ std::uint64_t FileSize);
    __inline std::uint32_t GetMaxMetadataSize();
    __inline std::uint32_t GetMaxIoBufferSize();
    __inline std::uint32_t GetMaxUserMetadataSize();
    __inline std::uint64_t GetMinFreeSpace();
    __inline bool operator==(/* [in] */ RvdLogOnDiskConfig& Other);
    __inline bool operator!=(/* [in] */ RvdLogOnDiskConfig& Other);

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
    __inline RvdLogConfig(/* [in] */ RvdLogOnDiskConfig& OnDiskConfig);
    __inline RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth);
    __inline RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize = _DefaultMaxRecordSize);
    __inline std::uint32_t const MaxUserRecordSize();

private:
    __inline static void Init(/* [in] */ RvdLogConfig& This, /* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth);
};

//** Log File Structure Definitions
class RvdLogLsn : public ktl::log::sequence_number<RvdLogLsn, std::int64_t>
{
public:
    using sequence_number::sequence_number;
    RvdLogLsn() : sequence_number(-1) {}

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

    bool
    IsNull()
    {
        return (*this) == Null();
    }

    __inline RvdLogLsn
    operator+=(/* [in] */ const std::int64_t Right)
    {
        KAssert(Right > Null().Get());
        if (Right != 0) { atomic_value().fetch_add(Right); }
        return Get();
    }

    __inline RvdLogLsn
    operator+(/* [in] */ const std::int64_t Right) const
    {
        return RvdLogLsn(Get() + Right);
    }
};
static_assert(sizeof(RvdLogLsn) == 8 && alignof(RvdLogLsn) == 8 && std::is_trivially_copyable_v<RvdLogLsn>);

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

    bool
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
        std::byte              LsnChksumBlock[4 * sizeof(RvdLogLsn)];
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
        /* [in] */ RvdLogId const&         LogId1,
        /* [in][size_is(LogSignatureSize)] */ std::uint32_t* const            LogSignature1,
        /* [in] */ RvdLogStreamId const&   LogStreamId1,
        /* [in] */ RvdLogStreamType const& LogStreamType1,
        /* [in] */ std::uint32_t                   HeaderSize,
        /* [in] */ std::uint32_t                   IoBufferSize1,
        /* [in] */ std::uint32_t                   MetaDataSize1)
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
        /* [in] */ RvdLogLsn const    Lsn1,
        /* [in] */ RvdLogLsn const    HighestCompletedLsn1,
        /* [in] */ RvdLogLsn const    LastCheckPointLsn1,
        /* [in] */ RvdLogLsn const    PrevLsnInLogStream1)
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
    ToFileAddress(/* [in] */ RvdLogLsn Lsn, /* [in] */ std::uint64_t LogFileLsnSpace)
    // Convert the given Lsn with in the provided LogFileLsnSpace into the mapped file offest.
    //
    {
        KAssert((Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()));
        return (Lsn.Get() % LogFileLsnSpace) + RvdDiskLogConstants::BlockSize; // Allow for log header
    }

    static std::uint64_t __inline
    ToFileAddress(
        /* [in] */ RvdLogLsn Lsn,
        /* [in] */ std::uint64_t LogFileLsnSpace,
        /* [in] */ std::uint32_t const SizeToMap,
        /* [out] */ std::uint32_t& FirstSegmentSize)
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
        /* [in] */ RvdLogLsn Lsn,
        /* [in] */ std::uint64_t LogFileLsnSpace,
        /* [in] */ std::uint64_t const SizeToMap,
        /* [out] */ std::uint64_t& FirstSegmentSize)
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

    bool
    IsBasicallyValid(
        /* [in] */ RvdLogConfig& Config,
        /* [in] */ std::uint64_t const CurrentFileOffset,
        /* [in] */ RvdLogId& LogId1,
        /* [in] */ std::uint32_t (&LogSignature1)[RvdDiskLogConstants::SignatureULongs],
        /* [in] */ std::uint64_t LogFileLsnSpace,
        /* [in][optional] */ RvdLogLsn* const LsnToValidate = nullptr)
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
    ChecksumIsValid(/* [in] */ std::uint32_t BufferSize)
    {
        std::uint32_t       sizeToCheckSum = sizeof(RvdLogRecordHeader) + this->MetaDataSize;
        std::uint64_t   savedChksum = this->ThisBlockChecksum;

        if (sizeToCheckSum > BufferSize)
        {
            return K_STATUS_LOG_STRUCTURE_FAULT;
        }

        this->ThisBlockChecksum = 0;
        std::uint64_t   partialChksum = KChecksum::Crc64(
            ((std::byte*)this) + sizeof(this->LsnChksumBlock),
            sizeToCheckSum - sizeof(this->LsnChksumBlock));
        this->ThisBlockChecksum = savedChksum;

        bool b;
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
        /* [in] */ Type                    RecordType1,
        /* [in] */ RvdLogId const&         LogId1,
        /* [in][size_is(LogSignatureSize)] */ std::uint32_t* const            LogSignature1,
        /* [in] */ RvdLogStreamId const&   LogStreamId1,
        /* [in] */ RvdLogStreamType const& LogStreamType1,
        /* [in] */ std::uint32_t                   HeaderSize1,
        /* [in] */ std::uint32_t                   IoBufferSize1,
        /* [in] */ std::uint32_t                   MetaDataSize1,
        /* [in] */ RvdLogAsn               TruncationPoint1)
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

    std::byte                  UserMetaData[];

    //** Supporting Utility Functions
    std::uint32_t __inline
    GetSizeOfUserMetaData()
    {
        KAssert(MetaDataSize >= (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader)));
        std::uint32_t       result = MetaDataSize - (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader));
        return result;
    }

    std::uint32_t static __inline
    ComputeMetaDataSize(/* [in] */ std::uint32_t ForUserMetaDataSize)
    {
        std::uint32_t       result = ForUserMetaDataSize + (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader));
        return result;
    }

    static std::uint32_t
    ComputeSizeOnDisk(/* [in] */ std::uint32_t MetaDataSize)
    //
    //  Compute size of header (including metadata) size on disk - rounded to next BlockSize
    //
    //  Returns: Size in bytes of the headers + metadata - always multiple of BlockSize
    {
        return RvdDiskLogConstants::RoundUpToBlockBoundary(MetaDataSize + sizeof(RvdLogUserRecordHeader));
    }

    static std::uint32_t
    ComputePaddingSize(/* [in] */ std::uint32_t MetaDataSize)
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

    AsnLsnMappingEntry(/* [in] */ RvdLogAsn Asn, /* [in] */ std::uint64_t Version, /* [in] */ RvdLogLsn Lsn, /* [in] */ std::uint32_t IoBufferSizeHint)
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
    ComputeMaxSizeOnDisk(/* [in] */ RvdLogConfig& Config)
    {
        return Config.GetMaxMetadataSize();
    }

    //static ULONG const MaxSinglePartRecordSize = RvdDiskLogConstants::MaxMetadataSize;
    static std::uint32_t __inline
    GetMaxSinglePartRecordSize(/* [in] */ RvdLogConfig& Config)
    {
        return Config.GetMaxMetadataSize();
    };

    //static ULONG const MaxMultiPartRecordSize = MaxSinglePartRecordSize / 2;
    static std::uint32_t __inline
    GetMaxMultiPartRecordSize(/* [in] */ RvdLogConfig& Config)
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
        /* [in] */ RvdLogConfig& Config,
        /* [in] */ std::uint32_t NumberOfAsnMappingEntries,
        /* [in] */ std::uint32_t NumberOfLsnEntries,
        /* [in] */ std::uint32_t& NumberOfRecords)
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
    ComputeRecordPaddingSize(/* [in] */ RvdLogConfig& Config, /* [in] */ std::uint32_t NumberOfAsnMappingEntries, /* [in] */ std::uint32_t NumberOfLsnEntries)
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
    ComputeSizeOnDisk(/* [in] */ std::uint32_t NumberOfLogStreams)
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
    ComputePaddingSize(/* [in] */ std::uint32_t NumberOfLogStreams)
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
    ComputeMaxSizeOnDisk(/* [in] */ RvdLogConfig& Config)
    {
        return ComputeSizeOnDisk(Config.GetMaxNumberOfStreams());
    }

    static std::uint32_t
    ComputeMaxSizeOnDisk(/* [in] */ RvdLogOnDiskConfig* Config)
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
RvdLogOnDiskConfig::Set(/* [in] */ RvdLogOnDiskConfig& Other)
{
    _MaxNumberOfStreams = Other._MaxNumberOfStreams;
    _MaxRecordSize = Other._MaxRecordSize;
    _MaxQueuedWriteDepth = Other._MaxQueuedWriteDepth;
    _Filler0 = Other._Filler0;
    KInvariant(IsValidConfig());
}

__inline
RvdLogOnDiskConfig::RvdLogOnDiskConfig(/* [in] */ RvdLogOnDiskConfig& Other)
{
    Set(Other);
}

__inline bool
RvdLogOnDiskConfig::Is4KBoundary(/* [in] */ std::uint32_t ValueInQuestion)
{
    return (ValueInQuestion & 0xFFF) == 0;
}

__inline bool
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

__inline bool
RvdLogOnDiskConfig::IsValidConfig(/* [in] */ std::uint64_t FileSize)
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
RvdLogOnDiskConfig::operator==(/* [in] */ RvdLogOnDiskConfig& Other)
{
    return  (_MaxRecordSize == Other._MaxRecordSize)                &&
            (_MaxQueuedWriteDepth == Other._MaxQueuedWriteDepth)    &&
            (_MaxNumberOfStreams == Other._MaxNumberOfStreams)      &&
            (_Filler0 == 0);
}

__inline bool
RvdLogOnDiskConfig::operator!=(/* [in] */ RvdLogOnDiskConfig& Other)
{
    return !(*this == Other);
}


//** In-memory version of RvdLogOnDiskConfig - w/soft error detection and indication via KObject::Status()
__inline void
RvdLogConfig::Init(/* [in] */ RvdLogConfig& This, /* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth)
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
RvdLogConfig::RvdLogConfig(/* [in] */ RvdLogOnDiskConfig& OnDiskConfig)
{
    Init(
        *this,
        OnDiskConfig.GetMaxNumberOfStreams(),
        OnDiskConfig.GetMaxRecordSize(),
        OnDiskConfig.GetMaxQueuedWriteDepth());
}

_inline
RvdLogConfig::RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth)
{
    Init(*this, Streams, MaxRecordSize, MaxQueuedWriteDepth);
}

_inline
RvdLogConfig::RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize)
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
        /* [in] */ RvdLogId& LogId1,
        /* [in] */ std::uint64_t LogFileSize1,
        /* [in] */ std::uint64_t MasterBlockLocation1,
        /* [in][optional] */ std::uint32_t(* const LogSignature1)[RvdDiskLogConstants::SignatureULongs] = nullptr)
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
        bool checksumWorked = (KChecksum::Crc64(this, RvdDiskLogConstants::MasterBlockSize, 0) == savedChksum);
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
    RvdLogLsnEntryTracker(/* [in] */ KAllocator& Allocator);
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
    AddHigherLsnRecord(/* [in] */ RvdLogLsn Lsn, /* [in] */ std::uint32_t HeaderSize, /* [in] */ std::uint32_t IoBufferSize);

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
    AddLowerLsnRecord(/* [in] */ RvdLogLsn Lsn, /* [in] */ std::uint32_t HeaderSize, /* [in] */ std::uint32_t IoBufferSize);

    //* This routine truncates all LSNs up to NewLowestLsn. Any LSN lower than NewLowestLsn is
    //  removed from the tracking array.
    //
    //  Arguments:
    //       NewLowestLsn    - Supplies a reference to the new lowest LSN.
    //
    void
    Truncate(/* [in] */ RvdLogLsn NewLowestLsn);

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
        /* [in] */ std::uint32_t              LogRecordIndex,
        /* [out] */ RvdLogLsn&        Lsn,
        /* [out][optional] */ std::uint32_t* const  HeaderAndMetadataSize,
        /* [out][optional] */ std::uint32_t* const  IoBufferSize);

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
        /* [in][out] */ std::uint32_t* const                            NumberOfEntries,
        /* [out][size_is(*NumberOfEntries)] */ RvdLogLsnEntry*  ResultingLsnEntries);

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
        /* [in] */ std::uint32_t              SegmentSize,
        /* [in] */ std::uint32_t              PreambleSize,
        /* [in] */ KIoBuffer&         IoBuffer,
        /* [in][out] */ std::uint32_t&          IoBufferOffset,
        /* [out] */ std::uint32_t&            TotalNumberOfEntries,
        /* [out] */ std::uint32_t&            NumberOfEntriesIn1stSegment,
        /* [out] */ std::uint32_t&            NumberOfSegments);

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
        /* [in] */ RvdLogLsnEntryTracker& Src,
        /* [in][optional] */ RvdLogLsn *const LowestLsn = nullptr,
        /* [in][optional] */ RvdLogLsn *const HighestLsn = nullptr);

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
    ComputeTotalRecordSizeOnDisk(/* [in] */ std::uint32_t HeaderAndMetaDataSize, /* [in] */ std::uint32_t IoBufferSize)
    {
        HeaderAndMetaDataSize = RvdDiskLogConstants::RoundUpToBlockBoundary(HeaderAndMetaDataSize);
        KAssert(((IoBufferSize + HeaderAndMetaDataSize) % RvdDiskLogConstants::BlockSize) == 0);

        return IoBufferSize + HeaderAndMetaDataSize;
    }

    __inline void
    UnsafeAddRecord(
        /* [in] */ RvdLogLsnEntry& Entry,
        /* [in] */ RvdLogLsn Lsn,
        /* [in] */ std::uint32_t HeaderAndMetaDataSize,
        /* [in] */ std::uint32_t IoBufferSize)
    {
        Entry.Lsn = Lsn;
        Entry.IoBufferSize = IoBufferSize;
        Entry.HeaderAndMetaDataSize = HeaderAndMetaDataSize;
        _NumberOfEntires++;
        _TotalSize += ComputeTotalRecordSizeOnDisk(HeaderAndMetaDataSize, IoBufferSize);
    }

    ktl::StatusCode
    UnsafeAllocateRvdLogLsnEntryBlock(/* [out] */ RvdLogLsnEntryBlock*& Result);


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
    friend class KShared<RvdAsnIndexEntry>;
    friend void ::_delete<RvdAsnIndexEntry>(RvdAsnIndexEntry*);
    ~RvdAsnIndexEntry();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<RvdAsnIndexEntry>;
    using CSPtr = KSharedPtr<RvdAsnIndexEntry const>;

    static std::int32_t
    Comparator(/* [in] */ RvdAsnIndexEntry& Left, /* [in] */ RvdAsnIndexEntry& Right);

    RvdAsnIndexEntry(/* [in] */ RvdLogAsn Asn, /* [in] */ std::uint64_t Version, /* [in] */ std::uint32_t IoBufferSize);
    RvdAsnIndexEntry(
        /* [in] */ RvdLogAsn Asn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ std::uint32_t IoBufferSize,
        /* [in] */ RvdLogStream::RecordDisposition Disposition,
        /* [in] */ RvdLogLsn Lsn);

    __inline RvdLogAsn const    GetAsn()            { return _MappingEntry.RecordAsn; }
    __inline RvdLogLsn const    GetLsn()            { return _MappingEntry.RecordLsn; }
    __inline std::uint64_t const    GetVersion()        { return _MappingEntry.RecordAsnVersion; }
    __inline RvdLogStream::RecordDisposition
                                GetDisposition()    { return _Disposition; }
    __inline std::uint32_t              GetIoBufferSizeHint()
                                                    { return _MappingEntry.IoBufferSizeHint; }
    __inline bool IsIndexedByAsn()    { return _AsnIndexEntryLinks.IsInserted(); }
    __inline void               SetLowestLsnOfHigherASNs(/* [in] */ RvdLogLsn Value)   { _LowestLsnOfHigherASNs = Value; }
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

    __inline void SetAsn(/* [in] */ RvdLogAsn Asn)            { _MappingEntry.RecordAsn = Asn; }

    void
    Save(/* [out] */ SavedState& To);

    void
    Restore(/* [in] */ SavedState& From);

private:
    KTableEntry                     _AsnIndexEntryLinks;
    RvdLogStream::RecordDisposition _Disposition;
    AsnLsnMappingEntry              _MappingEntry;
    RvdLogLsn                       _LowestLsnOfHigherASNs;
};

class RvdAsnIndex : public KObject<RvdAsnIndex>
{
public:
    RvdAsnIndex(/* [in] */ KAllocator& Allocator);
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
        /* [in] */ RvdAsnIndexEntry::SPtr& IndexEntry,
        /* [out] */ RvdAsnIndexEntry::SPtr& ResultIndexEntry,
        /* [out] */ RvdAsnIndexEntry::SavedState& PreviousIndexEntryValue,
        /* [out] */ bool& PreviousIndexEntryWasStored,
        /* [out] */ std::uint64_t& DuplicateRecordAsnVersion);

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
        /* [in] */ RvdAsnIndexEntry::SPtr& IndexEntry,
        /* [in] */ std::uint64_t ForVersion,
        /* [in] */ RvdAsnIndexEntry::SavedState& EntryStateToRestore);

    //*
    // Retrieve the smallest LowestLsnOfHigherASNs value from all of the records
    //
    RvdLogLsn
        GetLowestLsnOfHigherASNs(/* [in] */ RvdLogLsn HighestKnownLsn);

    //*
    // Remove IndexEntry from _Table iif ForVersion matches IndexEntry current version
    //
    void
        TryRemove(
        /* [in] */ RvdAsnIndexEntry::SPtr& IndexEntry,
        /* [in] */ std::uint64_t ForVersion);

    //*
    // Remove IndexEntry from _Table iif ForVersion matches IndexEntry current version
    //
    ktl::StatusCode
        TryRemoveForDelete(
        /* [in] */ RvdLogAsn Asn,
        /* [in] */ std::uint64_t ForVersion,
        /* [out] */ RvdLogLsn& TruncatableLsn);

    //*
    //  Returns:    TRUE iif the RvdAsnIndexEntry is for the supplied version - ForVersion. If TRUE, the Disposition
    //              has been updated to NewDisposition.
    bool
    UpdateDisposition(
        /* [in] */ RvdAsnIndexEntry::SPtr& IndexEntry,
        /* [in] */ std::uint64_t ForVersion,
        /* [in] */ RvdLogStream::RecordDisposition NewDisposition);

    //*
    //  Returns:    TRUE iif the RvdAsnIndexEntry is for the supplied version - ForVersion. If TRUE, the Disposition and
    //              Lsn have been updated to NewDisposition and NewLsn.
    bool
    UpdateLsnAndDisposition(
        /* [in] */ RvdAsnIndexEntry::SPtr& IndexEntry,
        /* [in] */ std::uint64_t ForVersion,
        /* [in] */ RvdLogStream::RecordDisposition NewDisposition,
        /* [in] */ RvdLogLsn NewLsn);

    //* Truncate all RvdAsnIndexEntrys up to (but not including) UpToAsn. Return the highest truncated
    //  LSN. If all RvdAsnIndexEntry are truncated and HighestKnownLsn is higher than any of those
    //  truncated entries, return HighestKnownLsn
    //
    RvdLogLsn
    Truncate(/* [in] */ RvdLogAsn UpToAsn, /* [in] */ RvdLogLsn HighestKnownLsn);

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
        /* [in] */ KAllocator&        Allocator,
        /* [in] */ std::uint32_t              SegmentSize,
        /* [in] */ std::uint32_t              PreambleSize,
        /* [in][out] */ KIoBuffer&      IoBuffer,
        /* [in][out] */ std::uint32_t&          IoBufferOffset,
        /* [out] */ std::uint32_t&            NumberOfEntries,
        /* [out] */ std::uint32_t&            TotalSegments);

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
        /* [in] */ RvdLogAsn LowestAsn,
        /* [in] */ RvdLogAsn HighestAsn,
        /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray);

    void
    GetAsnRange(/* [out] */ RvdLogAsn& LowestAsn, /* [out] */ RvdLogAsn& HighestAsn, /* [in] */ RvdLogAsn& HighestAsnObserved);

    void
    GetAsnInformation(
        /* [in] */ RvdLogAsn                          Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetPreviousAsnInformation(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetNextAsnInformation(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetNextAsnInformationFromNearest(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetPreviousAsnInformationFromNearest(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetContainingAsnInformation(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetNextFromSpecificAsnInformation(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    void
    GetPreviousFromSpecificAsnInformation(
        /* [in][out] */ RvdLogAsn&                      Asn,
        /* [out] */ std::uint64_t&                        Version,
        /* [out] */ RvdLogStream::RecordDisposition&  RecordDisposition,
        /* [out] */ RvdLogLsn&                        CurrentLsn,
        /* [out] */ std::uint32_t&                            IoBufferSizeHint);

    bool
    CheckForRecordsWithHigherVersion(
        /* [in] */ RvdLogAsn Asn,
        /* [in] */ std::uint64_t Version,
        /* [out] */ std::uint64_t& HigherVersion);

    RvdAsnIndexEntry::SPtr
    UnsafeFirst();

    RvdAsnIndexEntry::SPtr
    UnsafeLast();

    RvdAsnIndexEntry::SPtr
    UnsafeNext(/* [in] */ RvdAsnIndexEntry::SPtr& Current);

    RvdAsnIndexEntry::SPtr
    UnsafePrev(/* [in] */ RvdAsnIndexEntry::SPtr& Current);

    std::uint32_t _inline
    GetNumberOfEntries()
    {
        return _Table.Count();
    }

    ktl::StatusCode
    Load( /* [in] */ RvdAsnIndex& Src);

    bool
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
    UnsafeUpdateLowestLsnOfHigherASNs(/* [in] */ RvdAsnIndexEntry& IndexEntry);

    ktl::StatusCode
    UnsafeAddOrUpdate(
        /* [in] */ RvdAsnIndexEntry::SPtr& IndexEntry,
        /* [out] */ RvdAsnIndexEntry::SPtr& ResultIndexEntry,
        /* [out] */ RvdAsnIndexEntry::SavedState& PreviousIndexEntryValue,
        /* [out] */ bool& PreviousIndexEntryWasStored,
        /* [out] */ std::uint64_t& DuplicateRecordAsnVersion);

    _inline void
    UnsafeAccountForNewItem(/* [in] */ RvdLogStream::RecordDisposition Disposition)
    {
        _CountsOfDispositions[Disposition]++;
        KAssert((_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count());
    }

    _inline void
    UnsafeAccountForRemovedItem(/* [in] */ RvdLogStream::RecordDisposition Disposition)
    {
        _CountsOfDispositions[Disposition]--;
        KAssert((_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count());
    }

    _inline void
    UnsafeAccountForChangedDisposition(
        /* [in] */ RvdLogStream::RecordDisposition OldDisposition,
        /* [in] */ RvdLogStream::RecordDisposition NewDisposition)
    {
        _CountsOfDispositions[OldDisposition]--;
        _CountsOfDispositions[NewDisposition]++;
        KAssert((_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count());
    }

    static _inline bool
    UnsafeIsAllocatedLsnDisposition(/* [in] */ RvdLogStream::RecordDisposition Disposition)
    {
        return (Disposition == RvdLogStream::RecordDisposition::eDispositionPending) ||
               (Disposition == RvdLogStream::RecordDisposition::eDispositionPersisted);
    }

private:
    std::mutex                       _ThisLock;
    RvdAsnIndexEntry::SPtr          _LookupKey;
    KNodeTable<RvdAsnIndexEntry>    _Table;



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
    friend void ::_delete<RvdLogManagerImp>(RvdLogManagerImp*);
    ~RvdLogManagerImp() override;

public:
    using SPtr = KSharedPtr<RvdLogManagerImp>;
    using CSPtr = KSharedPtr<RvdLogManagerImp const>;

    ktl::StatusCode
    Activate(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    Deactivate() override;

    ktl::StatusCode
    CreateAsyncEnumerateLogsContext(/* [out] */ AsyncEnumerateLogs::SPtr& Context) override;
    
    ktl::StatusCode
    CreateAsyncCreateLogContext(/* [out] */ AsyncCreateLog::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncOpenLogContext(/* [out] */ AsyncOpenLog::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncQueryLogIdContext(/* [out] */ AsyncQueryLogId::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncDeleteLogContext(/* [out] */ AsyncDeleteLog::SPtr& Context) override;

    ktl::StatusCode
    RegisterVerificationCallback(
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [in] */ VerificationCallback Callback) override;

    VerificationCallback
    UnRegisterVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) override;

    VerificationCallback
    QueryVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) override;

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
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [out] */ RvdLogManager::SPtr& Result);

    RvdLogManagerImp(/* [in] */ std::uint32_t MaxNumberOfLogsHint);

    void
    OnStart() override;

    void
    OnCancel() override;

    bool __inline
    TryAcquireActivity();

    void __inline
    ReleaseActivity();

    ktl::StatusCode
    FindOrCreateLog(
        /* [in] */ bool const MustCreate,
        /* [in] */ KGuid& DiskId,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::wstring_view OptionalLoggerPath,
        /* [out] */ KSharedPtr<RvdOnDiskLog>& ResultRvdLog);

    ktl::StatusCode                // Returns STATUS_PENDING iif async recovery is taking place
    TryDiskRecovery(
        /* [in] */ KGuid DiskId,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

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
    std::atomic<bool>                    _IsActive;

    std::mutex                          _Lock;      // Protects:
        std::vector<KeyedDiskLogWRef>                _OnDiskLogObjectArray;
        struct StreamTypeHash
        {
            size_t operator()(opensf::guid const& id) const { return K_DefaultHashFunction(id); }
        };
        std::unordered_map<opensf::guid, VerificationCallback, StreamTypeHash> _callbacks;
};

bool __inline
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
    friend class KShared<LogState>;
    friend void ::_delete<LogState>(LogState*);
    LogState();
    ~LogState();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<LogState>;
    using CSPtr = KSharedPtr<LogState const>;

    static ktl::StatusCode
    Create(/* [in] */ std::uint32_t AllocationTag, /* [in] */ KAllocator& Allocator, /* [out] */ LogState::SPtr& Result);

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
    friend void ::_delete<RvdLogStreamImp>(RvdLogStreamImp*);
    ~RvdLogStreamImp() override;

public:
    using SPtr = KSharedPtr<RvdLogStreamImp>;
    using CSPtr = KSharedPtr<RvdLogStreamImp const>;

    std::int64_t
    QueryLogStreamUsage() override ;

    void
    QueryLogStreamType(/* [out] */ RvdLogStreamType& LogStreamType) override;

    void
    QueryLogStreamId(/* [out] */ RvdLogStreamId& LogStreamId) override;

    ktl::StatusCode
    QueryRecordRange(
        /* [out][optional] */ RvdLogAsn* const LowestAsn,
        /* [out][optional] */ RvdLogAsn* const HighestAsn,
        /* [out][optional] */ RvdLogAsn* const LogTruncationAsn) override;

    std::uint64_t
    QueryCurrentReservation() override
    {
        return _ReservationHeld;
    }

    ktl::StatusCode
    CreateAsyncWriteContext(/* [out] */ RvdLogStream::AsyncWriteContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncReadContext(/* [out] */ RvdLogStream::AsyncReadContext::SPtr& Context) override;

    ktl::StatusCode
    CreateUpdateReservationContext(/* [out] */ RvdLogStream::AsyncReservationContext::SPtr& Context) override;

    ktl::StatusCode
    QueryRecord(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out][optional] */ RecordDisposition* const Disposition,
        /* [out][optional] */ std::uint32_t* const IoBufferSize,
        /* [out][optional] */ std::uint64_t* const DebugInfo1) override;

    ktl::StatusCode
    QueryRecord(
        /* [in][out] */ RvdLogAsn& RecordAsn,
        /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out][optional] */ RecordDisposition* const Disposition,
        /* [out][optional] */ std::uint32_t* const IoBufferSize,
        /* [out][optional] */ std::uint64_t* const DebugInfo1) override;

    ktl::StatusCode
    QueryRecords(
        /* [in] */ RvdLogAsn LowestAsn,
        /* [in] */ RvdLogAsn HighestAsn,
        /* [in] */ KArray<RecordMetadata>& ResultsArray) override;

    ktl::StatusCode
    DeleteRecord(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version) override;

    void
    Truncate(/* [in] */ RvdLogAsn TruncationPoint, /* [in] */ RvdLogAsn PreferredTruncationPoint) override;

    void
    TruncateBelowVersion(/* [in] */ RvdLogAsn TruncationPoint, std::uint64_t Version) override;

    ktl::StatusCode
    SetTruncationCompletionEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) override;
        
    //** Test support API

#define GetRvdLogStreamActivityId() ((KActivityId)_LogStreamDescriptor.Info.LogStreamId.Get().Data1)
                
    void
    GetPhysicalExtent(/* [out] */ RvdLogLsn& Lowest, /* [out] */ RvdLogLsn& Highest);

    LogStreamDescriptor&
    UnsafeGetLogStreamDescriptor()
    {
        return _LogStreamDescriptor;
    }

    //** API supporting RvdLogManagerImp::RvdOnDiskLog
    RvdLogStreamImp(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& StreamDesc,
        /* [in] */ std::uint32_t UniqueInstanceId);

    LogStreamDescriptor& GetLogStreamDescriptor() { return _LogStreamDescriptor; };

    // Forward define the private imp classes for RvdLogStream::AsyncWriteContext
    // and RvdLogStream::AsyncReadContext abstractions
    class AsyncWriteStream;
    class AsyncReadStream;
    class AsyncReserveStream;

    // Both queues use the same standard-layout hook, never the polymorphic write context.
    struct WriteQueueEntry
    {
        KListEntry Links;
        AsyncWriteStream* Owner;

        RvdLogLsn GetAsyncOrderedGateKey();
        RvdLogLsn GetNextAsyncOrderedGateKey();
    };

    typedef KDelegate<void()> StreamDestructionCallback;

    void
    SetStreamDestructionCallback(/* [in][optional] */ const StreamDestructionCallback& Callback)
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
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase&       CompletingSubOp);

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
    LogStreamDescriptor(/* [in] */ KAllocator& Allocator, /* [in] */ RvdLogStreamInformation& StreamInfo);

    ktl::StatusCode
    BuildStreamCheckPointRecordTables(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ KIoBuffer& RecordBuffer,
        /* [in] */ RvdLogConfig& Config,
        /* [out] */ std::uint32_t& SizeWrittenInRecordBuffer);

    bool
    Truncate(/* [in] */ RvdLogAsn UpToAsn);    // returns TRUE if UpToAsn caused LsnTruncationPointForStream to advance

    void
    GetAsnRange(/* [out] */ RvdLogAsn& LowestAsn, /* [out] */ RvdLogAsn& HighestAsn);

private:
    LogStreamDescriptor();
};


//** Disk-based Log derivation of the RvdLog abstraction
class RvdLogManagerImp::RvdOnDiskLog : public RvdLog, public KWeakRefType<RvdOnDiskLog>
{
    friend void ::_delete<RvdOnDiskLog>(RvdOnDiskLog*);
    ~RvdOnDiskLog() override;

public:
    using SPtr = KSharedPtr<RvdOnDiskLog>;
    using CSPtr = KSharedPtr<RvdOnDiskLog const>;

    const wchar_t* LogContainerText = L"LogContainer";

    ktl::StatusCode
    QueryLogType(/* [out] */ std::wstring& LogType) override;

    void
    QueryLogId(/* [out] */ KGuid& DiskId, /* [out] */ RvdLogId& LogId) override;

    void
    QuerySpaceInformation(/* [out][optional] */ std::uint64_t* const TotalSpace, /* [out][optional] */ std::uint64_t* const FreeSpace) override;

    std::uint64_t QueryReservedSpace() override ;

    void
    QueryCacheSize(/* [out][optional] */ std::int64_t* const ReadCacheSizeLimit, /* [out][optional] */ std::int64_t* const ReadCacheUsage) override;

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
        /* [out] */ std::int64_t& LowestLsn,
        /* [out] */ std::int64_t& HighestLsn,
        /* [out] */ RvdLogStreamId& LowestLsnStreamId
        ) override ;
    
    void
    SetCacheSize(/* [in] */ std::int64_t CacheSizeLimit) override;

    ktl::StatusCode
    CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) override;

    ktl::StatusCode
    UnsafeSnapLogState(/* [out] */ LogState::SPtr& Result, /* [in] */ std::uint32_t const AllocationTag, /* [in] */ KAllocator& Allocator);

    ktl::StatusCode
    PopulateLogState(/* [in] */ LogState::SPtr& State);

    //** Test support API
    bool
    IsStreamIdValid(/* [in] */ RvdLogStreamId StreamId) override;

    bool
    GetStreamState(
        /* [in] */ RvdLogStreamId StreamId,
        /* [out][optional] */ bool * const IsOpen = nullptr,
        /* [out][optional] */ bool * const IsClosed = nullptr,
        /* [out][optional] */ bool * const IsDeleted = nullptr) override;

    bool
    IsLogFlushed() override;

    void
    GetPhysicalExtent(/* [out] */ std::int64_t& Lowest, /* [out] */ std::int64_t& NextLsn);

    std::uint64_t
    GetAvailableLsnSpace()
    {
        return _LogFileLsnSpace;
    }

    std::uint64_t
    RemainingLsnSpaceToEOF();

    std::uint32_t
    GetNumberOfStreams() override;

    std::uint32_t
    GetStreams(/* [in] */ std::uint32_t MaxResults, /* [in] */ RvdLogStreamId* Streams) override;

    std::uint64_t
    GetQuotaGateState();

    KBlockDevice::SPtr
    GetBlockDevice()
    {
        return _BlockDevice;
    }

    void
    SetBlockDevice(/* [in] */ KBlockDevice& BlockDevice)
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
        friend void ::_delete<AsyncMountLog>(AsyncMountLog*);
        ~AsyncMountLog() override;

    public:
        using SPtr = KSharedPtr<AsyncMountLog>;
        using CSPtr = KSharedPtr<AsyncMountLog const>;

        AsyncMountLog(/* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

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
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart() override;

        void
        DoComplete(/* [in] */ ktl::StatusCode Status);

        void
        GateAcquireComplete(/* [in] */ std::uint8_t IsAcquired, /* [in] */ KAsyncLock& LockAttempted);

        void
        LogFileCheckCreationFlags(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        LogFileReadMasterBlock(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        LogFileOpenComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        RecoveryComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

    private:
        class Recovery;

    private:
        KIoBuffer::SPtr             _IoBuffer;
        RvdOnDiskLog::SPtr          _Owner;
        KSharedPtr<Recovery>        _RecoveryState;
    };

    ktl::StatusCode
    CreateAsyncMountLog(/* [out] */ AsyncMountLog::SPtr& Context);

    class AsyncCreateLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncCreateLog>(AsyncCreateLog*);
        ~AsyncCreateLog() override;

    public:
        using SPtr = KSharedPtr<AsyncCreateLog>;
        using CSPtr = KSharedPtr<AsyncCreateLog const>;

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
            /* [in] */ RvdLogConfig& Config,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t const LogSize,
            /* [in] */ bool hasCustomPath,
            /* [in] */ std::uint32_t CreationFlags,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart() override;

        void
        GateAcquireComplete(/* [in] */ std::uint8_t IsAcquired, /* [in] */ KAsyncLock& LockAttempted);

        void
        DoComplete(/* [in] */ ktl::StatusCode Status);

        void
        DoCompleteWithDelete(/* [in] */ ktl::StatusCode Status);

        void
        LogDirCreateComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        OnLogDirCreateComplete();

        void
        LogFileCreateComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        HeaderWriteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        TrailerWriteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        LogFileDeleteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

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
    CreateAsyncCreateLog(/* [out] */ AsyncCreateLog::SPtr& Context);

    class AsyncDeleteLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncDeleteLog>(AsyncDeleteLog*);
        ~AsyncDeleteLog() override;

    public:
        using SPtr = KSharedPtr<AsyncDeleteLog>;
        using CSPtr = KSharedPtr<AsyncDeleteLog const>;

        AsyncDeleteLog(/* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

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
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart() override;

        void
        DoComplete(/* [in] */ ktl::StatusCode Status);

        void
        GateAcquireComplete(/* [in] */ std::uint8_t IsAcquired, /* [in] */ KAsyncLock& LockAttempted);

        void
        LogFileDeleteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

    private:
        RvdOnDiskLog::SPtr          _Owner;
    };

    ktl::StatusCode
    CreateAsyncDeleteLog(/* [out] */ AsyncDeleteLog::SPtr& Context);

    ktl::StatusCode
    SetShutdownEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) override;

    RvdOnDiskLog(
        /* [in] */ RvdLogManagerImp* const LogManager,
        /* [in] */ KGuid& DiskId,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::wstring&& FullyQualifiedLogName);

private:
    friend class RvdLogStreamImp;

    // Private API supporting the friend Async*LogStreamContextImps:
    friend class AsyncCreateLogStreamContextImp;
    friend class AsyncOpenLogStreamContextImp;
    friend class AsyncDeleteLogStreamContextImp;

    ktl::StatusCode
    CompleteActivation(/* [in] */ RvdLogConfig& Config);

    ktl::StatusCode
    FindOrCreateStream(
        /* [in] */ bool const MustCreate,
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [out] */ KSharedPtr<RvdLogStreamImp>& ResultStream,
        /* [out] */ LogStreamDescriptor*& ResultStreamDesc);

    std::uint32_t
    UnsafeAllocateStreamInfo();

    void
    UnsafeDeallocateStreamInfo(/* [in][out] */ RvdLogStreamInformation& EntryToFree);

    ktl::StatusCode
    UnsafeAllocateLogStreamDescriptor(
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [out] */ LogStreamDescriptor*& Result);

    std::uint32_t
    SnapSafeCopyOfStreamsTable(/* [out] */ RvdLogStreamInformation* DestLocation);

    ktl::StatusCode
    StartDeleteStream(
        /* [in] */ RvdLogStreamId& LogStreamId,
        /* [out] */ KSharedPtr<RvdLogStreamImp>& ResultStreamSPtr,
        /* [out] */ LogStreamDescriptor*& ResultStream);

    void
    FinishDeleteStream(/* [in] */ LogStreamDescriptor* const LogStreamDescriptor);

    void
    StreamClosed(/* [in] */ LogStreamDescriptor& LogStreamDescriptor, /* [in] */ std::uint32_t StreamImpInstanceId);

    RvdLogLsn
    ComputeLowestUsedLsn();

    void
        ComputeUnusedFileRanges(
        /* [out] */ std::uint64_t& FromRange1,
        /* [out] */ std::uint64_t& ToRange1,
        /* [out] */ std::uint64_t& FromRange2,
        /* [out] */ std::uint64_t& ToRange2
        );

    ktl::StatusCode
    EnqueueStreamWriteOp(/* [in] */ RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue);

    void
    IncomingStreamWriteDequeueCallback(
        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    SuspendIncomingStreamWriteDequeuing();

    void
    ResumeIncomingStreamWriteDequeuing();

    ktl::StatusCode
    EnqueueCompletedStreamWriteOp(/* [in] */ RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue);

    bool
    IsIncomingStreamWriteOpQueueDispatched()
    {
        return _IncomingStreamWriteOpQueueRefCount > 0;
    }

    void
    CompletingStreamWriteLsnOrderedGateCallback(
        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    // LSN/File Space Related Utility Functions
    std::uint64_t
    ToFileAddress(/* [in] */ RvdLogLsn Lsn)
    {
        return RvdLogRecordHeader::ToFileAddress(Lsn, _LogFileLsnSpace);
    }

    std::uint64_t
    ToFileAddress(
        /* [in] */ RvdLogLsn Lsn,
        /* [in] */ std::uint32_t const SizeToMap,
        /* [out] */ std::uint32_t& FirstSegmentSize)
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
    bool _IsLogFailed;
    RvdLogConfig                    _Config;
    KAsyncEvent*                    _ShutdownEvent;
    wchar_t                           _LogType[RvdLogManager::AsyncCreateLog::MaxLogTypeLength];

    KAsyncLock                      _CreateOpenDeleteGate;      // Used to serialize all log open/close/del ops
    bool _IsOpen;
        KBlockDevice::SPtr                  _BlockDevice;               // must be !nullptr if _IsOpen
        std::uint32_t                               _LogSignature[RvdDiskLogConstants::SignatureULongs];
        alignas(8) std::uint64_t      _LogFileSize;
        alignas(8) std::uint64_t      _LogFileLsnSpace;           // total available LSN-space within _LogFileSize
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

    typedef KAsyncQueue<RvdLogStreamImp::WriteQueueEntry> AsyncWriteStreamQueue;
    typedef KAsyncOrderedGate<RvdLogStreamImp::WriteQueueEntry, RvdLogLsn> AsyncWriteStreamGate;

    KSharedPtr<KQuotaGate>                  _StreamWriteQuotaGate;

    KSharedPtr<AsyncWriteStreamQueue>       _IncomingStreamWriteOpQueue;
    // The following are protected by _IncomingStreamWriteOpQueue:
        alignas(8) std::uint64_t      _LogFileFreeSpace;          // Current available free space in the LOG
        alignas(8) std::uint64_t      _LogFileReservedSpace;      // Current reserve (against free space) in the LOG
        alignas(8) RvdLogLsn          _LowestLsn;                 // All physical space mapped below this may be reclaimed
        alignas(8) RvdLogLsn          _NextLsnToWrite;            // aka HighestLsn; active space = [_LowestLsn, _NextLsnToWrite)
                             std::atomic<std::int32_t>  _IncomingStreamWriteOpQueueRefCount;    // FALSE or > FALSE

    KSharedPtr<AsyncWriteStreamQueue::DequeueOperation> _IncomingStreamWriteDequeueOp;

    KSharedPtr<AsyncWriteStreamGate>        _CompletingStreamWriteLsnOrderedGate;
        // The following is protected by _CompletingStreamWriteLsnOrderedGate:
        alignas(8) RvdLogLsn          _HighestCompletedLsn;       // _HighestCompletedLsn < _NextLsnToWrite
        bool _CompletingStreamWriteLsnOrderedGateDispatched;

    KAsyncContextBase::CompletionCallback   _CompletingStreamWriteLsnOrderedGateCallback;
    KAsyncContextBase::CompletionCallback   _IncomingStreamWriteDequeueCallback;

public:
    // State supporting debugging
    std::atomic<std::int32_t>                           _CountOfOutstandingWrites;
    bool _DebugDisableAutoCheckpointing;
    bool _DebugDisableTruncateCheckpointing;
    bool _DebugDisableAssertOnLogFull;
    bool _DebugDisableHighestCompletedLsnUpdates;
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
    friend void ::_delete<AsyncWriteStream>(AsyncWriteStream*);
    ~AsyncWriteStream() override;

public:
    using SPtr = KSharedPtr<AsyncWriteStream>;
    using CSPtr = KSharedPtr<AsyncWriteStream const>;

    //** UserWriteOp specific API
    void
    StartWrite(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartWrite(
        /* [in] */ bool LowPriorityIO,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartReservedWrite(
        /* [in] */ std::uint64_t ReserveToUse,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartReservedWrite(
        /* [in] */ std::uint64_t ReserveToUse,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [out] */ std::uint64_t& LogSize,
        /* [out] */ std::uint64_t& LogSpaceRemaining,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
        StartReservedWrite(
        /* [in] */ bool LowPriorityIO,
        /* [in] */ std::uint64_t ReserveToUse,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;


    void
    StartForcedCheckpointWrite(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** TruncateWriteOp specific API
    void
    StartTruncation(
        /* [in] */ bool ForceTruncation,
        /* [in] */ RvdLogLsn LsnTruncationPointForStream,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr& Log,             // This is passed because TruncateWriteOps don't keep
        /* [in][optional] */ KAsyncContextBase *const ParentAsyncContext,       // a sptr ref to its Log while its ts not an active operation.
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** UpdateReservationOp specific API
    void
    StartUpdateReservation(
        /* [in] */ std::int64_t DeltaReserve,                                 // Amount to adjust the current reserve by
        /* [in][optional] */ KAsyncContextBase *const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** Test support methods
    bool
    IoWrappedEOF()
    {
        return _WriteWrappedEOF;
    }

private:
    friend class RvdLogManagerImp::RvdOnDiskLog;
    friend class RvdLogStreamImp;
    friend struct RvdLogStreamImp::WriteQueueEntry;
    friend class AsyncCreateLogStreamContextImp;
    friend class AsyncDeleteLogStreamContextImp;
    friend ktl::StatusCode RvdLogStreamImp::CreateAsyncWriteContext(/* [out] */ RvdLogStream::AsyncWriteContext::SPtr&);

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
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogStreamImp& Owner,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    static ktl::StatusCode CreateUpdateReservationAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& LogStreamDescriptor,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    void
    OnStartUpdateReservation();

    ktl::StatusCode
    OnContinueUpdateReservation();

    //** UserWriteOp specific API
    AsyncWriteStream(/* [in] */ RvdLogStreamImp* const Owner);
    AsyncWriteStream(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log, /* [in] */ LogStreamDescriptor& ForStreamDesc);

    void
    UserWriteOpCtorInit(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log);

    //** TruncateWriteOp specific API
    static ktl::StatusCode CreateTruncationAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& ForStreamDesc,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    //** PhysicalCheckPointWriteOp specific API
    static ktl::StatusCode CreateCheckpointStreamAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    AsyncWriteStream(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log);

    void
    PrepareForPhysicalCheckPointWrite(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ RvdLogLsn WriteAt,
        /* [in] */ RvdLogLsn HighestCompletedLsn,
        /* [in] */ RvdLogLsn LastCheckPointStreamLsn,
        /* [in] */ RvdLogLsn PreviousLsnInStream,
        /* [out] */ std::uint64_t& ResultingLsnSpace,
        /* [out] */ RvdLogLsn& HighestLsnGenerated);

    void
    CancelPrepareForPhysicalCheckPointWrite();

    void
    StartPhysicalCheckPointWrite(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** LogicalCheckPointWriteOp specific API
    static ktl::StatusCode CreateCheckpointRecordAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& ForStreamDesc,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    ktl::StatusCode
    PrepareForCheckPointRecordWrite(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ RvdLogLsn WriteAt,
        /* [in] */ RvdLogLsn HighestCompletedLsn,
        /* [in] */ RvdLogLsn LastCheckPointStreamLsn,
        /* [in] */ RvdLogLsn PreviousLsnInStream,
        /* [out] */ std::uint32_t& ResultingLsnSpace,
        /* [out] */ RvdLogLsn& HighestRecordLsnGenerated);

    void
    CancelPrepareForCheckPointRecordWrite();

    void
    StartCheckPointRecordWrite(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** LogicalCheckPointSegmentWriteOp specific API
    static ktl::StatusCode CreateCheckpointAsyncSegmentWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& ForStreamDesc,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    void
    StartCheckPointRecordSegmentWrite(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ RvdLogLsn WriteAt,
        /* [in] */ KIoBuffer::SPtr BaseIoBuffer,
        /* [in] */ std::uint32_t BaseIoBufferOffset,
        /* [in] */ std::uint32_t SizeToWrite,
        /* [in] */ RvdLogLsn HighestCompletedLsn,
        /* [in] */ RvdLogLsn LastCheckPointStreamLsn,
        /* [in] */ RvdLogLsn PreviousLsnInStream,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** Common imp methods
    AsyncWriteStream(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& StreamDesc,
        /* [in] */ AsyncWriteStream::Type InstanceType);

    ktl::StatusCode
    CommonCtorInit(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log);

    void
    OnStart() override;

    void
    OnCompleted() override;

    void
    DoCommonComplete(/* [in] */ ktl::StatusCode Status);

    void
    RelieveAsyncActivity();

    void
    QuantaAcquiredCompletion(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletingSubOp);

    ktl::StatusCode
    ContinueRecordWrite();

    ktl::StatusCode
    ComputePhysicalWritePlan(
        /* [in] */ KIoBuffer& CompleteRecordBuffer,
        /* [out] */ std::uint64_t& FirstSegmentFileOffset,
        /* [out] */ std::uint64_t& SecondSegmentFileOffset);

    void
    LogFileWriteCompletion(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletingSubOp);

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
    DoUserRecordWriteComplete(/* [in] */ ktl::StatusCode Status);

    void
    OnUserRecordWriteQuantaAcquired();

    ktl::StatusCode
    OnContinueUserRecordWrite();

    ktl::StatusCode
    OnUserRecordWriteCompletion();

    static void
    SubCheckpointWriteCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    ForcedCheckpointWriteCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    //*     TruncateWriteOp specific
    void
    OnStartTruncation();

    void
    OnCompletedTruncation();

    void
    OnTruncationQuantaAcquired();

    void
    DoTruncationComplete(/* [in] */ ktl::StatusCode Status);

    ktl::StatusCode
    OnContinueTruncation();

    void
    TruncateTrimComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    ReleaseTruncateActivity();

    void
    TruncateCheckPointWriteComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    TruncationCompleted();

    //*     LogicalCheckPointWriteOp specific
    void
    OnCheckPointRecordWriteStart();

    void
    DoCheckPointRecordWriteComplete(/* [in] */ ktl::StatusCode Status);

    void
    OnCheckpointSegmentWriteCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    ScheduleNextSegmentWrite(/* [in] */ AsyncWriteStream& SegWriteOp);

    //*     LogicalCheckPointSegmentWriteOp specific
    void
    OnCheckPointRecordSegmentWriteStart();

    void
    DoCheckPointRecordSegmentWriteComplete(/* [in] */ ktl::StatusCode Status);

    ktl::StatusCode
    OnCheckPointRecordSegmentWriteCompletion();

    //*     PhysicalCheckPointWriteOp specific
    void
    OnStartPhysicalCheckPointWrite();

    void
    DoPhysicalCheckPointWriteComplete(/* [in] */ ktl::StatusCode Status);

    ktl::StatusCode
    OnPhysicalCheckPointWriteCompletion();


    //** Common checkpoint-related imp methods
    ktl::StatusCode
    CommonCheckpointCtorInit();

    void
    CompleteHeaderAndStartWrites(/* [in][out] */ KIoBuffer& FullRecordBuffer, /* [in] */ std::uint32_t FullRecordSize);

private:
    WriteQueueEntry                         _WriteQueueEntry{{}, this};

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
    bool _WriteWrappedEOF;

    // Common "const" state for PhysicalCheckPointWriteOp and LogicalCheckPointWriteOp:
    KIoBuffer::SPtr                         _CommonCheckpointRecordIoBuffer;

    // PhysicalCheckPointWriteOp specific "const" state:
    KIoBufferElement::SPtr                  _PhysicalCheckpointRecordBuffer;
        RvdLogPhysicalCheckpointRecord*     _PhysicalCheckpointRecord;

    // LogicalCheckPointWriteOp specific "const" state:
    AsyncWriteStream::SPtr                  _CheckpointSegmentWriteOp0;
    AsyncWriteStream::SPtr                  _CheckpointSegmentWriteOp1;
    bool _IsInputOpQueueSuspended;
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
    bool _ForcedCheckpointWrite;
        AsyncWriteStream::SPtr              _DedicatedForcedCheckpointWriteOp;

    RvdLogAsn                               _RecordAsn;
    std::uint64_t                               _Version;
    KBuffer::SPtr                           _MetaDataBuffer;
    KIoBuffer::SPtr                         _IoBuffer;
    std::uint64_t                               _ReserveToUse;
    bool _LowPriorityIO;
    std::uint32_t                                   _WriteSize;
    std::uint64_t*                              _CurrentLogSize;
    std::uint64_t*                              _CurrentLogSpaceRemaining;

    // Per operation parameters - TruncateWriteOp:
    RvdLogLsn                               _LsnTruncationPointForStream;
    bool _ForceTruncation;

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
    bool _IsSavedAsnIndexEntryValid;
    bool _TryDeleteAsnIndexEntryOnCompletion;

    // LogicalCheckPointWriteOp per operation working state
    std::uint32_t                                   _SegmentsToWrite;
    std::uint32_t                                   _SegmentsWritten;
    std::uint32_t                                   _NextSegmentToWrite;

public:
    // Test support
    bool _WroteMultiSegmentStreamCheckpoint;

    bool _ForceStreamCheckpoint;

    // TEMP
    std::uint64_t                               _DebugFileWriteOffset0;
    std::uint32_t                                   _DebugFileWriteLength0;
    std::uint64_t                               _DebugFileWriteOffset1;
    std::uint32_t                                   _DebugFileWriteLength1;
};

//** RvdLogStreamImp::AsyncReserveStream imp
class RvdLogStreamImp::AsyncReserveStream : public RvdLogStream::AsyncReservationContext
{
    friend void ::_delete<AsyncReserveStream>(AsyncReserveStream*);
    AsyncReserveStream();
    ~AsyncReserveStream() override;

public:
    using SPtr = KSharedPtr<AsyncReserveStream>;
    using CSPtr = KSharedPtr<AsyncReserveStream const>;

    void
    StartUpdateReservation(
        /* [in] */ std::int64_t Delta,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    AsyncReserveStream(/* [in] */ RvdLogStreamImp& Owner);

private:
    void OnReserveUpdated(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& SubOp);
    void OnStart() override;

private:
    RvdLogStreamImp::SPtr                   _Owner;
    RvdLogStreamImp::AsyncWriteStream::SPtr _BackingOp;
    std::int64_t                                _Delta;
};


//** AsyncParseLogFilename
class AsyncParseLogFilename : public KAsyncContextBase
{
    friend void ::_delete<AsyncParseLogFilename>(AsyncParseLogFilename*);
    AsyncParseLogFilename();
    ~AsyncParseLogFilename() override;

public:
    using SPtr = KSharedPtr<AsyncParseLogFilename>;
    using CSPtr = KSharedPtr<AsyncParseLogFilename const>;

    static ktl::StatusCode
    Create(
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [out] */ AsyncParseLogFilename::SPtr& Result);

    void
    StartParseFilename(
        /* [in] */ std::wstring_view Filename,
        /* [out] */ KGuid& DiskId,
        /* [out] */ RvdLogId& LogId,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

private:
    void OnStart() override;
    void OnCompleted() override;

    void
    OnStartContinue();
    
    void
    OnLogFileAliasOpenComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    OnLogFileHeaderReadComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);
    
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

