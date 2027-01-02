/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogStream.cpp

    Description:
      RvdLogStream implementation.

    History:
      PengLi/Richhas        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

//** RvdLogStream base class ctor and dtor.
//
extern "C++" RvdLogStream::RvdLogStream() = default;
extern "C++" RvdLogStream::~RvdLogStream() = default;

//** RvdLogStreamImp
RvdLogStreamImp::RvdLogStreamImp(
    /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
    /* [in] */ LogStreamDescriptor& StreamDesc,
    /* [in] */ std::uint32_t UniqueInstanceId)
    : _Log(&Log),
      _LogStreamDescriptor(StreamDesc),
      _ThisInstanceId(UniqueInstanceId),
      _ReservationHeld(0),
      _TruncationCompletionEvent(nullptr)
{
      _TruncationCompletion = KAsyncContextBase::CompletionCallback(this, &RvdLogStreamImp::OnTruncationComplete);
      ktl::StatusCode      status = AsyncWriteStream::CreateUpdateReservationAsyncWriteContext(
          GetThisAllocator(), 
          Log, 
          StreamDesc, 
          _AutoCloseReserveOp);

      if (!ktl::status::succeeded(status))
      {
          SetConstructorStatus(status);
          return;
      }
}

RvdLogStreamImp::~RvdLogStreamImp()
{
    if (_ReservationHeld > 0)
    {
        // Start Auto relieve of any outstanding reserve in the background
        _AutoCloseReserveOp->StartUpdateReservation( -((std::int64_t)_ReservationHeld), nullptr, nullptr);
    }

    if (_DestructionCallback)
    {
        // There is a pending delete (from either a delete or create op - continue it now that all interest in this 
        // stream instance has been dropped
        _DestructionCallback();
    }
    else
    {
        // Report into _Log that interest in this version of the stream is closing
        _Log->StreamClosed(_LogStreamDescriptor, _ThisInstanceId);
    }
    
    ktl::Invariant(_TruncationCompletionEvent == nullptr, "_TruncationCompletionEvent == nullptr");
}

std::int64_t
RvdLogStreamImp::QueryLogStreamUsage(
   )
{
    return(_LogStreamDescriptor.LsnIndex.QueryTotalSize());
}


void
RvdLogStreamImp::QueryLogStreamType(/* [out] */ RvdLogStreamType& LogStreamType)
{
    LogStreamType = _LogStreamDescriptor.Info.LogStreamType;
}
    
void
RvdLogStreamImp::QueryLogStreamId(/* [out] */ RvdLogStreamId& LogStreamId)
{
    LogStreamId = _LogStreamDescriptor.Info.LogStreamId;
}
    
ktl::StatusCode
RvdLogStreamImp::QueryRecordRange(
    /* [out][optional] */ RvdLogAsn* const LowestAsn,
    /* [out][optional] */ RvdLogAsn* const HighestAsn,
    /* [out][optional] */ RvdLogAsn* const LogTruncationAsn)
{
    RvdLogAsn low;
    RvdLogAsn high;

    _LogStreamDescriptor.GetAsnRange(low, high);

    if (LowestAsn != nullptr)
    {
        *LowestAsn = low;
    }
    if (HighestAsn != nullptr)
    {
        *HighestAsn = high;
    }
    if (LogTruncationAsn != nullptr)
    {
        *LogTruncationAsn = _LogStreamDescriptor.TruncationPoint.Get();
    }

    return ktl::status::success;
}

ktl::StatusCode
RvdLogStreamImp::QueryRecord(
    /* [in][out] */ RvdLogAsn& RecordAsn,
    /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out][optional] */ RecordDisposition* const Disposition,
    /* [out][optional] */ std::uint32_t* const IoBufferSize,
    /* [out][optional] */ std::uint64_t* const DebugInfo1)
{
    std::uint64_t v;
    RecordDisposition rd;
    RvdLogLsn lsn;
    std::uint32_t ioSize;

    switch(Type)
    {
        case RvdLogStream::AsyncReadContext::ReadExactRecord:
        {
            _LogStreamDescriptor.AsnIndex.GetAsnInformation(RecordAsn, v, rd, lsn, ioSize);
            break;
        }

        case RvdLogStream::AsyncReadContext::ReadNextRecord:
        {
            _LogStreamDescriptor.AsnIndex.GetNextAsnInformationFromNearest(RecordAsn, v, rd, lsn, ioSize);
            break;
        }

        case RvdLogStream::AsyncReadContext::ReadPreviousRecord:
        {
            _LogStreamDescriptor.AsnIndex.GetPreviousAsnInformationFromNearest(RecordAsn, v, rd, lsn, ioSize);
            break;
        }

        case RvdLogStream::AsyncReadContext::ReadContainingRecord:
        {
            _LogStreamDescriptor.AsnIndex.GetContainingAsnInformation(RecordAsn, v, rd, lsn, ioSize);
            break;
        }

        default:
        {
            return(ktl::status::invalid_parameter);
        }
    }

    if (Version != nullptr)
    {
        *Version = v;
    }
    if (Disposition != nullptr)
    {
        *Disposition = rd;
    }
    if (IoBufferSize != nullptr)
    {
        *IoBufferSize = ioSize;
    }
    if (DebugInfo1 != nullptr)
    {
        *DebugInfo1 = lsn.Get();
    }

    return ktl::status::success;
}

