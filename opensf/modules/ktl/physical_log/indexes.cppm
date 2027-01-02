/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.physical_log.indexes

    Description:
      Physical log record indexes and state snapshots.

    History:
      PengLi, Richhas    22-Oct-2010         Initial version.

--*/

export module opensf.ktl.physical_log.indexes;
import std;
export import opensf.ktl.physical_log.format;

export {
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

    inline std::uint32_t
    ComputeTotalRecordSizeOnDisk(/* [in] */ std::uint32_t HeaderAndMetaDataSize, /* [in] */ std::uint32_t IoBufferSize)
    {
        HeaderAndMetaDataSize = RvdDiskLogConstants::RoundUpToBlockBoundary(HeaderAndMetaDataSize);
        ktl::DebugAssert([&] { return ((IoBufferSize + HeaderAndMetaDataSize) % RvdDiskLogConstants::BlockSize) == 0; });

        return IoBufferSize + HeaderAndMetaDataSize;
    }

    inline void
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

    inline RvdLogAsn const    GetAsn()            { return _MappingEntry.RecordAsn; }
    inline RvdLogLsn const    GetLsn()            { return _MappingEntry.RecordLsn; }
    inline std::uint64_t const    GetVersion()        { return _MappingEntry.RecordAsnVersion; }
    inline RvdLogStream::RecordDisposition
                                GetDisposition()    { return _Disposition; }
    inline std::uint32_t              GetIoBufferSizeHint()
                                                    { return _MappingEntry.IoBufferSizeHint; }
    inline bool IsIndexedByAsn()    { return _AsnIndexEntryLinks.IsInserted(); }
    inline void               SetLowestLsnOfHigherASNs(/* [in] */ RvdLogLsn Value)   { _LowestLsnOfHigherASNs = Value; }
    inline RvdLogLsn          GetLowestLsnOfHigherASNs()                  { return _LowestLsnOfHigherASNs; }

#if DBG
    std::uint64_t          DebugContext;
#endif

public:
    class SavedState
    {
    public:

        SavedState();

        inline RvdLogStream::RecordDisposition
        GetDisposition()
        {
            return _Disposition;
        }

        inline
        AsnLsnMappingEntry&
        GetMappingEntry()
        {
            return _MappingEntry;
        }

        inline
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

    inline void SetAsn(/* [in] */ RvdLogAsn Asn)            { _MappingEntry.RecordAsn = Asn; }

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

    std::uint32_t inline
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

    inline void
    UnsafeAccountForNewItem(/* [in] */ RvdLogStream::RecordDisposition Disposition)
    {
        _CountsOfDispositions[Disposition]++;
        ktl::DebugAssert([&] { return (_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count(); });
    }

    inline void
    UnsafeAccountForRemovedItem(/* [in] */ RvdLogStream::RecordDisposition Disposition)
    {
        _CountsOfDispositions[Disposition]--;
        ktl::DebugAssert([&] { return (_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count(); });
    }

    inline void
    UnsafeAccountForChangedDisposition(
        /* [in] */ RvdLogStream::RecordDisposition OldDisposition,
        /* [in] */ RvdLogStream::RecordDisposition NewDisposition)
    {
        _CountsOfDispositions[OldDisposition]--;
        _CountsOfDispositions[NewDisposition]++;
        ktl::DebugAssert([&] { return (_CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPending] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionNone] +
                 _CountsOfDispositions[RvdLogStream::RecordDisposition::eDispositionPersisted]) == _Table.Count(); });
    }

    static inline bool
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
}
