// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.metadata;
import std;
import opensf.ktl.trace;
import opensf.ktl.logical_log;
import opensf.ktl.scope_exit;
import opensf.ktl.volume;

MBInfoAccess::MBInfoAccess(
) :
   _ExclAccessEvent(false,         // set as AutoReset (not manual reset)
                    false)         // InitialState is not signalled
{
}

MBInfoAccess::~MBInfoAccess(
)
{
    ktl::Invariant(_ObjectState != Opened, "_ObjectState != Opened");
}

ktl::StatusCode
MBInfoAccess::Create(
    /* [out] */ MBInfoAccess::SPtr& Context,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ std::optional<std::wstring_view> Path,
    /* [in] */ KtlLogContainerId ContainerId,
    /* [in] */ std::uint32_t NumberOfBlocks,
    /* [in] */ std::uint32_t BlockSize,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status = ktl::status::success;
    MBInfoAccess::SPtr mbia;

    //
    // BlockSize must be a multiple of 4K
    //
    ktl::Invariant((BlockSize & ~0xfff) == BlockSize, "(BlockSize & ~0xfff) == BlockSize");
    ktl::Invariant(NumberOfBlocks > 0, "NumberOfBlocks > 0");

    Context.Reset();
    if (BlockSize == 0 || (BlockSize & 0xfff) != 0 || NumberOfBlocks == 0 ||
        NumberOfBlocks > std::numeric_limits<std::uint32_t>::max() / BlockSize)
    {
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, nullptr, BlockSize, NumberOfBlocks);
        return(ktl::status::invalid_parameter);
    }
    
    mbia = new (AllocationTag, Allocator) MBInfoAccess();
    if (mbia == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(mbia->Status()))
    {
        return(mbia->Status());
    }

    try
    {
        mbia->_BlockInfo.resize(NumberOfBlocks);
        if (Path)
        {
            status = ktl::log::copy_path(*Path, mbia->_FileName);
            if (!ktl::status::succeeded(status)) { return status; }
        }
        else { mbia->_FileName = ktl::log::default_path(ContainerId.GetReference()); }
        mbia->_FileName += L":MBInfo";
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    mbia->_NumberOfBlocks = NumberOfBlocks;
    mbia->_BlockSize = BlockSize;
    mbia->_TotalBlockSize = (NumberOfBlocks * BlockSize);
    mbia->_OperationState = Unassigned;
    mbia->_File = nullptr;
    mbia->_OwningAsync = nullptr;
    mbia->_ExclAccessEvent.SetEvent();
    mbia->_CompletionCounter = 0;
    mbia->_LastError = ktl::status::success;
    mbia->_FinalStatus = ktl::status::success;
    
    Context = std::move(mbia);
    
    return(status);
}

void
MBInfoAccess::OnReuse(
    )
{
    _OperationState = Unassigned;
    _FinalStatus = ktl::status::success;
    
}

void
MBInfoAccess::DispatchToFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
#ifdef VERBOSE
    KDbgCheckpointWData(0, "MBInfoAccess::DispatchToFSM", Status,
                        (std::uint64_t)_OperationState,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif                    
    switch (_OperationState & ~0xFF)
    {
        case InitializeInitial:
        {
            InitializeMetadataFSM(Status);
            break;
        }

        case CleanupInitial:
        {
            CleanupMetadataFSM(Status);
            break;
        }
        
        case OpenInitial:
        {
            OpenMetadataFSM(Status);
            break;
        }
        
        case CloseInitial:
        {
            CloseMetadataFSM(Status);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
}

void
MBInfoAccess::OnStart(
    )
{
    ktl::Invariant((_OperationState == InitializeInitial) ||
             (_OperationState == CleanupInitial) ||
             (_OperationState == OpenInitial) ||
             (_OperationState == CloseInitial), "(_OperationState == InitializeInitial) || (_OperationState == CleanupInitial) || (_OperationState == OpenInitial) || (_OperationState == CloseInitial)");

    DispatchToFSM(ktl::status::success);
}

void
MBInfoAccess::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    switch (_OperationState & ~0xFF)
    {
        case InitializeInitial:
        {
            if (_File)
            {
                _File->Close();
                _File = nullptr;
            }
            
            if (! ktl::status::succeeded(Status) && (_OperationState > InitializeCreateFile))
            {
                //
                // If we encounter an error after the file was created
                // then we want to cleanup up the created file
                //
                _FinalStatus = Status;
                _OperationState = InitializeDeleteFile;
                
                KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::MBInfoAccessCompletion);
                Status = KVolumeNamespace::DeleteFileOrDirectory(_FileName,
                                                                 GetThisAllocator(),
                                                                 completion,
                                                                 this);

                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                    Status = _FinalStatus;
                    _ObjectState = Closed;
                    break;
                }
                
                return;
            } else {
                _ObjectState = Closed;
            }
            
            break;
        }

        case CleanupInitial:
        {
            break;
        }
        
        case OpenInitial:
        {
            if (! ktl::status::succeeded(Status))
            {
                if (_File)
                {
                    _File->Close();
                    _File = nullptr;
                }
                _ObjectState = Closed;              
            }
            break;
        }
        
        case CloseInitial:
        {
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
    
    if (ktl::status::succeeded(Status))
    {
        _OperationState = Completed;
    } else {
        _OperationState = CompletedWithError;
    }

    Complete(Status);
}

void
MBInfoAccess::MBInfoAccessCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    DispatchToFSM(Async.Status());
}


void
MBInfoAccess::StartInitializeMetadataBlock(
    /* [in][optional] */ KArray<KIoBuffer::SPtr>* const InitializationData,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _InitializationData = InitializationData;
    _OperationState = InitializeInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at MBInfoAccess::InitializeMetadataFSM
}


void MBInfoAccess::InitializeMetadataFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::MBInfoAccessCompletion);

    switch (_OperationState)
    {
        case InitializeInitial:
        {
            //
            // First step is to create the file we use to store our
            // data
            //
            _OperationState = InitializeCreateFile;

            if ((_File) || (_ObjectState != Closed))
            {
                ktl::Invariant(false, "false");
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(ktl::status::internal_error);
                return;
            }
            
            _ObjectState = Initializing;
            
            Status = KBlockFile::Create(_FileName,
                                        true,        // IsWriteThrough
                                        KBlockFile::eCreateNew,
                                        KBlockFile::eShareRead,
                                        _File,
                                        completion,
                                        this,        // Parent
                                        GetThisAllocator(),
                                        GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KDbgPrintfInformational("Failed to create MBInfo file %ws", _FileName.c_str());
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;             
            }
            
            break;
        }

        case InitializeCreateFile:
        {
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, _CompletionCounter);
                DoComplete(Status);
                return;
            }
            
            //
            // Next step is to allocate space needed in the file. We
            // need space for 2 copies of all blocks.
            //
            _OperationState = InitializeAllocateSpace;
            std::uint64_t fileSize = 2ULL * _TotalBlockSize;

            Status = _File->SetFileSize(fileSize,
                                        completion,
                                        this
                                       );
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;             
            }

            break;
        }

        case InitializeAllocateSpace:
        {
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, _CompletionCounter);
                DoComplete(Status);
                return;
            }
            
            //
            // Next step is to initialize each copy of each block with our header and
            // initial generation numbers
            //
            _OperationState = InitializeWriteCopyA;

            ktl::Invariant((_InitializationData == nullptr) ||
                        (_InitializationData->Count() == _NumberOfBlocks), "(_InitializationData == NULL) || (_InitializationData->Count() == _NumberOfBlocks)");
            //
            // Setup BlockInfo to write initial information to copy A
            //
            _CompletionCounter = 0;
            _FinalStatusOfWrites = ktl::status::success;
            
            for (std::uint32_t i = 0; i < _NumberOfBlocks; i++)
            {
                AsyncWriteSectionContext::SPtr writeContext;
                KIoBuffer::SPtr ioBuffer;
                void* buffer;

                //
                // Configure block info to write generation 2 into
                // CopyA
                //
                _BlockInfo[i].LatestGenerationNumber = 1;
                _BlockInfo[i].LatestCopy = CopyB;

                if (_InitializationData == nullptr)
                {
                    Status = KIoBuffer::CreateSimple(_BlockSize,
                                                     ioBuffer,
                                                     buffer,
                                                     GetThisAllocator(),
                                                     GetThisAllocationTag());
                    if (! ktl::status::succeeded(Status))
                    {
                        if (_CompletionCounter != 0)
                        {
                            _FinalStatusOfWrites = Status;
                        } else {
                            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                            DoComplete(Status);
                        }
                        return;             
                    }

                    std::memset(buffer, 0, _BlockSize);
                } else {
                    ioBuffer = (*_InitializationData)[i];
                }

                Status = CreateAsyncWriteSectionContext(writeContext);
                if (! ktl::status::succeeded(Status))
                {
                    if (_CompletionCounter != 0)
                    {
                        _FinalStatusOfWrites = Status;
                    } else {
                        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                        DoComplete(Status);
                    }
                    return;             
                }

                writeContext->StartWriteSection(i * _BlockSize,
                                                ioBuffer,
                                                this,
                                                completion);
                _CompletionCounter++;               
            }

            break;          
        }

        case InitializeWriteCopyA:
        {
            if ((ktl::status::succeeded(_FinalStatusOfWrites)) && (! ktl::status::succeeded(Status)))
            {
                //
                // Remember if any of the write asyncs failed and then
                // deal with it after all writes complete
                //
                KTraceFailedAsyncRequest(Status, this, _OperationState, _CompletionCounter);
                _FinalStatusOfWrites = Status;
            }    
            
            //
            // Wait until all of the writes for CopyA are completed and
            // then start writes to CopyB
            //
            ktl::DebugAssert([&] { return _CompletionCounter != 0; });
            _CompletionCounter--;

            if (_CompletionCounter == 0)
            {
                if (! ktl::status::succeeded(_FinalStatusOfWrites))
                {
                    //
                    // One of the write asyncs failed, let's fail the
                    // operation
                    //
                    DoComplete(_FinalStatusOfWrites);
                    return;
                } else {
                    //
                    // All writes completed, move on to write CopyB
                    //
                    _OperationState = InitializeWriteCopyB;
                    for (std::uint32_t i = 0; i < _NumberOfBlocks; i++)
                    {
                        AsyncWriteSectionContext::SPtr writeContext;
                        KIoBuffer::SPtr ioBuffer;
                        void* buffer;

                        if (_InitializationData == nullptr)
                        {
                            Status = KIoBuffer::CreateSimple(_BlockSize,
                                                             ioBuffer,
                                                             buffer,
                                                             GetThisAllocator(),
                                                             GetThisAllocationTag());
                            if (! ktl::status::succeeded(Status))
                            {
                                if (_CompletionCounter != 0)
                                {
                                    _FinalStatusOfWrites = Status;
                                } else {
                                    KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                                    DoComplete(Status);
                                }
                                return;             
                            }

                            std::memset(buffer, 0, _BlockSize);
                        } else {
                            ioBuffer = (*_InitializationData)[i];
                        }

                        Status = CreateAsyncWriteSectionContext(writeContext);
                        if (! ktl::status::succeeded(Status))
                        {
                            if (_CompletionCounter != 0)
                            {
                                _FinalStatusOfWrites = Status;
                            } else {
                                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                                DoComplete(Status);
                            }
                            return;             
                        }

                        writeContext->StartWriteSection(i * _BlockSize,
                                                        ioBuffer,
                                                        this,
                                                        completion);                
                        _CompletionCounter++;
                    }

                }
            } else {
                //
                // Still waiting for more writes to complete
                //
            }
            
            break;
        }
        
        case InitializeWriteCopyB:
        {
            if ((ktl::status::succeeded(_FinalStatusOfWrites)) && (! ktl::status::succeeded(Status)))
            {
                //
                // Remember if any of the write asyncs failed and then
                // deal with it after all writes complete
                //
                KTraceFailedAsyncRequest(Status, this, _OperationState, _CompletionCounter);
                _FinalStatusOfWrites = Status;
            }

            ktl::DebugAssert([&] { return _CompletionCounter != 0; });
            _CompletionCounter--;

            if (_CompletionCounter == 0)
            {
                if (! ktl::status::succeeded(_FinalStatusOfWrites))
                {
                    DoComplete(_FinalStatusOfWrites);
                    return;
                } else {
                    //
                    // All writes completed, close up the file and finish
                    // up. Require caller to open it via StartOpenMetadata()
                    //
                    _OperationState = InitializeCloseFile;

                    DoComplete(ktl::status::success);
                }
            } else {
                //
                // Still waiting for more writes to complete
                //
            }
            
            break;
        }

        case InitializeDeleteFile:
        {
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, _CompletionCounter);
            }
            
            //
            // File was deleted as part of cleaning up
            //
            ktl::Invariant(! ktl::status::succeeded(_FinalStatus), "! ktl::status::succeeded(_FinalStatus)");
            DoComplete(_FinalStatus);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