ktl::StatusCode
RvdLogStreamImp::QueryRecord(
    /* [in] */ RvdLogAsn RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out][optional] */ RecordDisposition* const Disposition,
    /* [out][optional] */ std::uint32_t* const IoBufferSize,
    /* [out][optional] */ std::uint64_t* const DebugInfo1)
{
    return(QueryRecord(RecordAsn,
                         RvdLogStream::AsyncReadContext::ReadExactRecord,
                         Version,
                         Disposition,
                         IoBufferSize,
                         DebugInfo1));
}

ktl::StatusCode
RvdLogStreamImp::QueryRecords(
    /* [in] */ RvdLogAsn LowestAsn,
    /* [in] */ RvdLogAsn HighestAsn,
    /* [in] */ KArray<RecordMetadata>& ResultsArray)
{
    ResultsArray.Clear();
    return _LogStreamDescriptor.AsnIndex.GetEntries(LowestAsn, HighestAsn, ResultsArray);
}

ktl::StatusCode
RvdLogStreamImp::DeleteRecord(
    /* [in] */ RvdLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version)
{
    ktl::StatusCode status;
    RvdLogLsn minStreamLsnTruncationPoint = RvdLogLsn::Null();

    status = _LogStreamDescriptor.AsnIndex.TryRemoveForDelete(RecordAsn, Version, minStreamLsnTruncationPoint);
    
    if (ktl::status::succeeded(status))
    {
        //
        // If the ASN was successfully removed and the LSN truncation point advances then there is LSN
        // space that can be cleaned up. In that case initiate a truncation write operation to cause that
        // space to be freed. Note that we can only advance if the ASN removed has an LSN that is lower 
        // than all other records otherwise there are records below the one deleted that can't be removed.
        //
        RvdLogLsn lowestLsnOfHigherASNs = _LogStreamDescriptor.AsnIndex.GetLowestLsnOfHigherASNs(_LogStreamDescriptor.Info.NextLsn);
        if (minStreamLsnTruncationPoint < lowestLsnOfHigherASNs.Get())
        {
            if (_LogStreamDescriptor.LsnTruncationPointForStream.SetIfLarger(minStreamLsnTruncationPoint))
            {
                InitiateTruncationWrite();
            }
        }
    }
    return(status);
}

ktl::StatusCode
RvdLogStreamImp::SetTruncationCompletionEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal)
{
    {
        std::lock_guard guard(_ThisLock);
        if ((_TruncationCompletionEvent != nullptr) && (EventToSignal != nullptr))
        {
            return ktl::status::object_name_collision;
        }

        _TruncationCompletionEvent = EventToSignal;
    }

    return ktl::status::success;
}


void
RvdLogStreamImp::InitiateTruncationWrite(
)
{
    if (++_LogStreamDescriptor.StreamTruncateWriteOpsRequested == 1)
    {
        // This thread has responsibility to start a real truncation process
        AddRef();               // #1 used to protect the truncation completion callback
        
#ifdef EXTRA_TRACING
        KDbgCheckpointWDataInformational(static_cast<KActivityId>(_LogStreamDescriptor.Info.LogStreamId.Get().Data1), "TRUNC** start truncation op", ktl::status::success,
                            (std::uint64_t)this,
                            (std::uint64_t)_LogStreamDescriptor.LsnTruncationPointForStream.Get(),
                            (std::uint64_t)0,
                            (std::uint64_t)0);
#endif
        
        ++_Log->_CountOfOutstandingWrites;
        _LogStreamDescriptor.StreamTruncateWriteOp->StartTruncation(
            false,                         // Truncation may be skipped if not freeing any space
            _LogStreamDescriptor.LsnTruncationPointForStream.Get(),
            _Log,
            nullptr,
            _TruncationCompletion);

        // Continues @ OnTruncationComplete
    } else {
#ifdef EXTRA_TRACING
        KDbgCheckpointWDataInformational(static_cast<KActivityId>(_LogStreamDescriptor.Info.LogStreamId.Get().Data1), "TRUNC** truncation already in progress", ktl::status::success,
                            (std::uint64_t)this,
                            (std::uint64_t)_LogStreamDescriptor.LsnTruncationPointForStream.Get(),
                            (std::uint64_t)0,
                            (std::uint64_t)0);
#endif
    }
}

