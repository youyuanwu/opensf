/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.physical_log.format

    Description:
      Physical log geometry and on-disk records.

    History:
      PengLi, Richhas    22-Oct-2010         Initial version.

--*/

export module opensf.ktl.physical_log.format;
import std;
export import opensf.ktl.physical_log;

export {
// Strong id and scalar types used in the implementation
class LogFormatSignature : public KStrongType<LogFormatSignature, KGuid>
{
public:
    using KStrongType::KStrongType;
    LogFormatSignature() {}
    ~LogFormatSignature() {}
};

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
    static std::uint16_t const             SignatureULongs = 4;
    static std::uint16_t const             MaxCreationPathSize = 512;
    static std::uint32_t const              BlockSize = 4 * 1024;
    static std::uint32_t const              MasterBlockSize = BlockSize;

    // Directory and file name strings:
    //      Log file names have the following format: "Log{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}.log"
    //                                                 0123456789012345678901234567890123456789012345
    static inline wchar_t const&  DirectoryName() {return *(L"/RvdLog/");}
    static inline wchar_t const&  RawDirectoryName() {return *(L"RvdLog/");}
    static inline wchar_t const&  RawDirectoryNameStr() {return *(L"RvdLog");}
    static inline wchar_t const&  NamePrefix()    {return *(L"Log");}
    static std::uint32_t const              NamePrefixSize = 3;
    static inline wchar_t const&  NameExtension() {return *(L".log");}
    static std::uint32_t const              NameExtensionSize = 4;
    static std::uint32_t const              LogFileNameLength = 45;
    static std::uint32_t const              LogFileNameGuidOffset = 3;
    static std::uint32_t const              LogFileNameExtensionOffset = 41;
    static std::uint32_t const              LogFileNameGuidStrLength = LogFileNameExtensionOffset - LogFileNameGuidOffset;

    //** Well known KGuid values
    // Special Free StreamInfo StreamId GUID: {00000000-0000-0000-0000-000000000000}
    static RvdLogStreamId const&    FreeStreamInfoStreamId()
    {
        static RvdLogStreamId const freeStreamInfoStreamId{KGuid{}};
        return freeStreamInfoStreamId;
    }

    // Special Invalid StreamId GUID: {00000000-0000-0000-0000-000000000001}
    static RvdLogStreamId const&    InvalidLogStreamId()
    {
        static RvdLogStreamId const invalidStreamId{KGuid{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}};
        return invalidStreamId;
    }

    // Special StreamType used to indicate a stream is being deleted: {00000000-0000-0000-0000-000000000002}
    static RvdLogStreamType const&  DeletingStreamType()
    {
        static RvdLogStreamType const deletingStreamType{KGuid{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2}};
        return deletingStreamType;
    }

    // A valid log master block must have this GUID: {1F1B95F3-4563-4530-A26A-8E17436EDE58}
    static LogFormatSignature const&    LogFormatGuid()
    {
        static LogFormatSignature const logFormatGuid{
            KGuid{0x1f1b95f3, 0x4563, 0x4530, 0xa2, 0x6a, 0x8e, 0x17, 0x43, 0x6e, 0xde, 0x58}};
        return logFormatGuid;
    }

    // All internal checkpoint records use this GUID: {C9DC46E5-B669-4a25-A9E2-0DFF3D95C163}
    // as their LogStreamId.
    static RvdLogStreamId const&    CheckpointStreamId()
    {
        static RvdLogStreamId const checkpointStreamId{
            KGuid{0xc9dc46e5, 0xb669, 0x4a25, 0xa9, 0xe2, 0x0d, 0xff, 0x3d, 0x95, 0xc1, 0x63}};
        return checkpointStreamId;
    }

    // All internal checkpoint records use this GUID: {4D92BFD4-169D-4cd7-8229-9E9BA0108D67}
    // as their LogStreamId.
    static RvdLogStreamType const&    CheckpointStreamType()
    {
        static RvdLogStreamType const checkpointStreamType{
            KGuid{0x4d92bfd4, 0x169d, 0x4cd7, 0x82, 0x29, 0x9e, 0x9b, 0xa0, 0x10, 0x8d, 0x67}};
        return checkpointStreamType;
    }

    // Log records of this stream are valid but do not contain any real data.
    // They are used to fill holes in the log. GUID: {522A951E-C4CF-409b-A952-6D5C98660476}
    static RvdLogStreamId const&    DummyStreamId()
    {
        static RvdLogStreamId const dummyStreamId{
            KGuid{0x522a951e, 0xc4cf, 0x409b, 0xa9, 0x52, 0x6d, 0x5c, 0x98, 0x66, 0x04, 0x76}};
        return dummyStreamId;
    }

    // Dummy stream type. GUID: {EBB58FCA-9D68-498b-A8C9-96C125B7A271}
    static inline RvdLogStreamType const&    DummyStreamType()
    {
        static RvdLogStreamType const dummyStreamType{
            KGuid{0xebb58fca, 0x9d68, 0x498b, 0xa8, 0xc9, 0x96, 0xc1, 0x25, 0xb7, 0xa2, 0x71}};
        return dummyStreamType;
    }

    //
    // RvdOnDiskLog uses the diskId and logId as keys for identifying the logs. As Linux does not have a
    // concept of a diskId, we define a hardcoded disk id used on linux platform.
    //
    static inline opensf::guid const&    HardCodedVolumeGuid()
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

    static std::uint32_t inline
    ToNumberOfBlocks(/* [in] */ std::uint32_t SizeInBytes)
    {
        return (SizeInBytes + (BlockSize - 1)) / BlockSize;
    }

    static std::uint32_t inline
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
    inline RvdLogOnDiskConfig();
    inline void Set(/* [in] */ RvdLogOnDiskConfig& Other);
    inline RvdLogOnDiskConfig(/* [in] */ RvdLogOnDiskConfig& Other);
    inline std::uint32_t GetMaxNumberOfStreams();
    inline std::uint32_t GetMaxRecordSize();
    inline std::uint32_t GetMaxQueuedWriteDepth();
    inline bool Is4KBoundary(/* [in] */ std::uint32_t ValueInQuestion);
    inline std::uint64_t GetMinFileSize();
    inline std::uint64_t GetCheckpointInterval();
    inline std::uint64_t GetStreamCheckpointInterval();
    inline bool IsValidConfig();
    inline bool IsValidConfig(/* [in] */ std::uint64_t FileSize);
    inline std::uint32_t GetMaxMetadataSize();
    inline std::uint32_t GetMaxIoBufferSize();
    inline std::uint32_t GetMaxUserMetadataSize();
    inline std::uint64_t GetMinFreeSpace();
    inline bool operator==(/* [in] */ RvdLogOnDiskConfig& Other);
    inline bool operator!=(/* [in] */ RvdLogOnDiskConfig& Other);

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
    inline RvdLogConfig();
    inline RvdLogConfig(/* [in] */ RvdLogOnDiskConfig& OnDiskConfig);
    inline RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth);
    inline RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize = _DefaultMaxRecordSize);
    inline std::uint32_t const MaxUserRecordSize();