MBInfoAccess::StartCleanupMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = CleanupInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at MBInfoAccess::CleanupMetadataFSM
}

void
MBInfoAccess::CleanupMetadataFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::MBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case CleanupInitial:
        {
            //
            // File already deleted
            //
            _OperationState = CleanupFileRemoved;
            Status = KVolumeNamespace::DeleteFileOrDirectory(
                _FileName,
                GetThisAllocator(),
                completion,
                this);

            if (! ktl::status::succeeded(Status))
            {
                DoComplete(Status);

                break;
            }
            break;
        }
        
        case CleanupFileRemoved:
        {

            DoComplete(ktl::status::success);

            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
MBInfoAccess::StartOpenMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = OpenInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at MBInfoAccess::OpenMetadataFSM
}

void MBInfoAccess::OpenMetadataFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::MBInfoAccessCompletion);

    switch (_OperationState)
    {
        case OpenInitial:
        {
            //
            // First step is to create the file we use to store our
            // data
            //
            _OperationState = OpenOpenFile;

            if ((_File) || (_ObjectState != Closed))
            {
                ktl::Invariant(false, "false");
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(ktl::status::internal_error);
                return;
            }

            _ObjectState = Opening;
            
            Status = KBlockFile::Create(_FileName,
                                        true,        // IsWriteThrough
                                        KBlockFile::eOpenExisting,
                                        KBlockFile::eShareRead,
                                        _File,
                                        completion,
                                        this,        // Parent
                                        GetThisAllocator(),
                                        GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;             
            }

            break;
        }

        case OpenOpenFile:
        {

            //
            // If open failed then report the error back up
            //
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;
            }
            
            //
            // Next step is to read both copies of each block, validate
            // them and decide which one is the latest version and initialize
            // the BlockInfo array
            //
            _OperationState = OpenReadBlocks;
            
            //
            // Setup BlockInfo to force read from both copies and
            // determine the latest
            //
            _FinalStatus = ktl::status::success;
            _CompletionCounter = 0;
            
            for (std::uint32_t i = 0; i < _NumberOfBlocks; i++)
            {
                AsyncReadSectionContext::SPtr readContext;

                //
                // Configure block info to read from both copies
                //
                _BlockInfo[i].LatestGenerationNumber = 0;
                _BlockInfo[i].LatestCopy = NotKnown;

                Status = CreateAsyncReadSectionContext(readContext);
                if (! ktl::status::succeeded(Status))
                {
                    if (_CompletionCounter != 0)
                    {
                        _FinalStatus = Status;
                    } else {
                        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                        DoComplete(Status);
                    }
                    return;
                }

                readContext->StartReadSection(i * _BlockSize,
                                              _BlockSize,
                                              true,                      // Cache results
                                              &_BlockInfo[i].IoBuffer,
                                              this,
                                              completion);
                _CompletionCounter++;
            }

            break;          
        }

        case OpenReadBlocks:
        {
            if ((ktl::status::succeeded(_FinalStatus)) && (! ktl::status::succeeded(Status)))
            {
                //
                // If one of the reads failed then note it as we do not
                // want to complete until all reads are done
                //
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                _FinalStatus = Status;
            }
            
            //
            // Wait until all of the reads complete. Validation and
            // setting of the BlockInfo happens in the read async
            //
            _CompletionCounter--;

            if (_CompletionCounter == 0)
            {
                if (ktl::status::succeeded(_FinalStatus))
                {
                    //
                    // All reads completed
                    //
                    _OperationState = OpenFreeReadBuffers;
                    _ObjectState = Opened;
                }
                
                DoComplete(_FinalStatus);
            } else {
                //
                // Still waiting for more reads to complete
                //
            }
            
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void
MBInfoAccess::StartCloseMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = CloseInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at MBInfoAccess::CloseMetadataFSM
}

void MBInfoAccess::CloseMetadataFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::MBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case CloseInitial:
        {

            // CONSIDER: Synchronize with outstanding read & write ops
            
            //
            // Cleanup BlockInfo file and close the handle
            //
            _OperationState = CloseFileClosed;

            if ((! _File) || (_ObjectState != Opened))
            {
                ktl::Invariant(false, "false");
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(ktl::status::internal_error);
                return;
            }

            for (std::uint32_t i = 0; i < _NumberOfBlocks; i++)
            {
                _BlockInfo[i].LatestGenerationNumber = 0;
                _BlockInfo[i].LatestCopy = NotKnown;
                _BlockInfo[i].IoBuffer = nullptr;
            }
            
            _File->Close();
            _File = nullptr;
            _ObjectState = Closed;

            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void
MBInfoAccess::DumpCachedReads(
)
{
    for (std::uint32_t i = 0; i < _NumberOfBlocks; i++)
    {
        _BlockInfo[i].IoBuffer = nullptr;
    }
}

ktl::StatusCode
MBInfoAccess::ValidateSection(
    /* [in] */ KIoBuffer::SPtr& SectionData,
    /* [in] */ CopyTypeEnum CopyType,
    /* [in] */ std::uint64_t FileOffset,
    /* [out] */ MBInfoHeader*& Header
)
{
    static_cast<void>(CopyType);
    
    KIoBufferElement* ioElement;

    ioElement = SectionData->First();
    Header = (MBInfoHeader*)ioElement->GetBuffer();

    if (Header->Signature != MBInfoHeader::Sig)
    {
        return(K_STATUS_LOG_STRUCTURE_FAULT);
    }

    if (Header->FileOffset != FileOffset)
    {
        return(K_STATUS_LOG_STRUCTURE_FAULT);
    }

    if (Header->Version != MBInfoHeader::CurrentVersion)
    {
        return(K_STATUS_LOG_STRUCTURE_FAULT);
    }

    if (Header->SectionSize != _BlockSize || Header->ChecksumSize < sizeof(MBInfoHeader) ||
        Header->ChecksumSize > SectionData->QuerySize())
    {
        return(K_STATUS_LOG_STRUCTURE_FAULT);
    }

    std::uint64_t headerChecksum = Header->BlockChecksum;
    ktl::ScopeExit restoreChecksum([&] { Header->BlockChecksum = headerChecksum; });
    
    Header->BlockChecksum = 0;
    std::uint64_t checksum = 0;
    KtlLogVerify::ComputeCrc64ForIoBuffer(SectionData,
                                          Header->ChecksumSize,
                                          checksum);
    if (checksum != headerChecksum)
    {
        return(K_STATUS_LOG_STRUCTURE_FAULT);       
    }
    
    return(ktl::status::success);
}

ktl::StatusCode
MBInfoAccess::ChecksumSection(
    /* [in] */ KIoBuffer::SPtr& SectionData,
    /* [in] */ CopyTypeEnum CopyType,
    /* [in] */ std::uint64_t GenerationNumber,
    /* [in] */ std::uint64_t FileOffset
)
{
    static_cast<void>(CopyType);

    KIoBufferElement* ioElement = SectionData->First();
    MBInfoHeader* header = (MBInfoHeader*)ioElement->GetBuffer();

    header->Signature = MBInfoHeader::Sig;
    header->FileOffset = FileOffset;
    header->Version = MBInfoHeader::CurrentVersion;
    header->SectionSize = _BlockSize;
    header->Generation = GenerationNumber;
    header->Timestamp = KDateTime::Now();
    header->ChecksumSize = SectionData->QuerySize();
    
    header->BlockChecksum = 0;
    std::uint64_t checksum = 0;
    KtlLogVerify::ComputeCrc64ForIoBuffer(SectionData,
                                          SectionData->QuerySize(),
                                          checksum);
    header->BlockChecksum = checksum;
    return(ktl::status::success);
}


//
// ReadSection
//
void
MBInfoAccess::AsyncReadSectionContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");

    ReadSectionFSM(ktl::status::success);
}

void
MBInfoAccess::AsyncReadSectionContext::ReadSectionCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ReadSectionFSM(Async.Status());
}

void
MBInfoAccess::AsyncReadSectionContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    if (ktl::status::succeeded(Status))
    {
        _State = Completed;
    } else {
        _State = CompletedWithError;
    }

    if (! _CacheResults)
    {
        if (_BlockInfo)
        {
            _BlockInfo->IoBuffer = nullptr;
        }
    }

    _CopyAIoBuffer = nullptr;
    _CopyBIoBuffer = nullptr;
    
    Complete(Status);
}

void
MBInfoAccess::AsyncReadSectionContext::StartReadSection(
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ std::uint32_t SectionSize,
    /* [in] */ bool CacheResults,
    /* [out] */ KIoBuffer::SPtr* SectionData,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _State = Initial;

    _CacheResults = CacheResults;
    _BlockInfo = nullptr;
    _FileOffset = FileOffset;
    _SectionData = SectionData;
    _SectionSize = SectionSize;
    
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at ReadSectionFSM
}

void
MBInfoAccess::AsyncReadSectionContext::ReadSectionFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::AsyncReadSectionContext::ReadSectionCompletion);

#ifdef VERBOSE
    KDbgCheckpointWData(0, "MBInfoAccess::AsyncReadSectionContext::ReadSectionFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)_MBInfo->_ObjectState,
                        (std::uint64_t)0);
