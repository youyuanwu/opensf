/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncCreateLog.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;
import opensf.ktl.volume;
import opensf.os.file;

//** CreateLog Implementation
ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncCreateLog(/* [out] */ AsyncCreateLog::SPtr& Context)
{
    Context = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncCreateLog(this);
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }
    return status;    
}

RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::AsyncCreateLog(
    RvdLogManagerImp::RvdOnDiskLog::SPtr Owner)
    :   _Owner(std::move(Owner))
{
}

RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::~AsyncCreateLog()
{
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::StartCreateLog(
    /* [in] */ RvdLogConfig& Config,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t const LogSize,
    /* [in] */ bool hasCustomPath,
    /* [in] */ std::uint32_t CreationFlags,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _ConfigParams = Config;
    _CreationFlags = CreationFlags;
    _HasCustomPath = hasCustomPath;

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::DoComplete(/* [in] */ ktl::StatusCode Status)
{
    if (!_Owner->_IsOpen)
    {
        // Only perserve an underlying open _BlockDevice if we achieved "mounted"
        // state - see FlushComplete() for the (only) successful creation path exit.
        _Owner->_BlockDevice.Reset();
    }

    ReleaseLock(_Owner->_CreateOpenDeleteGate);
    Complete(Status);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::OnStart()
//
//  Continued from StartCreateLog
{
    // Validate creation parameters
    //
    if (!ktl::status::succeeded(_ConfigParams.Status()))
    {
        KTraceFailedAsyncRequest(_ConfigParams.Status(), this, 0, 0);
        Complete(_ConfigParams.Status());
        return;
    }

    if ((_LogSize < 0) || ((std::uint64_t)_LogSize < _ConfigParams.GetMinFileSize()))
    {
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, this, _LogSize, _ConfigParams.GetMinFileSize());
        Complete(ktl::status::invalid_parameter);
        return;
    }

    if ((_LogSize % RvdDiskLogConstants::BlockSize) != 0)
    {
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, this, _LogSize, RvdDiskLogConstants::BlockSize);
        Complete(ktl::status::invalid_parameter);
        return;
    }

    _Owner->_CreationFlags = _CreationFlags;

    _LogSize = (((_LogSize + _ConfigParams.GetMaxQueuedWriteDepth() - 1) 
                / _ConfigParams.GetMaxQueuedWriteDepth()) 
                * _ConfigParams.GetMaxQueuedWriteDepth())
                    + (2 * RvdDiskLogConstants::MasterBlockSize);

    AcquireLock(
        _Owner->_CreateOpenDeleteGate, 
        LockAcquiredCallback(this, &AsyncCreateLog::GateAcquireComplete));
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::GateAcquireComplete(
    /* [in] */ std::uint8_t IsAcquired,
    /* [in] */ KAsyncLock& LockAttempted)
//
// Continues from OnStart()
{
    static_cast<void>(LockAttempted);

    if (!IsAcquired)
    {
        // Reacquire attempt
        AcquireLock(
            _Owner->_CreateOpenDeleteGate, 
            LockAcquiredCallback(this, &AsyncCreateLog::GateAcquireComplete));

        return;
    }

    // NOTE: Beyond this point all completion MUST be done thru DoComplete() - must release _Owner->_CreateOpenDeleteGate
    if (_Owner->_IsOpen)
    {
        DoComplete(ktl::status::object_name_collision);
        return;
    }

    ktl::DebugAssert([&] { return _Owner->_Streams.IsEmpty(); });


    //
    // Try and create the Log directory
    //
    std::wstring_view directory(&RvdDiskLogConstants::DirectoryName());
    if (_HasCustomPath)
    {
        std::wstring_view path = _Owner->_FullyQualifiedLogName;
        auto separator = opensf::os::native_path_syntax.last_separator(path);
        if (separator == path.npos)
        {
            DoComplete(ktl::status::invalid_parameter);
            return;
        }
        if (separator == opensf::os::native_path_syntax.volume_length(path))
        {
            OnLogDirCreateComplete();
            return;
        }
        directory = path.substr(0, separator + 1);
    }

    auto status = KVolumeNamespace::CreateDirectory(
        directory,
        GetThisAllocator(),
        CompletionCallback(this, &AsyncCreateLog::LogDirCreateComplete),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoComplete(status);
    }

    // Continued @LogDirCreateComplete()
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::LogDirCreateComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continues from GateAcquireComplete()
{
    static_cast<void>(Parent);

    ktl::StatusCode            status = CompletingSubOp.Status();

    if (!ktl::status::succeeded(status))
    {
        if (status != ktl::status::object_name_collision)
        {
             DoComplete(status);
             return;
        }

        // Directory was already present
    }
    // Continued @OnLogDirCreateComplete
    OnLogDirCreateComplete();
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::OnLogDirCreateComplete(
)
{
    ktl::StatusCode status;

    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });
    // BUG, richhas, xxxxx, consider making sure that there is zero chance that an old (deleted)
    //                      log file could be re-allocated into the exactly the file being created
    //                      below. We should make sure that the header of the file is zeroed (or written)
    //                      before the length is set; allocating the entire file.

    // Start the creation process
    status = _Owner->CompleteActivation(_ConfigParams);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    bool useSparseFile = ((_CreationFlags & RvdLogManager::AsyncCreateLog::FlagSparseFile) == RvdLogManager::AsyncCreateLog::FlagSparseFile) ? true : false;
    std::uint32_t createOptions = (useSparseFile ? static_cast<std::uint32_t>(KBlockFile::eNoIntermediateBuffering) : 0) |
                                           static_cast<std::uint32_t>(KBlockFile::CreateOptions::eShareRead);
    
    // Start creation of the actual log file
    status = KBlockDevice::CreateDiskBlockDevice(
        _Owner->_DiskId,
        _LogSize,
        true,
        true,
        _Owner->_FullyQualifiedLogName,
        _Owner->_BlockDevice,
        CompletionCallback(this, &AsyncCreateLog::LogFileCreateComplete),
        this,
        GetThisAllocator(),
        KTL_TAG_LOGGER,
        useSparseFile,
        static_cast<KBlockFile::CreateOptions>(createOptions));

    if (!K_ASYNC_SUCCESS(status))
    {
        DoComplete(status);
    }

    // Continued @LogFileCreateComplete
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::LogFileCreateComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continues from LogDirCreateComplete()
{
   static_cast<void>(Parent);

    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });
    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // CreateDiskBlockDevice() failed
        DoComplete(status);
        return;
    }

    ktl::DebugAssert([&] { return _Owner->_BlockDevice != nullptr; });
    union
    {
        void*               masterBlkBuffer;
        RvdLogMasterBlock*  masterBlk;
    };

    status = KIoBuffer::CreateSimple(
        RvdDiskLogConstants::MasterBlockSize, 
       _MasterBlkIoBuffer,
        masterBlkBuffer,
        GetThisAllocator(),
        KTL_TAG_LOGGER);

    if (!ktl::status::succeeded(status))
    {
        DoCompleteWithDelete(status);
        return;
    }

    // BUG, richhas, xxxxx, consider writing both master blocks with all zeros (and RaW Verify) before
    //                      we attempt to write the two master blocks. This is aimed at destroying any
    //                      old master blocks before a partial failure could occur writing the two new
    //                      ones.

    // Build up a master block; also capture the unique log file sig locally
    // which is needed to stamp all log records
    std::memset(masterBlkBuffer, 0, RvdDiskLogConstants::MasterBlockSize);
    masterBlk->MajorVersion = RvdDiskLogConstants::MajorFormatVersion;
    masterBlk->MinorVersion = RvdDiskLogConstants::MinorFormatVersion; 
    masterBlk->LogFormatGuid = RvdDiskLogConstants::LogFormatGuid();
    masterBlk->LogId = _Owner->_LogId;
    masterBlk->LogFileSize = _LogSize;
    masterBlk->CreationFlags = _CreationFlags;

    new(&masterBlk->GeometryConfig) RvdLogOnDiskConfig(_Owner->_Config);
    masterBlk->MasterBlockLocation = 0;
    masterBlk->CreationDirectory[0] = 0;        // Only default location supported at this point

    if (_HasCustomPath)
    {
        // Aliased log file path name is provided
        // Once Header::CreationDirectory contains an alias, all attempts will be made to verify its existance
        // with auto-deletion of the corresponding log occuring if it does not exist.
        const auto& path = _Owner->_FullyQualifiedLogName;
        ktl::Invariant(path.size() < std::size(masterBlk->CreationDirectory),
            "path.size() < std::size(masterBlk->CreationDirectory)");
        std::copy_n(path.c_str(), path.size() + 1, masterBlk->CreationDirectory);
    }
    
    _Owner->_LogFileSize = _LogSize;
    _Owner->_LogFileLsnSpace = _LogSize - (2 * RvdDiskLogConstants::BlockSize);
    _Owner->_LogFileFreeSpace = _Owner->_LogFileLsnSpace;
    _Owner->_LogFileReservedSpace = 0;
    _Owner->_LogFileMinFreeSpace = _Owner->_Config.GetMinFreeSpace();
    ktl::DebugAssert([&] { return _Owner->_LogFileMinFreeSpace < _Owner->_LogFileFreeSpace; });

    std::ranges::copy(_LogType, masterBlk->LogType);
    std::ranges::copy(_LogType, _Owner->_LogType);

    using namespace std::chrono;
    std::uint32_t seed = static_cast<std::uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    for (int i = 0; i < RvdDiskLogConstants::SignatureULongs; i++) 
    {
        std::srand(seed);
        seed = std::rand() % std::numeric_limits<std::int32_t>::max();
        masterBlk->LogSignature[i] = seed;
        _Owner->_LogSignature[i] = seed;
    }

    // Checksum of this header.
    masterBlk->ThisBlockChecksum = 0;
    std::uint64_t chksum = KChecksum::Crc64(masterBlkBuffer, RvdDiskLogConstants::MasterBlockSize, 0);
    masterBlk->ThisBlockChecksum = chksum;

    // Write master block at start of the log file
    status = _Owner->_BlockDevice->Write(
        0, 
        *_MasterBlkIoBuffer, 
        KAsyncContextBase::CompletionCallback(this, &AsyncCreateLog::HeaderWriteComplete),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoCompleteWithDelete(status);
        return;
    }
    // Continued @HeaderWriteComplete
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::HeaderWriteComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
//  Continued from LogFileCreateComplete
{
   static_cast<void>(Parent);

    if (!ktl::status::succeeded(CompletingSubOp.Status()))
    {
        DoCompleteWithDelete(CompletingSubOp.Status());
        return;
    }

    // Build up a master block copy
    union
    {
        void const*         masterBlkBuffer;
        RvdLogMasterBlock*  masterBlk;
    };

    masterBlkBuffer = _MasterBlkIoBuffer->First()->GetBuffer();
    masterBlk->MasterBlockLocation = _LogSize - RvdDiskLogConstants::BlockSize;

    // Checksum of this header.
    masterBlk->ThisBlockChecksum = 0;
    std::uint64_t chksum = KChecksum::Crc64(masterBlkBuffer, RvdDiskLogConstants::MasterBlockSize, 0);
    masterBlk->ThisBlockChecksum = chksum;

    // Fire off write of the master block copy at the end of the file
    ktl::StatusCode status = _Owner->_BlockDevice->Write(
        masterBlk->MasterBlockLocation, 
        *_MasterBlkIoBuffer, 
        KAsyncContextBase::CompletionCallback(this, &AsyncCreateLog::TrailerWriteComplete),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoCompleteWithDelete(status);
        return;
    }
    // Continued @TrailerWriteComplete
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::TrailerWriteComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
//  Continued from HeaderWriteComplete
{
   static_cast<void>(Parent);

    if (!ktl::status::succeeded(CompletingSubOp.Status()))
    {
        DoCompleteWithDelete(CompletingSubOp.Status());
        return;
    }

    // Finish the Create
    _Owner->_LowestLsn = RvdLogLsn::Min();
    _Owner->_NextLsnToWrite = RvdLogLsn::Min();
    _Owner->_HighestCompletedLsn = RvdLogLsn::Null();

    // Create the dedicated checkpoint stream
    RvdLogStreamImp::SPtr       resultStream;
    LogStreamDescriptor*        resultStreamDesc;
    ktl::StatusCode                    status = _Owner->FindOrCreateStream(
        true,
        RvdDiskLogConstants::CheckpointStreamId(),
        RvdDiskLogConstants::CheckpointStreamType(), 
        resultStream, 
        resultStreamDesc);

    if (!ktl::status::succeeded(status))
    {
        DoCompleteWithDelete(status);
        return;
    }

    // The checkpoint stream has been opened - snap the address of the underlying
    // checkpoint stream's LogStreamDescriptor for Log. NOTE: once opened, this
    // LogStreamDescriptor is never closed per-se.
    _Owner->_CheckPointStream = &(static_cast<RvdLogStreamImp*>(resultStream.RawPtr()))->GetLogStreamDescriptor();

    // We have to steal the underlying stream state but drop the stream api object...
    resultStream.Reset();

    // Allocate the async op instance used to write physical log record into _CheckPointStream
    status = RvdLogStreamImp::AsyncWriteStream::CreateCheckpointStreamAsyncWriteContext(
        GetThisAllocator(),
        *(_Owner.RawPtr()),
        _Owner->_PhysicalCheckPointWriteOp);

    if (!ktl::status::succeeded(status))
    {
        DoCompleteWithDelete(CompletingSubOp.Status());
        return;
    }

    // The Log has been successfully initialized on disk and mounted.
    // NOTE: By setting _IsOpen = TRUE we unlock this instance for all other
    //       operations.
    _Owner->_IsOpen = true;
    DoComplete(ktl::status::success);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::DoCompleteWithDelete(/* [in] */ ktl::StatusCode Status)
//
//  Complete the current op with Status AFTER the underlying file and optional hardlink is proven to have
//  been deleted
{
    ktl::DebugAssert([&] { return _Owner->_BlockDevice != nullptr; });
    _DoCompleteWithDeleteStatus = Status;

    // Cause closure of the underlying file object
    _Owner->_BlockDevice.Reset();

    ktl::StatusCode        status = ktl::status::success;

    // Start the delete process
    status = KVolumeNamespace::DeleteFileOrDirectory(
        _Owner->_FullyQualifiedLogName,
        GetThisAllocator(),
        CompletionCallback(this, &AsyncCreateLog::LogFileDeleteComplete),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(_DoCompleteWithDeleteStatus);
        return;
    }
    // Continued @LogFileDeleteComplete
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::LogFileDeleteComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
//  Continued from DoCompleteWithDelete() or LogFileDeleteComplete()
{
   static_cast<void>(Parent);

    if (!ktl::status::succeeded(CompletingSubOp.Status()))
    {
        KTraceFailedAsyncRequest(CompletingSubOp.Status(), &CompletingSubOp, 0, 0);
        DoComplete(_DoCompleteWithDeleteStatus);

        return;
    }

    DoComplete(_DoCompleteWithDeleteStatus);
}