void
RvdLogStreamImp::TruncateBelowVersion(
    /* [in] */ RvdLogAsn NewTruncationPoint,
    /* [in] */ std::uint64_t Version)
{
    //
    // First check if the truncation is going to truncate any records at that LSN or
    // below that have a higher Version
    //
    bool b;
    std::uint64_t higherVersion;

    b = _LogStreamDescriptor.AsnIndex.CheckForRecordsWithHigherVersion(NewTruncationPoint, Version, higherVersion);
    if (!b)
    {
        Truncate(NewTruncationPoint, NewTruncationPoint);
    } else {
#ifdef EXTRA_TRACING
        KDbgCheckpointWDataInformational(static_cast<KActivityId>(_LogStreamDescriptor.Info.LogStreamId.Get().Data1), "TRUNC** skip truncation due to higher version", ktl::status::success,
                            (std::uint64_t)this,
                            (std::uint64_t)NewTruncationPoint.Get(),
                            (std::uint64_t)Version,
                            (std::uint64_t)higherVersion);
#endif
    }
}

void
RvdLogStreamImp::Truncate(
    /* [in] */ RvdLogAsn NewTruncationPoint,
    /* [in] */ RvdLogAsn PreferredTruncationPoint)
{
    static_cast<void>(PreferredTruncationPoint);
    
    // BUG, richhas, xxxxx, add selector to choose a value from [PreferredTruncationPoint, NewTruncationPoint]
    //                      
    // The POR is that the physical log will maintain a "Truncation Criticality Meter" that will produce a 
    // value from -1..1 that can be used to produce a truncation point in the interval of 
    // [PreferredTruncationPoint, NewTruncationPoint]; with -1 producing PreferredTruncationPoint and a value of 1
    // producing NewTruncationPoint; and with 0 producing the value close to 
    // (NewTruncationPoint-PreferredTruncationPoint) / 2. 
    //
    // This Log "Meter" will be based fundementally on the difference between the rates of new LSN space allocation
    // and deallocation (LSN space truncation rate). In addition this Meter will be biased (amplified) by the by the
    // amount of free LSN space such that as the free space moves toward 0 the Meter is biased more 
    // and more (exponentially) toward producing a 1.
    // 
    ktl::DebugAssert([&] { return NewTruncationPoint >= PreferredTruncationPoint; });

    //
    // Ensure this is not called after the RvdLogStreamImp has been destructed
    //
    ktl::Invariant(this->_RefCount != 0, "this->_RefCount != 0");

    if (_LogStreamDescriptor.Truncate(NewTruncationPoint))
    {
        InitiateTruncationWrite();
    }
}

void
RvdLogStreamImp::OnTruncationComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase&       CompletingSubOp)
//
// Continued from Truncate
{
    static_cast<void>(Parent);

    {
        std::lock_guard guard(_ThisLock);
        if (_TruncationCompletionEvent != nullptr)
        {
            _TruncationCompletionEvent->SetEvent();
        }
    }
    
    if (!ktl::status::succeeded(CompletingSubOp.Status()))
    {
         KTraceFailedAsyncRequest(CompletingSubOp.Status(), &CompletingSubOp, 0, 0);
    }

    CompletingSubOp.Reuse();

    ktl::Invariant(_LogStreamDescriptor.StreamTruncateWriteOpsRequested > 0,
        "_LogStreamDescriptor.StreamTruncateWriteOpsRequested > 0");
    if (--_LogStreamDescriptor.StreamTruncateWriteOpsRequested > 0)
    {
        // More work to to do - reduce StreamTruncateWriteOpsRequested to 1
        auto& pending = _LogStreamDescriptor.StreamTruncateWriteOpsRequested;
        pending.fetch_sub(pending.load() - 1);

        // Start next truncation op on this stream
        _LogStreamDescriptor.StreamTruncateWriteOp->StartTruncation(
            false,                         // Truncation may be skipped if not freeing any space
            _LogStreamDescriptor.LsnTruncationPointForStream.Get(),
            _Log, 
            nullptr,
            _TruncationCompletion);

        // Continued @ OnTruncationComplete
        return;     
    }

    --_Log->_CountOfOutstandingWrites;
    Release();          // Reverse #1 in Truncate() above
}

//** Test support API
void
RvdLogStreamImp::GetPhysicalExtent(/* [out] */ RvdLogLsn& Lowest, /* [out] */ RvdLogLsn& Highest)
{
    Lowest = _LogStreamDescriptor.Info.LowestLsn;
    Highest = _LogStreamDescriptor.Info.NextLsn;
}