#endif
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }

    if (_MBInfo->_ObjectState == MBInfoAccess::InError)
    {
        Status = _MBInfo->_LastError;
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }

    while(true)
    {
        switch (_State)
        {
            case Initial:
            {           
                //
                // Cleanup BlockInfo file and close the handle
                //
                void* buffer;
                
                _State = DetermineBlockToRead;

                if (_SectionSize > _MBInfo->_BlockSize)
                {
                    ktl::Invariant(false, "false");
                    
                    Status = ktl::status::internal_error;
                    KTraceFailedAsyncRequest(Status, this, _State, _SectionSize);
                    DoComplete(Status);
                    return;                                     
                }
                
                if ((_MBInfo->_ObjectState != MBInfoAccess::Opened) &&
                    (_MBInfo->_ObjectState != MBInfoAccess::Opening))
                {
                    //
                    // Can't read if access is not opened
                    //
                    ktl::Invariant(false, "false");
                    
                    Status = ktl::status::internal_error;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                if (! _MBInfo->IsValidFileOffset(_FileOffset))
                {
                    Status = ktl::status::invalid_parameter;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }

                std::uint64_t index = _FileOffset / _MBInfo->_BlockSize;
                _BlockInfo = &_MBInfo->_BlockInfo[(std::uint32_t)index];
                
                if (_BlockInfo->LatestCopy != NotKnown)
                {
                    //                  
                    // Since we know where the latest copy of the
                    // section is located, we can skip to reading it
                    //
                    _State = GetLatestBlock;
                    continue;
                }

                //
                // Read both blocks to determine which one is the
                // latest. Start with block A
                //
                _State = GetBlockA;

                Status = KIoBuffer::CreateSimple(_SectionSize,
                                                 _CopyAIoBuffer,
                                                 buffer,
                                                 GetThisAllocator(),
                                                 GetThisAllocationTag());
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
            
                Status = _MBInfo->_File->Transfer(KBlockFile::eForeground,
                                                  KBlockFile::eRead,
                                                  _MBInfo->ActualFileOffset(MBInfoAccess::CopyA, _FileOffset),
                                                  *_CopyAIoBuffer,
                                                  completion,
                                                  this);
                                   
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                return;
            }

            case GetBlockA:
            {
                //
                // Block A is read, validate it and stash it as a
                // possibility
                //
                MBInfoHeader* header;
                void* buffer;
                
                _State = GetBlockB;

                Status = _MBInfo->ValidateSection(_CopyAIoBuffer,
                                                  MBInfoAccess::CopyA,
                                                  _FileOffset,
                                                  header);

                if (ktl::status::succeeded(Status))
                {
                    //
                    // CopyA looks ok so consider this the good copy
                    // for now
                    //
                    _BlockInfo->LatestCopy = MBInfoAccess::CopyA;
                    _BlockInfo->LatestGenerationNumber = header->Generation;
                    _BlockInfo->IoBuffer = _CopyAIoBuffer;
                } else {
                    //
                    // Trace a failure in the log structure. Don't fail
                    // yet though as the other copy might be good
                    //
                    KTraceFailedAsyncRequest(K_STATUS_LOG_STRUCTURE_FAULT, this, _State, _FileOffset);
                }                
                
                //
                // Now go ahead and read block B
                //
                Status = KIoBuffer::CreateSimple(_SectionSize,
                                                 _CopyBIoBuffer,
                                                 buffer,
                                                 GetThisAllocator(),
                                                 GetThisAllocationTag());
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
            
                Status = _MBInfo->_File->Transfer(KBlockFile::eForeground,
                                                  KBlockFile::eRead,
                                                  _MBInfo->ActualFileOffset(MBInfoAccess::CopyB, _FileOffset),
                                                  *_CopyBIoBuffer,
                                                  completion,
                                                  this);
                                   
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                return;
            }

            case GetBlockB:
            {
                MBInfoHeader* header;
                
                Status = _MBInfo->ValidateSection(_CopyBIoBuffer,
                                                  MBInfoAccess::CopyB,
                                                  _FileOffset,
                                                  header);

                if (ktl::status::succeeded(Status))
                {
                    //
                    // If CopyB has a later generation number than
                    // CopyA (or 0 in the case CopyA was corrupt) then
                    // it is the right copy.
                    //
                    if (header->Generation > _BlockInfo->LatestGenerationNumber)
                    {
                        _BlockInfo->LatestCopy = MBInfoAccess::CopyB;
                        _BlockInfo->LatestGenerationNumber = header->Generation;
                        _BlockInfo->IoBuffer = _CopyBIoBuffer;
                    }
                } else {
                    //
                    // CopyB is bad. If CopyA is also bad then game
                    // over for this metadata - we mark it bad.
                    // Otherwise we live with CopyA
                    //
                    if (_BlockInfo->LatestCopy == NotKnown)
                    {
                        //
                        // Flag this entire metadata block as corrupt
                        //
                        Status = K_STATUS_LOG_STRUCTURE_FAULT;
                        _MBInfo->SetError(Status);

                        KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                        DoComplete(Status);
                        return;                                         
                    }
                }
                
                *_SectionData = _BlockInfo->IoBuffer;
                DoComplete(ktl::status::success);
                return;
                
            }

            case GetLatestBlock:
            {
                void* buffer;
                
                //
                // Since we know which block is the latest, go ahead
                // and read it. If we read from disk we also need to
                // verify the block
                //
                if (_BlockInfo->IoBuffer)
                {
                    //
                    // Since we've got the buffer in cache we can go
                    // ahead and return it
                    //
                    if (_SectionSize == _MBInfo->_BlockSize)
                    {
                        *_SectionData = _BlockInfo->IoBuffer;
                    } else {
                        KIoBuffer::SPtr result;

                        Status = KIoBuffer::CreateEmpty(result,
                                                        GetThisAllocator(),
                                                        GetThisAllocationTag());
                        if (! ktl::status::succeeded(Status))
                        {
                            KTraceFailedAsyncRequest(Status, this, _State, 0);
                            DoComplete(Status);
                            return;                                         
                        }

                        ktl::Invariant(_BlockInfo->IoBuffer->QueryNumberOfIoBufferElements() == 1, "_BlockInfo->IoBuffer->QueryNumberOfIoBufferElements() == 1");
                        Status = result->AddIoBufferElementReference(*_BlockInfo->IoBuffer->First(),
                                                                     0,
                                                                     _SectionSize,
                                                                     GetThisAllocationTag());
                        if (! ktl::status::succeeded(Status))
                        {
                            KTraceFailedAsyncRequest(Status, this, _State, 0);
                            DoComplete(Status);
                            return;                                         
                        }
                        *_SectionData = result;                     
                    }
                    DoComplete(ktl::status::success);
                    return;
                }

                //
                // We need to actually go to the disk and read it
                //
                _State = ReadBlockFromDisk;
                
                Status = KIoBuffer::CreateSimple(_MBInfo->_BlockSize,
                                                 _BlockInfo->IoBuffer,
                                                 buffer,
                                                 GetThisAllocator(),
                                                 GetThisAllocationTag());
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
            
                Status = _MBInfo->_File->Transfer(KBlockFile::eForeground,
                                                  KBlockFile::eRead,
                                                  _MBInfo->ActualFileOffset(_BlockInfo->LatestCopy, _FileOffset),
                                                  *_BlockInfo->IoBuffer,
                                                  completion,
                                                  this);
                                   
                if (! ktl::status::succeeded(Status))
                {
                    _BlockInfo->IoBuffer = nullptr;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                return;
            }

            case ReadBlockFromDisk:
            {
                //
                // Validate block read from disk
                //
                MBInfoHeader* header;
                
                Status = _MBInfo->ValidateSection(_BlockInfo->IoBuffer,
                                                  _BlockInfo->LatestCopy,
                                                  _FileOffset,
                                                  header);

                if (! ktl::status::succeeded(Status))
                {
                    //
                    // Flag this entire metadata block as corrupt
                    // CONSIDER: Do we fall back to previous metadata
                    //           block ? We know it is the old one though.
                    //
                    _MBInfo->SetError(K_STATUS_LOG_STRUCTURE_FAULT);
                    
                    _BlockInfo->IoBuffer = nullptr;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                *_SectionData = _BlockInfo->IoBuffer;
                DoComplete(ktl::status::success);
                return;             
            }

            default:
            {
                ktl::Invariant(false, "false");

                Status = ktl::status::unsuccessful;
                KTraceFailedAsyncRequest(Status, this, _State, 0);            
                DoComplete(Status);
                return;
            }
        }
    };
}
            
void
MBInfoAccess::AsyncReadSectionContext::OnReuse(
    )
{
    _State = NotAssigned;
    _BlockInfo = nullptr;
}

MBInfoAccess::AsyncReadSectionContext::AsyncReadSectionContext()
{
}

MBInfoAccess::AsyncReadSectionContext::~AsyncReadSectionContext()
{
}

ktl::StatusCode
MBInfoAccess::CreateAsyncReadSectionContext(
    /* [out] */ AsyncReadSectionContext::SPtr& Context
    )
{
    ktl::StatusCode status = ktl::status::success;
    AsyncReadSectionContext::SPtr context;
    
    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncReadSectionContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    context->_MBInfo = this;
    context->_CopyAIoBuffer = nullptr;
    context->_CopyBIoBuffer = nullptr;
    
    Context = std::move(context);
    
    return(status);
}


//
// WriteSection
//
void
MBInfoAccess::AsyncWriteSectionContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");
    
    WriteSectionFSM(ktl::status::success);
}

void
MBInfoAccess::AsyncWriteSectionContext::WriteSectionCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    WriteSectionFSM(Async.Status());
}

void
MBInfoAccess::AsyncWriteSectionContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    if (ktl::status::succeeded(Status))
    {
        _State = Completed;
    } else {
        _State = CompletedWithError;
    }

    // CONSIDER: write through cache ?
    if (_BlockInfo)
    {
        _BlockInfo->IoBuffer = nullptr;
    }
    _SectionData = nullptr;

    Complete(Status);
}

void
MBInfoAccess::AsyncWriteSectionContext::StartWriteSection(
    /* [in] */ std::uint64_t FileOffset,
    /* [in] */ KIoBuffer::SPtr& SectionData,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _State = Initial;
    
    _FileOffset = FileOffset;
    _SectionData = SectionData;
    
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at WriteSectionFSM
}

void
MBInfoAccess::AsyncWriteSectionContext::WriteSectionFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::AsyncWriteSectionContext::WriteSectionCompletion);

#ifdef VERBOSE
    KDbgCheckpointWData(0, "MBInfoAccess::AsyncWriteSectionContext::WriteSectionFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)_MBInfo->_ObjectState,
                        (std::uint64_t)0);
#endif
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }

    if (_MBInfo->_ObjectState == MBInfoAccess::InError)
    {
        Status = _MBInfo->_LastError;
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    do
    {
        switch (_State)
        {
            case Initial:
            {           
                //
                // Cleanup BlockInfo file and close the handle
                //
                _State = DetermineBlockToWrite;

                if ((_MBInfo->_ObjectState != MBInfoAccess::Opened) &&
                    (_MBInfo->_ObjectState != MBInfoAccess::Initializing))
                {
                    //
                    // Can't write if access is not opened
                    //
                    ktl::Invariant(false, "false");
                    
                    Status = ktl::status::internal_error;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                if (! _MBInfo->IsValidFileOffset(_FileOffset))
                {
                    //
                    // File offset must be within range
                    //
                    Status = ktl::status::invalid_parameter;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }

                if (_SectionData->QuerySize() > _MBInfo->_BlockSize)
                {
                    //
                    // Write buffer must be up to the size of the block
                    //
                    Status = ktl::status::invalid_parameter;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }

                std::uint64_t index = _FileOffset / _MBInfo->_BlockSize;
                _BlockInfo = &_MBInfo->_BlockInfo[(std::uint32_t)index];
                
                if (_BlockInfo->LatestCopy == NotKnown)
                {
                    //                  
                    // Since we should know where the latest copy of the
                    // section is located, there is a bug here
                    //
                    ktl::Invariant(false, "false");
                    
                    Status = ktl::status::internal_error;
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }

                //
                // Update header and write block to location to place next generation
                //
                _State = WriteBlock;

                _NextGenerationNumber = _BlockInfo->LatestGenerationNumber + 1; 
                _CopyType = _BlockInfo->LatestCopy == MBInfoAccess::CopyA ?
                                                              MBInfoAccess::CopyB : MBInfoAccess::CopyA;
                Status = _MBInfo->ChecksumSection(_SectionData,
                                                  _CopyType,
                                                  _NextGenerationNumber,
                                                  _FileOffset);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }

                Status = _MBInfo->_File->Transfer(KBlockFile::eForeground,
                                                  KBlockFile::eWrite,
                                                  _MBInfo->ActualFileOffset(_CopyType, _FileOffset),
                                                  *_SectionData,
                                                  completion,
                                                  this);
                
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, _FileOffset);
                    DoComplete(Status);
                    return;                 
                }
                
                return;
            }

            case WriteBlock:
            {
                //
                // Block successfully written, update BlockInfo data
                // structures and complete
                //
                _BlockInfo->LatestCopy = _CopyType;
                _BlockInfo->LatestGenerationNumber = _NextGenerationNumber;
                _BlockInfo->IoBuffer = _SectionData;

                DoComplete(ktl::status::success);
                return;
            }


            default:
            {
                ktl::Invariant(false, "false");

                Status = ktl::status::unsuccessful;
                KTraceFailedAsyncRequest(Status, this, _State, 0);            
                DoComplete(Status);
                return;
            }
        }

    } while(true);
}
            