private:
    inline static void Init(/* [in] */ RvdLogConfig& This, /* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth);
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
        static RvdLogLsn const maxLsn(std::numeric_limits<std::int64_t>::max());
        return maxLsn;
    }

    bool
    IsNull()
    {
        return (*this) == Null();
    }

    inline RvdLogLsn
    operator+=(/* [in] */ const std::int64_t Right)
    {
        ktl::DebugAssert([&] { return Right > Null().Get(); });
        if (Right != 0) { atomic_value().fetch_add(Right); }
        return Get();
    }

    inline RvdLogLsn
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
        ktl::DebugAssert([&] { return Lsn1 > HighestCompletedLsn1; });
        ktl::DebugAssert([&] { return Lsn1 > PrevLsnInLogStream1; });
        ktl::DebugAssert([&] { return Lsn1 > LastCheckPointLsn1; });

        this->Lsn = Lsn1;
        this->HighestCompletedLsn = HighestCompletedLsn1;
        this->LastCheckPointLsn = LastCheckPointLsn1;
        this->PrevLsnInLogStream = PrevLsnInLogStream1;
    }

    static std::uint64_t inline
    ToFileAddress(/* [in] */ RvdLogLsn Lsn, /* [in] */ std::uint64_t LogFileLsnSpace)
    // Convert the given Lsn with in the provided LogFileLsnSpace into the mapped file offest.
    //
    {
        ktl::DebugAssert([&] { return (Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()); });
        return (Lsn.Get() % LogFileLsnSpace) + RvdDiskLogConstants::BlockSize; // Allow for log header
    }

    static std::uint64_t inline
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
        ktl::DebugAssert([&] { return (Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()); });
        ktl::DebugAssert([&] { return SizeToMap <= LogFileLsnSpace; });

        std::uint64_t lsnSpaceOffset = Lsn.Get() % LogFileLsnSpace;
        std::uint64_t longFirstSegmentSize = ((lsnSpaceOffset + SizeToMap) > LogFileLsnSpace) ? (LogFileLsnSpace - lsnSpaceOffset)
                                                                                           : SizeToMap;
        ktl::Invariant(longFirstSegmentSize <= std::numeric_limits<std::uint32_t>::max(), "longFirstSegmentSize <= UINT32_MAX");
        FirstSegmentSize = (std::uint32_t)longFirstSegmentSize;
        return lsnSpaceOffset + RvdDiskLogConstants::BlockSize; // Allow for log header
    }

    static std::uint64_t inline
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
        ktl::DebugAssert([&] { return (Lsn >= RvdLogLsn::Min()) && (Lsn < RvdLogLsn::Max()); });
        ktl::DebugAssert([&] { return SizeToMap <= LogFileLsnSpace; });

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
    std::uint32_t inline
    GetSizeOfUserMetaData()
    {
        ktl::DebugAssert([&] { return MetaDataSize >= (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader)); });
        std::uint32_t       result = MetaDataSize - (sizeof(RvdLogUserRecordHeader) - sizeof(RvdLogRecordHeader));
        return result;
    }

    std::uint32_t static inline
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
    static std::uint32_t inline
    GetMaxSinglePartRecordSize(/* [in] */ RvdLogConfig& Config)
    {
        return Config.GetMaxMetadataSize();
    };

    //static ULONG const MaxMultiPartRecordSize = MaxSinglePartRecordSize / 2;
    static std::uint32_t inline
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

        ktl::DebugAssert([&] { return (totalSize % RvdDiskLogConstants::BlockSize) == 0; });
        ktl::Invariant(totalSize <= std::numeric_limits<std::uint32_t>::max(), "totalSize <= UINT32_MAX");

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
        ktl::Invariant(records == 1, "records == 1");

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


}