void
MBInfoAccess::AsyncWriteSectionContext::OnReuse(
    )
{
    _State = NotAssigned;
    _BlockInfo = nullptr;
}

MBInfoAccess::AsyncWriteSectionContext::AsyncWriteSectionContext()
{
}

MBInfoAccess::AsyncWriteSectionContext::~AsyncWriteSectionContext()
{
}

ktl::StatusCode
MBInfoAccess::CreateAsyncWriteSectionContext(
    /* [out] */ AsyncWriteSectionContext::SPtr& Context
    )
{
    ktl::StatusCode status = ktl::status::success;
    AsyncWriteSectionContext::SPtr context;

    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncWriteSectionContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    context->_MBInfo = this;
    
    Context = std::move(context);
    
    return(status);
}


//
// AcquireExclusive
//

void MBInfoAccess::AsyncAcquireExclusiveContext::StartAcquireExclusive(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    ktl::Invariant(! _OwningExclusive, "! _OwningExclusive");
    Start(ParentAsyncContext, CallbackPtr);
    
    // Continued at OnStart
}

void
MBInfoAccess::AsyncAcquireExclusiveContext::OnStart()
{
    ktl::Invariant(! _OwningExclusive, "! _OwningExclusive");

    KAsyncContextBase::CompletionCallback completion(this, &MBInfoAccess::AsyncAcquireExclusiveContext::AcquireExclusiveCompletion);
    _ExclWaitContext->StartWaitUntilSet(this, completion);
    
    // Continued at AcquireExclusiveCompletion
}

void
MBInfoAccess::AsyncAcquireExclusiveContext::AcquireExclusiveCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();

    static_cast<void>(ParentAsync);
    
    if (ktl::status::succeeded(status))
    {
        //
        // Lock acquired, setup the data structures
        //
        ktl::Invariant(! _OwningExclusive, "! _OwningExclusive");
        ktl::Invariant(_MBInfo->_OwningAsync == nullptr, "_MBInfo->_OwningAsync == NULL");
        
        _OwningExclusive = true;
        _MBInfo->_OwningAsync = this;
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }
    
    Complete(status);
}

void
MBInfoAccess::AsyncAcquireExclusiveContext::OnCancel(
)
{
    _ExclWaitContext->Cancel(); 
}



ktl::StatusCode
MBInfoAccess::AsyncAcquireExclusiveContext::ReleaseExclusive(
)
{
    ktl::StatusCode status = ktl::status::resource_not_owned;
    
    if (_OwningExclusive)
    {
        if (_MBInfo->_OwningAsync == this)
        {
            //
            // Fix our state and release the lock
            //
            _OwningExclusive = false;
            _MBInfo->_OwningAsync = nullptr;
            _MBInfo->_ExclAccessEvent.SetEvent();
            status = ktl::status::success;
        } else {
            //
            // MBInfo does not think this async owns the lock
            //
            ktl::Invariant(false, "false");
        }       
    } else {
        //
        // Expect call only when owned
        //
        ktl::Invariant(false, "false");
    }

    return(status);
}

                
void
MBInfoAccess::AsyncAcquireExclusiveContext::OnReuse(
)
{
    //
    // Do not reuse if owning the lock
    //
    ktl::Invariant(! _OwningExclusive, "! _OwningExclusive");
    
    _ExclWaitContext->Reuse();
}

MBInfoAccess::AsyncAcquireExclusiveContext::AsyncAcquireExclusiveContext()
{
}

MBInfoAccess::AsyncAcquireExclusiveContext::~AsyncAcquireExclusiveContext()
{
    ktl::Invariant(! _OwningExclusive, "! _OwningExclusive");
}

ktl::StatusCode
MBInfoAccess::CreateAsyncAcquireExclusiveContext(
    /* [out] */ AsyncAcquireExclusiveContext::SPtr& Context
)
{
    ktl::StatusCode status = ktl::status::success;
    AsyncAcquireExclusiveContext::SPtr context;
    
    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncAcquireExclusiveContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    context->_MBInfo = this;

    status = _ExclAccessEvent.CreateWaitContext(GetThisAllocationTag(),
                                                 GetThisAllocator(),
                                                 context->_ExclWaitContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    Context = std::move(context);
    
    return(status);
}


//
// Shared Container Metadata Block Access
//
SharedLCMBInfoAccess::SharedLCMBInfoAccess(
) : _AvailableEntries(GetThisAllocator())
{
}

SharedLCMBInfoAccess::~SharedLCMBInfoAccess(
)
{
}

ktl::StatusCode
SharedLCMBInfoAccess::Create(
    /* [out] */ SharedLCMBInfoAccess::SPtr& Context,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ std::optional<std::wstring_view> Path,
    /* [in] */ KtlLogContainerId ContainerId,
    /* [in] */ std::uint32_t MaxNumberStreams,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status = ktl::status::success;
    SharedLCMBInfoAccess::SPtr context;
    
    Context = nullptr;
    
    context = new (AllocationTag, Allocator) SharedLCMBInfoAccess();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    //
    // Allocate the underlying MBInfoAccess object
    //
    context->_BlockSize = sizeof(SharedLCSection);
    context->_NumberOfBlocks = MaxNumberStreams / _EntriesPerSection + (MaxNumberStreams % _EntriesPerSection != 0);
    status = MBInfoAccess::Create(context->_MBInfo,
                                  DiskId,
                                  Path,
                                  ContainerId,
                                  context->_NumberOfBlocks,
                                  context->_BlockSize,
                                  Allocator,
                                  AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }   

    //
    // Initialize our own data structures
    //
    context->_MaxNumberEntries = context->_NumberOfBlocks * context->_EntriesPerSection;
    status = context->_AvailableEntries.Reserve(context->_MaxNumberEntries);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    if (! context->_AvailableEntries.SetCount(context->_MaxNumberEntries))
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }
    
    for (std::uint32_t i = 0; i < context->_MaxNumberEntries; i++)
    {
        context->_AvailableEntries[i] = false;
    }
    
    context->_MaxNumberStreams = MaxNumberStreams;

    context->_OperationState = Unassigned;

    Context = std::move(context);
    
    return(status);
}

void
SharedLCMBInfoAccess::OnReuse(
    )
{
    _OperationState = Unassigned;
    _FinalStatus = ktl::status::success;
}

void
SharedLCMBInfoAccess::DispatchToFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
#ifdef VERBOSE
    KDbgCheckpointWData(0, "SharedLCMBInfoAccess::DispatchToFSM", Status,
                        (std::uint64_t)_OperationState,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif
    
    switch (_OperationState & ~0xFF)
    {
        case InitializeInitial:
        {
            InitializeMetadataFSM(Status, Async);
            break;
        }

        case CleanupInitial:
        {
            CleanupMetadataFSM(Status, Async);
            break;
        }
        
        case OpenInitial:
        {
            OpenMetadataFSM(Status, Async);
            break;
        }
        
        case CloseInitial:
        {
            CloseMetadataFSM(Status, Async);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
}

void
SharedLCMBInfoAccess::OnStart(
    )
{   
    ktl::Invariant((_OperationState == InitializeInitial) ||
            (_OperationState == CleanupInitial) ||
            (_OperationState == OpenInitial) ||
            (_OperationState == CloseInitial), "(_OperationState == InitializeInitial) || (_OperationState == CleanupInitial) || (_OperationState == OpenInitial) || (_OperationState == CloseInitial)");

    DispatchToFSM(ktl::status::success, nullptr);
}

void
SharedLCMBInfoAccess::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::SharedLCMBInfoAccessCompletion);
    
    switch (_OperationState & ~0xFF)
    {
        case InitializeInitial:
        {            
            break;
        }

        case CleanupInitial:
        {
            break;
        }
        
        case OpenInitial:
        {
            if (! ktl::status::succeeded(Status) && (_OperationState > OpenOpenFile))
            {
                //
                // We encountered an error while processing the info so
                // we need to close the underlying layer before
                // propogating back the error
                //
                _OperationState = OpenCloseOnError;
                _FinalStatus = Status;

                _MBInfo->Reuse();
                _MBInfo->StartCloseMetadataBlock(this,
                                                 completion);
                return;
            }
            
            for (std::uint32_t i = 0; i < _ParallelCount; i++)
            {
                _SectionAsync[i] = nullptr;
            }

            break;
        }
        
        case CloseInitial:
        {
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
    
    if (ktl::status::succeeded(Status))
    {
        _OperationState = Completed;
    } else {
        _OperationState = CompletedWithError;
    }

    Complete(Status);
}

void
SharedLCMBInfoAccess::SharedLCMBInfoAccessCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    DispatchToFSM(Async.Status(), &Async);
}

void
SharedLCMBInfoAccess::StartInitializeMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = InitializeInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at SharedLCMBInfoAccess::InitializeMetadataFSM
}


void SharedLCMBInfoAccess::InitializeMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::SharedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, _CompletionCounter);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case InitializeInitial:
        {
            //
            // First step is to get the lower layer to create and
            // initialize our file
            //
            _OperationState = InitializeCreateFile;
            
            _MBInfo->Reuse();
            _MBInfo->StartInitializeMetadataBlock(nullptr,
                                                  this,
                                                  completion);

            break;
        }

        case InitializeCreateFile:
        {
            //
            // If the lower layer was successful then we are good to
            // go. Since the lower layer initializes all blocks to
            // zeros and unused streams are also marked with zero guid
            // then there is nothing more to do.
            //            
            DoComplete(ktl::status::success);
            
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
SharedLCMBInfoAccess::StartCleanupMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = CleanupInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at SharedLCMBInfoAccess::CleanupMetadataFSM
}

void
SharedLCMBInfoAccess::CleanupMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::SharedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case CleanupInitial:
        {
            //
            // Pass down to lower layer to delete the file
            //            
            _OperationState = CleanupDeleteFile;

            _MBInfo->Reuse();
            _MBInfo->StartCleanupMetadataBlock(this,
                                               completion);

            break;
        }

        case CleanupDeleteFile:
        {
            //
            // File successfully deleted
            //
            DoComplete(ktl::status::success);
            
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}

SharedLCMBInfoAccess::LCEntryEnumAsync::LCEntryEnumAsync()
{
}

SharedLCMBInfoAccess::LCEntryEnumAsync::~LCEntryEnumAsync()
{
}

void
SharedLCMBInfoAccess::LCEntryEnumAsync::OnStart()
{
    ktl::StatusCode status;
    
    status = _EnumCallback(*this);

    if (status != ktl::status::pending)
    {
        Complete(status);
    }
}

void
SharedLCMBInfoAccess::LCEntryEnumAsync::StartCallback(
    /* [in] */ SharedLCEntry& Entry,
    /* [in] */ LCEntryEnumCallback EnumCallback,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Entry = Entry;
    _EnumCallback = EnumCallback;
    Start(ParentAsyncContext, CallbackPtr);
}

void
SharedLCMBInfoAccess::LCSectionAsync::OnCompleted(
    )
{
    _SectionData = nullptr;
}

void
SharedLCMBInfoAccess::LCSectionAsync::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::LCSectionAsync::OperationCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _BlockIndex, _EntryIndex);
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            _State = ReadLCSection;
            _ReadAsync->StartReadSection(_BlockIndex * _LCMBInfo->GetBlockSize(),
                                         _LCMBInfo->GetBlockSize(),
                                         true,                  // Return contents in _SectionData
                                         &_SectionData,
                                         this,
                                         completion);
            break;
        }


        case ReadLCSection:
        {
            //
            // _Index is the index to the entry within the current section we are processing
            // _EntryIndex is the index to the entry within all sections
            //
            _Index = 0;
            _EntryIndex = _BlockIndex * _LCMBInfo->GetEntriesPerSection();
            
            ktl::Invariant(_SectionData->QueryNumberOfIoBufferElements() == 1, "_SectionData->QueryNumberOfIoBufferElements() == 1");
            SharedLCSection* section = (SharedLCSection*)(_SectionData->First()->GetBuffer());

            if (! _LCMBInfo->IsValidSection(section, _EntryIndex))
            {
                //
                // Something is wrong with this section, this
                // bad section will ruin the whole thing
                //
                Status = K_STATUS_LOG_STRUCTURE_FAULT;
                KTraceFailedAsyncRequest(Status, this, _EntryIndex, _BlockIndex);
                Complete(Status);
                return;
            }
                        
            // fall through
            _State = ProcessLCSection;
        }

        case ProcessLCSection:
        {               
            opensf::guid nullGUID = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
            SharedLCSection* section = (SharedLCSection*)(_SectionData->First()->GetBuffer());

            while ( _Index < _LCMBInfo->GetEntriesPerSection())
            {
                SharedLCEntry* entry = &section->Entries[_Index];

                if ((entry->Index != _EntryIndex) && (entry->Index != 0))
                {
                    //
                    // Something is wrong with this entry, this
                    // bad entry will ruin the whole thing
                    //
                    Status = K_STATUS_LOG_STRUCTURE_FAULT;
                    KTraceFailedAsyncRequest(Status, this, _BlockIndex, _EntryIndex);
                    Complete(Status);
                    return;
                }

                if (entry->LogStreamId.Get() != nullGUID)
                {
                    //
                    // Since there is an entry in the table, go ahead
                    // and perform the callback so that the entry is
                    // processed
                    //
                    _LCMBInfo->MarkAvailableEntry(_EntryIndex, false);
                    
                    _EntryIndex++;
                    _Index++;
                    
                    if (_EnumCallback)
                    {
                        _EnumAsync->Reuse();
                        _EnumAsync->StartCallback(*entry,
                                                  _EnumCallback,
                                                  this,
                                                  completion);
                        return;
                    }
                }
                else {
                    //
                    // Note that this is a free index
                    //                          
                    _LCMBInfo->MarkAvailableEntry(_EntryIndex, true);
                    
                    _EntryIndex++;
                    _Index++;
                }
            }

            //
            // All entries have been processed
            //
            Complete(ktl::status::success);
            return;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}

void
SharedLCMBInfoAccess::LCSectionAsync::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
SharedLCMBInfoAccess::LCSectionAsync::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
SharedLCMBInfoAccess::LCSectionAsync::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");

    FSMContinue(ktl::status::success);
}


void
SharedLCMBInfoAccess::LCSectionAsync::StartProcessLCSection(
    /* [in] */ std::uint32_t BlockIndex,
    /* [in][optional] */ LCEntryEnumCallback EnumCallback,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _BlockIndex = BlockIndex;
    _EnumCallback = EnumCallback;
    Start(ParentAsyncContext, CallbackPtr);
}

SharedLCMBInfoAccess::LCSectionAsync::~LCSectionAsync()
{
}

void
SharedLCMBInfoAccess::LCSectionAsync::OnReuse(
    )
{
    _ReadAsync->Reuse();
    _EnumAsync->Reuse();
}

SharedLCMBInfoAccess::LCSectionAsync::LCSectionAsync(
    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
    ) : _LCMBInfo(&LCMBInfo)
{
    ktl::StatusCode status;
    SharedLCMBInfoAccess::LCEntryEnumAsync::SPtr enumAsync;
    MBInfoAccess::AsyncReadSectionContext::SPtr readAsync;

    status = _LCMBInfo->_MBInfo->CreateAsyncReadSectionContext(readAsync);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }   
                    
    enumAsync = new(GetThisAllocationTag(), GetThisAllocator()) LCEntryEnumAsync();
    if (! enumAsync)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, this, sizeof(LCEntryEnumAsync), 0);
        SetConstructorStatus(ktl::status::insufficient_resources);
        return;
    }
    
    status = enumAsync->Status();
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }   

    _ReadAsync = std::move(readAsync);
    _EnumAsync = std::move(enumAsync);
}

ktl::StatusCode
SharedLCMBInfoAccess::CreateLCSectionAsync(
    /* [out] */ LCSectionAsync::SPtr& Context
    )
{
    ktl::StatusCode status;
    SharedLCMBInfoAccess::LCSectionAsync::SPtr context;

    Context = nullptr;

    context = new (GetThisAllocationTag(), GetThisAllocator()) LCSectionAsync(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, sizeof(LCSectionAsync), GetThisAllocationTag());
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);
    
    return(ktl::status::success);
}


void
SharedLCMBInfoAccess::StartOpenMetadataBlock(
    /* [in][optional] */ LCEntryEnumCallback EnumCallback,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = OpenInitial;
    _EnumCallback = EnumCallback;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at SharedLCMBInfoAccess::OpenMetadataFSM
}

void SharedLCMBInfoAccess::OpenMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::SharedLCMBInfoAccessCompletion);

    switch (_OperationState)
    {
        case OpenInitial:
        {
            //
            // Allocate resources we need for parallel reads
            //
            std::uint32_t count = _ParallelCount;
            
            if (count > _NumberOfBlocks)
            {
                count = _NumberOfBlocks;
            }
            
            for (std::uint32_t i = 0; i < count; i++)
            {
                Status = CreateLCSectionAsync(_SectionAsync[i]);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                    DoComplete(Status);
                    return;             
                }               
            }
                                    
            _FinalStatus = ktl::status::success;

            //
            // Open access to the file we use to store our data
            //
            _OperationState = OpenOpenFile;
            _MBInfo->Reuse();
            _MBInfo->StartOpenMetadataBlock(this,
                                            completion);

            break;
        }

        case OpenOpenFile:
        {
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, 0, (std::uint64_t)Async);
                DoComplete(Status);
                return;             
            }
            
            _OperationState = OpenProcessSectionData;

            //
            // Start the first set of parallel reads
            //
            std::uint32_t count = _ParallelCount;
            
            if (count > _NumberOfBlocks)
            {
                count = _NumberOfBlocks;
            }
            
            _NextBlockIndexToRead = 0;
            _CompletionCounter = count;

            for (std::uint32_t i = 0; i < count; i++)
            {
                _SectionAsync[i]->StartProcessLCSection(_NextBlockIndexToRead,
                                                       _EnumCallback,
                                                       this,
                                                       completion);
                _NextBlockIndexToRead++;
            }
            
            break;          
        }

        case OpenProcessSectionData:
        {       
            _CompletionCounter--;
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _CompletionCounter, (std::uint64_t)Async);
                _FinalStatus = Status;
            }

            if ((ktl::status::succeeded(_FinalStatus)) && (_NextBlockIndexToRead < _NumberOfBlocks))
            {
                LCSectionAsync* async = (LCSectionAsync*)Async;
                async->Reuse();
                async->StartProcessLCSection(_NextBlockIndexToRead,
                                             _EnumCallback,
                                             this,
                                             completion);
                _NextBlockIndexToRead++;
                _CompletionCounter++;
            }


            if (_CompletionCounter == 0)
            {
                DoComplete(_FinalStatus);
                return;
            }
            
            break;
        }

        case OpenCloseOnError:
        {
            ktl::Invariant(! ktl::status::succeeded(_FinalStatus), "! ktl::status::succeeded(_FinalStatus)");
            DoComplete(_FinalStatus);
            break;
        }
                
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void
SharedLCMBInfoAccess::StartCloseMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = CloseInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at SharedLCMBInfoAccess::CloseMetadataFSM
}

void SharedLCMBInfoAccess::CloseMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::SharedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case CloseInitial:
        {
            //
            // Close up the underlying layer
            //
            _OperationState = CloseFileClosed;

            _MBInfo->Reuse();
            _MBInfo->StartCloseMetadataBlock(this,
                                             completion);
            break;
        }
        
        case CloseFileClosed:
        {
            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void SharedLCMBInfoAccess::FreeAvailableEntry(
    /* [in] */ std::uint32_t Index
    )
{           
    std::lock_guard guard(_Lock);
    ktl::Invariant(! _AvailableEntries[Index], "! _AvailableEntries[Index]");
    _AvailableEntries[Index] = true;
}

ktl::StatusCode SharedLCMBInfoAccess::AllocateAvailableEntry(
    /* [out] */ std::uint32_t& Index
    )
{

    std::lock_guard guard(_Lock);
    for (std::uint32_t i = 0; i < _MaxNumberEntries; i++)
    {
        if (_AvailableEntries[i])
        {
            _AvailableEntries[i] = false;
            Index = i;
            return ktl::status::success;
        }
    }

    return(ktl::status::no_more_entries);
}


//
// AddEntry
//
void
SharedLCMBInfoAccess::AsyncAddEntryContext::AddEntryCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    AddEntryFSM(Async.Status());
}

void SharedLCMBInfoAccess::AsyncAddEntryContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    ktl::StatusCode statusDontCare;
    
    if (_State > AcquireExclusiveLock)
    {
        statusDontCare = _MBInfoLock->ReleaseExclusive();
        if (! ktl::status::succeeded(statusDontCare))
        {
            KTraceFailedAsyncRequest(statusDontCare, this, _State, 0);                      
        }
    }

    if (_EntryIndex != (std::uint32_t)-1)
    {
        _SLCMB->FreeAvailableEntry(_EntryIndex);
        _EntryIndex = (std::uint32_t)-1;
    }
    
    _Alias = nullptr;
    _DedicatedContainerPath = nullptr;
    _EntrySection = nullptr;

    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
            
    Complete(Status);
}

                
void
SharedLCMBInfoAccess::AsyncAddEntryContext::StartAddEntry(
    /* [in] */ KtlLogStreamId StreamId,
    /* [in] */ std::uint32_t MaxLLMetadataSize,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::int64_t StreamSize,
    /* [in] */ DispositionFlags Flags,
    /* [in] */ KStringView const * DedicatedContainerPath,
    /* [in] */ KStringView const * Alias,
    /* [out] */ std::uint32_t* EntryIndex,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _State = Initial;
    _StreamId = StreamId;
    _MaxLLMetadataSize = MaxLLMetadataSize;
    _MaxRecordSize = MaxRecordSize;
    _StreamSize = StreamSize;
    _Flags = Flags;

    _EntryIndexPtr = EntryIndex;
    *_EntryIndexPtr = (std::uint32_t)-1;
    
    _EntryIndex = (std::uint32_t)-1;

    if (Alias)
    {
        KString::SPtr alias = KString::Create(*Alias, GetThisAllocator());
        _Alias.Attach(alias.Detach());
        if (! _Alias)
        {
            _State = InitialError;
            KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
            _FinalStatus = ktl::status::insufficient_resources;
        }
    } else {
        _Alias = nullptr;
    }

    if (DedicatedContainerPath)
    {   
        KString::SPtr path = KString::Create(*DedicatedContainerPath, GetThisAllocator());
        _DedicatedContainerPath.Attach(path.Detach());
        if (! _DedicatedContainerPath)
        {
            _State = InitialError;
            KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
            _FinalStatus = ktl::status::insufficient_resources;
        }
    } else {
        _DedicatedContainerPath = nullptr;
    }
                
    Start(ParentAsyncContext, CallbackPtr);
}