//** On disk log file configuration structure all-inline implementation
inline
RvdLogOnDiskConfig::RvdLogOnDiskConfig()
    :   _MaxNumberOfStreams(_DefaultMaxNumberOfStreams),
        _MaxRecordSize(_DefaultMaxRecordSize),
        _MaxQueuedWriteDepth(_DefaultMaxQueuedWriteDepth),
        _Filler0(0)
{
    ktl::DebugAssert([&] { return IsValidConfig(); });
}

inline void
RvdLogOnDiskConfig::Set(/* [in] */ RvdLogOnDiskConfig& Other)
{
    _MaxNumberOfStreams = Other._MaxNumberOfStreams;
    _MaxRecordSize = Other._MaxRecordSize;
    _MaxQueuedWriteDepth = Other._MaxQueuedWriteDepth;
    _Filler0 = Other._Filler0;
    ktl::Invariant(IsValidConfig(), "IsValidConfig()");
}

inline
RvdLogOnDiskConfig::RvdLogOnDiskConfig(/* [in] */ RvdLogOnDiskConfig& Other)
{
    Set(Other);
}

inline bool
RvdLogOnDiskConfig::Is4KBoundary(/* [in] */ std::uint32_t ValueInQuestion)
{
    return (ValueInQuestion & 0xFFF) == 0;
}