void
SharedLCMBInfoAccess::AsyncAddEntryContext::OnStart(
    )
{
    ktl::Invariant((_State == Initial) ||
           (_State == InitialError), "(_State == Initial) || (_State == InitialError)");

    if (_State == InitialError)
    {
        KTraceFailedAsyncRequest(_FinalStatus, this, _State, 0);            
        DoComplete(_FinalStatus);
    } else {                
        AddEntryFSM(ktl::status::success);
    }
}

void
SharedLCMBInfoAccess::AsyncAddEntryContext::AddEntryFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::AsyncAddEntryContext::AddEntryCompletion);

#ifdef VERBOSE
    KDbgCheckpointWData(0, "SharedLCMBInfoAccess::AsyncAddEntryContext::AddEntryFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            //
            // First Step is to acquire the lock
            //
            _State = AcquireExclusiveLock;

            _MBInfoLock->Reuse();
            _MBInfoLock->StartAcquireExclusive(this,
                                               completion);
            break;
        }
        
        case AcquireExclusiveLock:
        {
            //
            // Next step is to find a free space to put the new entry
            // and read its section
            //
            _State = FindFreeEntry;
            
            Status = _SLCMB->AllocateAvailableEntry(_EntryIndex);           
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _ReadContext->Reuse();
            _ReadContext->StartReadSection(_SLCMB->EntryIndexToFileOffset(_EntryIndex),
                                           _SLCMB->_BlockSize,
                                          false,
                                          &_EntrySection,
                                          this,
                                          completion);
                        
            break;
        }
        
        case FindFreeEntry:
        {
            //
            // Now update the entry in the section and write back to the metadata block
            //          
            _State = WriteSection;

            ktl::Invariant(_EntrySection->QueryNumberOfIoBufferElements() == 1, "_EntrySection->QueryNumberOfIoBufferElements() == 1");
            SharedLCSection* section = (SharedLCSection*)(_EntrySection->First()->GetBuffer());

            if (! _SLCMB->IsValidSection(section, _EntryIndex))
            {
                //
                // Something is wrong with this section, this
                // bad section will ruin the whole thing
                //
                Status = K_STATUS_LOG_STRUCTURE_FAULT;
                KTraceFailedAsyncRequest(Status, this, _State, _EntryIndex);
                DoComplete(Status);
                return;                         
            }
            
            std::uint32_t sectionIndex = _SLCMB->EntryIndexToSectionIndex(_EntryIndex);
            SharedLCEntry* entry = &section->Entries[sectionIndex];

            entry->LogStreamId = _StreamId;
            entry->MaxLLMetadataSize = _MaxLLMetadataSize;
            entry->MaxRecordSize = _MaxRecordSize;
            entry->StreamSize = _StreamSize;
            entry->Flags = _Flags;
            entry->Index = _EntryIndex;

            if (_Alias)
            {
                ktl::Invariant(_Alias->Length() <= KtlLogContainer::MaxAliasLength, "_Alias->Length() <= KtlLogContainer::MaxAliasLength");
                std::uint32_t len = std::min<std::uint32_t>(KtlLogContainer::MaxAliasLength, _Alias->Length());
                
                KMemCpySafe(entry->AliasName, sizeof(entry->AliasName), *_Alias, len*sizeof(opensf::utf16::code_unit));
                entry->AliasName[len] = 0;
            } else {
                *entry->AliasName = 0;
            }

            if (_DedicatedContainerPath)
            {
                ktl::Invariant(_DedicatedContainerPath->Length() <= (KtlLogManager::MaxPathnameLengthInChar-1), "_DedicatedContainerPath->Length() <= (KtlLogManager::MaxPathnameLengthInChar-1)");
                std::uint32_t len = std::min<std::uint32_t>(KtlLogManager::MaxPathnameLengthInChar-1, _DedicatedContainerPath->Length());
                
                KMemCpySafe(
                    entry->PathToDedicatedContainer, 
                    KtlLogManager::MaxPathnameLengthInChar*sizeof(opensf::utf16::code_unit),
                    *_DedicatedContainerPath, 
                    len*sizeof(opensf::utf16::code_unit));

                entry->PathToDedicatedContainer[len] = 0;
            } else {
                *entry->PathToDedicatedContainer = 0;
            }

            _SLCMB->SetSectionHeader(section, _EntryIndex);
            
            _WriteContext->Reuse();
            _WriteContext->StartWriteSection(_SLCMB->EntryIndexToFileOffset(_EntryIndex),
                                             _EntrySection,
                                             this,
                                             completion);                                    
            break;
        }
        
        case WriteSection:
        {
            //
            // All done successfully
            //
            *_EntryIndexPtr = _EntryIndex;
            _EntryIndex = (std::uint32_t)-1;
            
            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _State, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
SharedLCMBInfoAccess::AsyncAddEntryContext::OnReuse(
    )
{
    _State = NotAssigned;
    _FinalStatus = ktl::status::success;
}

SharedLCMBInfoAccess::AsyncAddEntryContext::AsyncAddEntryContext()
{
}

SharedLCMBInfoAccess::AsyncAddEntryContext::~AsyncAddEntryContext()
{
}

ktl::StatusCode
SharedLCMBInfoAccess::CreateAsyncAddEntryContext(
    /* [out] */ SharedLCMBInfoAccess::AsyncAddEntryContext::SPtr& Context
    )
{
    ktl::StatusCode status = ktl::status::success;
    AsyncAddEntryContext::SPtr context;
    
    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncAddEntryContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    status = _MBInfo->CreateAsyncAcquireExclusiveContext(context->_MBInfoLock);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }   
    
    status = _MBInfo->CreateAsyncWriteSectionContext(context->_WriteContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _MBInfo->CreateAsyncReadSectionContext(context->_ReadContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_SLCMB = this;
    context->_DedicatedContainerPath = nullptr;
    context->_Alias = nullptr;
    context->_FinalStatus = ktl::status::success;
    context->_State = SharedLCMBInfoAccess::AsyncAddEntryContext::NotAssigned;
    
    Context = std::move(context);
    
    return(status);
}


//
// UpdateEntry
//
void
SharedLCMBInfoAccess::AsyncUpdateEntryContext::UpdateEntryCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    UpdateEntryFSM(Async.Status());
}

void SharedLCMBInfoAccess::AsyncUpdateEntryContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    ktl::StatusCode statusDontCare;
    
    if (_State > AcquireExclusiveLock)
    {
        statusDontCare = _MBInfoLock->ReleaseExclusive();
        if (! ktl::status::succeeded(statusDontCare))
        {
            KTraceFailedAsyncRequest(statusDontCare, this, _State, 0);                      
        }
    }

    _Alias = nullptr;
    _DedicatedContainerPath = nullptr;
    _EntrySection = nullptr;

    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
            
    Complete(Status);
}
                
void
SharedLCMBInfoAccess::AsyncUpdateEntryContext::StartUpdateEntry(
    /* [in] */ KtlLogStreamId StreamId,
    /* [in] */ KStringView const * DedicatedContainerPath,
    /* [in] */ KStringView const * Alias,
    /* [in] */ DispositionFlags Flags,
    /* [in] */ bool RemoveEntry,
    /* [in] */ std::uint32_t EntryIndex,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _State = Initial;
    _StreamId = StreamId;
    _EntryIndex = EntryIndex;
    _RemoveEntry = RemoveEntry;
    _Flags = Flags;

    if (EntryIndex > _SLCMB->_MaxNumberEntries)
    {
        ktl::Invariant(false, "false");
        _State = InitialError;
        _FinalStatus = ktl::status::invalid_parameter;
    }
    
    if (Alias)
    {
        KString::SPtr alias = KString::Create(*Alias, GetThisAllocator());
        _Alias.Attach(alias.Detach());
        if (! _Alias)
        {
            _State = InitialError;
            KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
            _FinalStatus = ktl::status::insufficient_resources;
        }
    } else {
        _Alias = nullptr;
    }

    if (DedicatedContainerPath)
    {
        KString::SPtr dedicatedContainerPath = KString::Create(*DedicatedContainerPath, GetThisAllocator());
        _DedicatedContainerPath.Attach(dedicatedContainerPath.Detach());
        if (! _DedicatedContainerPath)
        {
            _State = InitialError;
            KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
            _FinalStatus = ktl::status::insufficient_resources;
        }
    } else {
        _DedicatedContainerPath = nullptr;
    }
                
    Start(ParentAsyncContext, CallbackPtr);
}

void
SharedLCMBInfoAccess::AsyncUpdateEntryContext::OnStart(
    )
{
    ktl::Invariant((_State == Initial) ||
           (_State == InitialError), "(_State == Initial) || (_State == InitialError)");

    if (_State == InitialError)
    {
        KTraceFailedAsyncRequest(_FinalStatus, this, _State, 0);            
        DoComplete(_FinalStatus);
    } else {        
        UpdateEntryFSM(ktl::status::success);
    }
}

void
SharedLCMBInfoAccess::AsyncUpdateEntryContext::UpdateEntryFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &SharedLCMBInfoAccess::AsyncUpdateEntryContext::UpdateEntryCompletion);

#ifdef VERBOSE
    KDbgCheckpointWData(0, "SharedLCMBInfoAccess::AsyncUpdatedEntryContext::UpdateEntryFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            //
            // First Step is to acquire the lock
            //
            _State = AcquireExclusiveLock;

            _MBInfoLock->Reuse();
            _MBInfoLock->StartAcquireExclusive(this,
                                               completion);
            break;
        }
        
        case AcquireExclusiveLock:
        {
            //
            // Next step is to find a free space to put the new entry
            // and read its section
            //          
            _State = FindEntry;

            _ReadContext->Reuse();
            _ReadContext->StartReadSection(_SLCMB->EntryIndexToFileOffset(_EntryIndex),
                                           _SLCMB->_BlockSize,
                                          false,
                                          &_EntrySection,
                                          this,
                                          completion);
                        
            break;
        }
        
        case FindEntry:
        {
            //
            // Now update the entry in the section and write back to the metadata block
            //
            
            _State = WriteSection;
            
            ktl::Invariant(_EntrySection->QueryNumberOfIoBufferElements() == 1, "_EntrySection->QueryNumberOfIoBufferElements() == 1");
            SharedLCSection* section = (SharedLCSection*)(_EntrySection->First()->GetBuffer());
            
            if (! _SLCMB->IsValidSection(section, _EntryIndex))
            {
                //
                // Something is wrong with this section, this
                // bad section will ruin the whole thing
                //
                Status = K_STATUS_LOG_STRUCTURE_FAULT;
                KTraceFailedAsyncRequest(Status, this, _State, _EntryIndex);
                DoComplete(Status);
                return;                         
            }
            
            std::uint32_t sectionIndex = _SLCMB->EntryIndexToSectionIndex(_EntryIndex);
            SharedLCEntry* entry = &section->Entries[sectionIndex];

            ktl::Invariant(entry->Index == _EntryIndex, "entry->Index == _EntryIndex");
            ktl::Invariant(entry->LogStreamId.Get() == _StreamId.Get(), "entry->LogStreamId.Get() == _StreamId.Get()");

            if (_RemoveEntry)
            {
                KGuid nullGUID(true);
                
                entry->LogStreamId = nullGUID;
            }                                   

            if (_Alias)
            {
                ktl::Invariant(_Alias->Length() <= KtlLogContainer::MaxAliasLength, "_Alias->Length() <= KtlLogContainer::MaxAliasLength");
                std::uint32_t len = std::min<std::uint32_t>(KtlLogContainer::MaxAliasLength, _Alias->Length());
                
                KMemCpySafe(entry->AliasName, KtlLogManager::MaxPathnameLengthInChar*sizeof(opensf::utf16::code_unit), *_Alias, len*sizeof(opensf::utf16::code_unit));
                entry->AliasName[len] = 0;
            }

            if (_DedicatedContainerPath)
            {
                ktl::Invariant(_DedicatedContainerPath->Length() <= (KtlLogManager::MaxPathnameLengthInChar-1), "_DedicatedContainerPath->Length() <= (KtlLogManager::MaxPathnameLengthInChar-1)");
                std::uint32_t len = std::min<std::uint32_t>(KtlLogManager::MaxPathnameLengthInChar-1, _DedicatedContainerPath->Length());
                
                KMemCpySafe(
                    entry->PathToDedicatedContainer, 
                    _DedicatedContainerPath->Length()*sizeof(opensf::utf16::code_unit),
                    *_DedicatedContainerPath, 
                    len*sizeof(opensf::utf16::code_unit));

                entry->PathToDedicatedContainer[len] = 0;
            }

            if (_Flags != (SharedLCMBInfoAccess::DispositionFlags)-1)
            {
                entry->Flags = _Flags;
            }

            _SLCMB->SetSectionHeader(section, _EntryIndex);
            
            _WriteContext->Reuse();
            _WriteContext->StartWriteSection(_SLCMB->EntryIndexToFileOffset(_EntryIndex),
                                            _EntrySection,
                                            this,
                                            completion);                                    
            break;
        }
        
        case WriteSection:
        {
            //
            // All done successfully
            //
            if (_RemoveEntry)
            {
                _SLCMB->FreeAvailableEntry(_EntryIndex);
            }
            
            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _State, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void
SharedLCMBInfoAccess::AsyncUpdateEntryContext::OnReuse(
    )
{
    _State = NotAssigned;
    _FinalStatus = ktl::status::success;
    _MBInfoLock->Reuse();
    _WriteContext->Reuse();
    _ReadContext->Reuse();
}

SharedLCMBInfoAccess::AsyncUpdateEntryContext::AsyncUpdateEntryContext()
{
}

SharedLCMBInfoAccess::AsyncUpdateEntryContext::~AsyncUpdateEntryContext()
{
}

ktl::StatusCode
SharedLCMBInfoAccess::CreateAsyncUpdateEntryContext(
    /* [out] */ SharedLCMBInfoAccess::AsyncUpdateEntryContext::SPtr& Context
    )
{
    ktl::StatusCode status = ktl::status::success;
    AsyncUpdateEntryContext::SPtr context;
    
    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncUpdateEntryContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    status = _MBInfo->CreateAsyncAcquireExclusiveContext(context->_MBInfoLock);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }   

    status = _MBInfo->CreateAsyncWriteSectionContext(context->_WriteContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _MBInfo->CreateAsyncReadSectionContext(context->_ReadContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_SLCMB = this;
    context->_DedicatedContainerPath = nullptr;
    context->_Alias = nullptr;
    context->_FinalStatus = ktl::status::success;
    context->_State = SharedLCMBInfoAccess::AsyncUpdateEntryContext::NotAssigned;
    
    Context = std::move(context);
    
    return(status);
}


//
// Dedicated Container Metadata Block Access
//

DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccess(
) : _InitialData(GetThisAllocator(), 1)
{
}

DedicatedLCMBInfoAccess::~DedicatedLCMBInfoAccess(
)
{
}

ktl::StatusCode
DedicatedLCMBInfoAccess::Create(
    /* [out] */ DedicatedLCMBInfoAccess::SPtr& Context,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ std::optional<std::wstring_view> Path,
    /* [in] */ KtlLogContainerId ContainerId,
    /* [in] */ std::uint32_t MaxMetadataSize,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status = ktl::status::success;
    DedicatedLCMBInfoAccess::SPtr context;
    
    Context = nullptr;
    
    context = new (AllocationTag, Allocator) DedicatedLCMBInfoAccess();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    //
    // Allocate the underlying MBInfoAccess object
    //
    if (MaxMetadataSize > std::numeric_limits<std::uint32_t>::max() - sizeof(DedicatedLCHeader))
    {
        KTraceFailedAsyncRequest(ktl::status::invalid_parameter, nullptr, MaxMetadataSize, 0);
        return ktl::status::invalid_parameter;
    }
    context->_MaxMetadataSize = MaxMetadataSize;
    context->_BlockSize = sizeof(DedicatedLCHeader) + MaxMetadataSize;
    context->_NumberOfBlocks = 1;
    status = MBInfoAccess::Create(context->_MBInfo,
                                  DiskId,
                                  Path,
                                  ContainerId,
                                  context->_NumberOfBlocks,
                                  context->_BlockSize,
                                  Allocator,
                                  AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }   

    //
    // Initialize our own data structures
    //
    context->_Header = nullptr;
    context->_HeaderIoBuffer = nullptr;
    context->_OperationState = Unassigned;

    Context = std::move(context);
    
    return(status);
}

void
DedicatedLCMBInfoAccess::OnReuse(
    )
{
    _OperationState = Unassigned;
    _FinalStatus = ktl::status::success;
}

void
DedicatedLCMBInfoAccess::DispatchToFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
#ifdef VERBOSE
    KDbgCheckpointWData(0, "DedicatedLCMBInfoAccess::DispatchToFSM", Status,
                        (std::uint64_t)_OperationState,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif
    
    switch (_OperationState & ~0xFF)
    {
        case InitializeInitial:
        {
            InitializeMetadataFSM(Status, Async);
            break;
        }

        case CleanupInitial:
        {
            CleanupMetadataFSM(Status, Async);
            break;
        }
        
        case OpenInitial:
        {
            OpenMetadataFSM(Status, Async);
            break;
        }
        
        case CloseInitial:
        {
            CloseMetadataFSM(Status, Async);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
}

void
DedicatedLCMBInfoAccess::OnStart(
    )
{   
    ktl::Invariant((_OperationState == InitializeInitial) ||
            (_OperationState == CleanupInitial) ||
            (_OperationState == OpenInitial) ||
            (_OperationState == CloseInitial), "(_OperationState == InitializeInitial) || (_OperationState == CleanupInitial) || (_OperationState == OpenInitial) || (_OperationState == CloseInitial)");

    DispatchToFSM(ktl::status::success, nullptr);
}

void
DedicatedLCMBInfoAccess::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccessCompletion);
    
    switch (_OperationState & ~0xFF)
    {
        case InitializeInitial:
        {
            _InitialData[0] = nullptr;
            break;
        }

        case CleanupInitial:
        {
            break;
        }
        
        case OpenInitial:
        {            
            if (! ktl::status::succeeded(Status) && (_OperationState > OpenOpenFile))
            {
                //
                // We encountered an error while processing the info so
                // we need to close the underlying layer before
                // propogating back the error
                //
                _OperationState = OpenCloseOnError;
                _FinalStatus = Status;

                _MBInfo->Reuse();
                _MBInfo->StartCloseMetadataBlock(this,
                                                 completion);
                return;
            }
            
            break;
        }
        
        case CloseInitial:
        {
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
    
    if (ktl::status::succeeded(Status))
    {
        _OperationState = Completed;
    } else {
        _OperationState = CompletedWithError;
    }

    Complete(Status);
}

void
DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccessCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    DispatchToFSM(Async.Status(), &Async);
}

void
DedicatedLCMBInfoAccess::StartInitializeMetadataBlock(
    /* [in] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = InitializeInitial;
    _SecurityDescriptor = SecurityDescriptor;
    
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at DedicatedLCMBInfoAccess::InitializeMetadataFSM
}


void DedicatedLCMBInfoAccess::InitializeMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case InitializeInitial:
        {
            void* p;
            DedicatedLCHeader* header;
            bool b;
            
            //
            // First step is to get the lower layer to create and
            // initialize our file
            //
            _OperationState = InitializeCreateFile;


            if (! _SecurityDescriptor)
            {
                Status = KBuffer::Create(0, _SecurityDescriptor, GetThisAllocator(), GetThisAllocationTag());
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                    DoComplete(Status);
                    return;
                }
            }
            
            if (_SecurityDescriptor->QuerySize() > _MaxSecurityDescriptorSize)
            {
                Status = ktl::status::invalid_parameter;
                KTraceFailedAsyncRequest(Status, this, _OperationState, _SecurityDescriptor ? _SecurityDescriptor->QuerySize() : 0);
                DoComplete(Status);
                return;             
            }

            b = _InitialData.SetCount(1);
            if (! b)
            {
                KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
                Status = ktl::status::insufficient_resources;
                KTraceFailedAsyncRequest(Status, this, _OperationState, 1);
                DoComplete(Status);
                return;                             
            }

            Status = KIoBuffer::CreateSimple(sizeof(DedicatedLCHeader),
                                             _InitialData[0],
                                             p,
                                             GetThisAllocator(),
                                             GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;
            }
            
            header = (DedicatedLCHeader*)p;
            header->MaxMetadataSize = _MaxMetadataSize;

            header->SecurityDescriptorSize = _SecurityDescriptor->QuerySize();
            KMemCpySafe(
                header->SecurityDescriptor, 
                sizeof(header->SecurityDescriptor), 
                _SecurityDescriptor->GetBuffer(), 
                _SecurityDescriptor->QuerySize());

            //
            // Initialize to -1 to indicate that the metadata block is
            // empty
            //
            header->ActualMetadataSize = (std::uint32_t)-1;
            
            _MBInfo->Reuse();
            _MBInfo->StartInitializeMetadataBlock(&_InitialData,
                                                  this,
                                                  completion);

            break;
        }

        case InitializeCreateFile:
        {
            //
            // If the lower layer was successful then we are good to
            // go. 
            //            
            DoComplete(ktl::status::success);
            
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
DedicatedLCMBInfoAccess::StartCleanupMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = CleanupInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at DedicatedLCMBInfoAccess::CleanupMetadataFSM
}

void
DedicatedLCMBInfoAccess::CleanupMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case CleanupInitial:
        {
            //
            // Pass down to lower layer to delete the file
            //            
            _OperationState = CleanupDeleteFile;

            _MBInfo->Reuse();
            _MBInfo->StartCleanupMetadataBlock(this,
                                               completion);

            break;
        }

        case CleanupDeleteFile:
        {
            //
            // File successfully deleted
            //
            DoComplete(ktl::status::success);
            
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
DedicatedLCMBInfoAccess::StartOpenMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = OpenInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at DedicatedLCMBInfoAccess::OpenMetadataFSM
}

void DedicatedLCMBInfoAccess::OpenMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case OpenInitial:
        {
            //
            // First step is to open the file we use to store our
            // data
            //
            _OperationState = OpenOpenFile;

            _MBInfo->Reuse();
            _MBInfo->StartOpenMetadataBlock(this,
                                            completion);

            break;
        }

        case OpenOpenFile:
        {
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, 0, (std::uint64_t)Async);
                DoComplete(Status);
                return;             
            }
            
            //
            // Next step is to read the section and cache the header
            //
            _OperationState = OpenReadHeader;

            MBInfoAccess::AsyncReadSectionContext::SPtr readContext;

            Status = _MBInfo->CreateAsyncReadSectionContext(readContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;             
            }

            readContext->StartReadSection(0,                          // File Offset
                                          sizeof(DedicatedLCHeader),
                                          false,                      // Cache results
                                          &_HeaderIoBuffer,
                                          this,
                                          completion);
            break;          
        }

        case OpenReadHeader:
        {       
            ktl::Invariant(_HeaderIoBuffer->QueryNumberOfIoBufferElements() == 1, "_HeaderIoBuffer->QueryNumberOfIoBufferElements() == 1");
            _Header = (DedicatedLCHeader*)(_HeaderIoBuffer->First()->GetBuffer());

            if (! IsValidHeader(_Header))
            {
                //
                // Something is wrong with this section, this
                // bad section will ruin the whole thing
                //
                Status = K_STATUS_LOG_STRUCTURE_FAULT;
                KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
                DoComplete(Status);
                return;                         
            }
                                            
            //
            // All is good
            //
            DoComplete(ktl::status::success);
            
            break;
        }

        case OpenCloseOnError:
        {
            ktl::Invariant(! ktl::status::succeeded(_FinalStatus), "! ktl::status::succeeded(_FinalStatus)");
            DoComplete(_FinalStatus);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void
DedicatedLCMBInfoAccess::StartCloseMetadataBlock(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OperationState = CloseInitial;
    Start(ParentAsyncContext, CallbackPtr);

    // Continued at DedicatedLCMBInfoAccess::CloseMetadataFSM
}

void DedicatedLCMBInfoAccess::CloseMetadataFSM(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ KAsyncContextBase* Async
    )
{
    static_cast<void>(Async);
    
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::DedicatedLCMBInfoAccessCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OperationState, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_OperationState)
    {
        case CloseInitial:
        {
            //
            // Close up the underlying layer
            //
            _OperationState = CloseFileClosed;

            _MBInfo->Reuse();
            _MBInfo->StartCloseMetadataBlock(this,
                                             completion);
            break;
        }
        
        case CloseFileClosed:
        {
            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _OperationState, 0);            
            DoComplete(Status);
            return;
        }
    }
}


//
// WriteMetadata
//
void
DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::WriteMetadataCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    WriteMetadataFSM(Async.Status());
}

void DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    ktl::StatusCode statusDontCare;
    
    if (_State > AcquireExclusiveLock)
    {
        statusDontCare = _MBInfoLock->ReleaseExclusive();
        if (! ktl::status::succeeded(statusDontCare))
        {
            KTraceFailedAsyncRequest(statusDontCare, this, _State, 0);                      
        }
    }

    _LLMetadata = nullptr;

    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
            
    Complete(Status);
}

                
void
DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::StartWriteMetadata(
    /* [in] */ KIoBuffer::SPtr& LLMetadata,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _State = Initial;
    _LLMetadata = LLMetadata;
                
    Start(ParentAsyncContext, CallbackPtr);
}

void
DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");

    WriteMetadataFSM(ktl::status::success);
}

void
DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::WriteMetadataFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::WriteMetadataCompletion);

#ifdef VERBOSE
    KDbgCheckpointWData(0, "DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::WriteMetadataFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif                                        
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            //
            // Validation of input parameters
            //
            if (_LLMetadata->QuerySize() > _DLCMB->_MaxMetadataSize)
            {
                Status = ktl::status::invalid_parameter;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            //
            // First Step is to acquire the lock
            //
            _State = AcquireExclusiveLock;

            _MBInfoLock->Reuse();
            _MBInfoLock->StartAcquireExclusive(this,
                                               completion);
            break;
        }
        
        case AcquireExclusiveLock:
        {
            //
            // Next step is to combined the cached header with the user
            // metadata into a single KIoBuffer
            //
            KIoBuffer::SPtr ioBuffer;
            
            _State = WriteMetadata;

            Status = KIoBuffer::CreateEmpty(ioBuffer,
                                            GetThisAllocator(),
                                            GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ktl::Invariant(_DLCMB->_HeaderIoBuffer->QueryNumberOfIoBufferElements() == 1, "_DLCMB->_HeaderIoBuffer->QueryNumberOfIoBufferElements() == 1");
            Status = ioBuffer->AddIoBufferElementReference(*_DLCMB->_HeaderIoBuffer->First(),
                                                           0,                // SourceStartingOffset
                                                           _DLCMB->_HeaderIoBuffer->QuerySize(),
                                                           GetThisAllocationTag());
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            for (KIoBufferElement* element = _LLMetadata->First(); element != nullptr; element = _LLMetadata->Next(*element))
            {
                Status = ioBuffer->AddIoBufferElementReference(*element,
                                                               0,                // SourceStartingOffset
                                                               element->QuerySize(),
                                                               GetThisAllocationTag());
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, (std::uint64_t)element);
                    DoComplete(Status);
                    return;
                }
            }
            
            _DLCMB->_Header->ActualMetadataSize = _LLMetadata->QuerySize();

            _WriteContext->Reuse();
            _WriteContext->StartWriteSection(0,                // File Offset
                                             ioBuffer,
                                             this,
                                             completion);
                        
            break;
        }
        
        case WriteMetadata:
        {
            //
            // All done successfully
            //
            
            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _State, 0);            
            DoComplete(Status);
            return;
        }
    }
}