inline bool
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
        (GetCheckpointInterval() <= std::numeric_limits<std::int64_t>::max()) &&
        (GetStreamCheckpointInterval() <= std::numeric_limits<std::int64_t>::max()) &&
        (GetCheckpointInterval() >= _MaxQueuedWriteDepth) &&
        (GetStreamCheckpointInterval() >= _MaxQueuedWriteDepth) &&
        (RvdLogPhysicalCheckpointRecord::ComputeMaxSizeOnDisk(this) <= _MaxQueuedWriteDepth);
}

inline bool
RvdLogOnDiskConfig::IsValidConfig(/* [in] */ std::uint64_t FileSize)
{
    return IsValidConfig() && (FileSize >= GetMinFileSize());
}

inline std::uint32_t
RvdLogOnDiskConfig::GetMaxNumberOfStreams()
{
    return _MaxNumberOfStreams;
}

inline std::uint32_t
RvdLogOnDiskConfig::GetMaxRecordSize()
{
    return _MaxRecordSize;
}

inline std::uint32_t
RvdLogOnDiskConfig::GetMaxQueuedWriteDepth()
{
    return _MaxQueuedWriteDepth;
}

inline std::uint64_t
RvdLogOnDiskConfig::GetMinFileSize()
{
    return _MinMaxRecordsPerFile * _MaxRecordSize;
}

inline std::uint64_t
RvdLogOnDiskConfig::GetCheckpointInterval()
{
    return (std::uint64_t)_MaxRecordSize * _DefaultMaxRecordsPerCheckpointInterval;
}

inline std::uint64_t
RvdLogOnDiskConfig::GetStreamCheckpointInterval()
{
    return (std::uint64_t)_MaxRecordSize * _DefaultMaxRecordsPerStreamCheckpointInterval;
}

// Max allowed metadata and IO buffer size of a log record.
inline std::uint32_t
RvdLogOnDiskConfig::GetMaxMetadataSize()
{
    return _MaxRecordSize / _DefaultMaxRecordMetadataFactor;
}

inline std::uint32_t
RvdLogOnDiskConfig::GetMaxIoBufferSize()
{
    return _MaxRecordSize - RvdDiskLogConstants::BlockSize;
}

// Max allowed user record limits
inline std::uint32_t
RvdLogOnDiskConfig::GetMaxUserMetadataSize()
{
    return GetMaxMetadataSize() - RvdDiskLogConstants::BlockSize;
}

// Minimal reserved free space for copy-forward.
inline std::uint64_t
RvdLogOnDiskConfig::GetMinFreeSpace()
{
    return (std::int64_t)_MaxRecordSize * 2;
}

inline bool
RvdLogOnDiskConfig::operator==(/* [in] */ RvdLogOnDiskConfig& Other)
{
    return  (_MaxRecordSize == Other._MaxRecordSize)                &&
            (_MaxQueuedWriteDepth == Other._MaxQueuedWriteDepth)    &&
            (_MaxNumberOfStreams == Other._MaxNumberOfStreams)      &&
            (_Filler0 == 0);
}

inline bool
RvdLogOnDiskConfig::operator!=(/* [in] */ RvdLogOnDiskConfig& Other)
{
    return !(*this == Other);
}


//** In-memory version of RvdLogOnDiskConfig - w/soft error detection and indication via KObject::Status()
inline void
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

inline
RvdLogConfig::RvdLogConfig()
{
    ktl::DebugAssert([&] { return ktl::status::succeeded(Status()); });
}

inline
RvdLogConfig::RvdLogConfig(/* [in] */ RvdLogOnDiskConfig& OnDiskConfig)
{
    Init(
        *this,
        OnDiskConfig.GetMaxNumberOfStreams(),
        OnDiskConfig.GetMaxRecordSize(),
        OnDiskConfig.GetMaxQueuedWriteDepth());
}

inline
RvdLogConfig::RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize, /* [in] */ std::uint32_t MaxQueuedWriteDepth)
{
    Init(*this, Streams, MaxRecordSize, MaxQueuedWriteDepth);
}

inline
RvdLogConfig::RvdLogConfig(/* [in] */ std::uint32_t Streams, /* [in] */ std::uint32_t MaxRecordSize)
{
    Init(*this, Streams, MaxRecordSize, MaxRecordSize);
}

inline std::uint32_t const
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
export struct RvdLogMasterBlock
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