void
DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::OnReuse(
    )
{
    _State = NotAssigned;
}

DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::AsyncWriteMetadataContext()
{
}

DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::~AsyncWriteMetadataContext()
{
}

ktl::StatusCode
DedicatedLCMBInfoAccess::CreateAsyncWriteMetadataContext(
    /* [out] */ DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::SPtr& Context
    )
{
    ktl::StatusCode status = ktl::status::success;
    AsyncWriteMetadataContext::SPtr context;
    
    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncWriteMetadataContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    status = _MBInfo->CreateAsyncAcquireExclusiveContext(context->_MBInfoLock);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }   
    
    status = _MBInfo->CreateAsyncWriteSectionContext(context->_WriteContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_DLCMB = this;
    context->_State = DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::NotAssigned;
    
    Context = std::move(context);
    
    return(status);
}


//
// ReadMetadata
//
void
DedicatedLCMBInfoAccess::AsyncReadMetadataContext::ReadMetadataCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ReadMetadataFSM(Async.Status());
}

void DedicatedLCMBInfoAccess::AsyncReadMetadataContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    ktl::StatusCode statusDontCare;
    
    if (_State > AcquireExclusiveLock)
    {
        statusDontCare = _MBInfoLock->ReleaseExclusive();
        if (! ktl::status::succeeded(statusDontCare))
        {
            KTraceFailedAsyncRequest(statusDontCare, this, _State, 0);                      
        }
    }

    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
            
    Complete(Status);
}
                
void
DedicatedLCMBInfoAccess::AsyncReadMetadataContext::StartReadMetadata(
    /* [out] */ KIoBuffer::SPtr& LLMetadata,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _State = Initial;

    _LLMetadata = &LLMetadata;
                
    Start(ParentAsyncContext, CallbackPtr);
}

void
DedicatedLCMBInfoAccess::AsyncReadMetadataContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");

    ReadMetadataFSM(ktl::status::success);
}

void
DedicatedLCMBInfoAccess::AsyncReadMetadataContext::ReadMetadataFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &DedicatedLCMBInfoAccess::AsyncReadMetadataContext::ReadMetadataCompletion);

#ifdef VERBOSE
    KDbgCheckpointWData(0, "DedicatedLCMBInfoAccess::AsyncReadMetadataContext::ReadMetadataFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
#endif
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            //
            // First Step is to acquire the lock
            //
            _State = AcquireExclusiveLock;

            *_LLMetadata = nullptr;
            
            _MBInfoLock->Reuse();
            _MBInfoLock->StartAcquireExclusive(this,
                                               completion);
            break;
        }
        
        case AcquireExclusiveLock:
        {
            //
            // Next step is to read in the metadata 
            //          
            _State = ReadMetadata;

            _ReadContext->Reuse();
            _ReadContext->StartReadSection(0,            // FileOffset
                                           _DLCMB->_BlockSize,
                                           false,
                                           &_IoBuffer,
                                           this,
                                           completion);
                        
            break;
        }
        
        case ReadMetadata:
        {
            //
            // Now extract the logical log metadata from the buffer read
            //            
            KIoBuffer::SPtr result;

            _State = ExtractLLMetadata;
            
            ktl::Invariant(_IoBuffer->QueryNumberOfIoBufferElements() == 1, "_IoBuffer->QueryNumberOfIoBufferElements() == 1");
            DedicatedLCHeader* header = (DedicatedLCHeader*)(_IoBuffer->First()->GetBuffer());
            
            if (! _DLCMB->IsValidHeader(header))
            {
                //
                // Something is wrong with this section, this
                // bad section will ruin the whole thing
                //
                Status = K_STATUS_LOG_STRUCTURE_FAULT;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;                         
            }

            if (header->ActualMetadataSize == (std::uint32_t)-1)
            {
                //
                // This indicates that the metadata block was never
                // written. In this case we report back an error
                //
                Status = ktl::status::object_name_not_found;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;                         
            }
            
            Status = KIoBuffer::CreateEmpty(result,
                                            GetThisAllocator(),
                                            GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = result->AddIoBufferElementReference(*_IoBuffer->First(),
                                                         sizeof(DedicatedLCHeader),
                                                         header->ActualMetadataSize,
                                                         GetThisAllocationTag());
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            *_LLMetadata = result;
            DoComplete(ktl::status::success);
            break;
        }
        
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _State, 0);            
            DoComplete(Status);
            return;
        }
    }
}

void
DedicatedLCMBInfoAccess::AsyncReadMetadataContext::OnReuse(
    )
{
    _State = NotAssigned;
}

DedicatedLCMBInfoAccess::AsyncReadMetadataContext::AsyncReadMetadataContext()
{
}

DedicatedLCMBInfoAccess::AsyncReadMetadataContext::~AsyncReadMetadataContext()
{
}

ktl::StatusCode
DedicatedLCMBInfoAccess::CreateAsyncReadMetadataContext(
    /* [out] */ DedicatedLCMBInfoAccess::AsyncReadMetadataContext::SPtr& Context
    )
{
    ktl::StatusCode status = ktl::status::success;
    AsyncReadMetadataContext::SPtr context;
    
    Context = nullptr;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncReadMetadataContext();
    if (context == nullptr)
    {
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    status = _MBInfo->CreateAsyncAcquireExclusiveContext(context->_MBInfoLock);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }   

    status = _MBInfo->CreateAsyncReadSectionContext(context->_ReadContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_DLCMB = this;
    context->_State = DedicatedLCMBInfoAccess::AsyncReadMetadataContext::NotAssigned;
    
    Context = std::move(context);
    
    return(status);
}
