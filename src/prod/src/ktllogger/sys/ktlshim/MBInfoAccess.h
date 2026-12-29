// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <optional>
#include <vector>

//
// This class provides access the to the metadata block information
// associated with a log container. It abstracts access to the data
// pages within the metadata blocks allowing the physical location to
// change as needed. Underlying the metadata block info are 2 copies of
// the data so that atomic updates of the blocks can be supported. This
// class also abstracts access to these blocks and the atomicity of the
// writes. It also exposes an exclusice lock over the entire
// metadata block to allow callers safe access to the data. The caller
// is expected to provide all locking to ensure that reads, writes and
// cached data are consistent. Typically this would require the
// metadata block user to take a lock before reading a page, updating
// the page and then writing the page.
//
// Applications use this class to read sections of the metadata block.
// A section must be a multiple of the 4KB page size and is the unit of
// read/write atomicity and verification (ie, checksum). The type of
// data held in the section is opaque to the MBInfoAccess class.
// However each section read or written must be preceeded by the MBInfoHeader
// as the MBInfoHeader is a common header used for data verification
// and determination of which copy is the most recent.
//
#pragma once
#include <mutex>

class MBInfoAccess : public KAsyncContextBase
{
    K_FORCE_SHARED(MBInfoAccess);
    
    public:

        //
        // Create an MBInfoAccess object that can be used to access
        // the metadata block info.
        //
        // Context - returns with the MBInfoAccess object
        //
        // ContainerId - Id for the log container to which the MBInfo
        //     is attached
        //
        // NumberOfBlocks - the number of metadata blocks in which the
        //     MBInfo is broken into. Each block has its own header.
        //
        // BlockSize - the size of each of the metadata blocks.
        //     BlockSize must be a multiple of 4K
        //
        // Allocator - allocator to use
        //
        // AllocationTag - tag used with allocator
        //
        static ktl::StatusCode Create(
            MBInfoAccess::SPtr& Context,
            KGuid DiskId,
            std::optional<std::wstring_view> Path,
            KtlLogContainerId ContainerId,
            std::uint32_t NumberOfBlocks,
            std::uint32_t BlockSize,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );


        //
        // This method will initialize a new metadata block by
        // allocating space for it from the underlying physical
        // container. It should only be called when the log container
        // is initially created. If the metadata block has already been
        // initialized then this will return an error.
        //
        void StartInitializeMetadataBlock(
            KArray<KIoBuffer::SPtr>* const InitializationData,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will cleanup any resources allocated when the
        // metadata block was initialized.
        //
        void StartCleanupMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will open access to a previously initialized
        // metadata block. The metadata block will remain open until
        // the metadata block is closed using StartCloseMetadataBlock
        //
        void StartOpenMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will close access to a previously opened
        // metadata block. 
        //
        void StartCloseMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will free any memory held for this metadata
        // block in the cache
        //
        void DumpCachedReads(
        );

        
// Leave public so unit tests can use MBInfoHeader
        
        //
        // This is the 256 byte header that must preceed any section
        // read or written. The caller should not access the fields in
        // the header as they are for MBInfoAccess class use only
        //
        typedef struct _MBInfoHeader
        {
            static const std::uint64_t Sig = 0xabacadaeeadacaba;
            static const std::uint32_t CurrentVersion = 1;

            // Fixed signature
            std::uint64_t Signature;
            // Offset of this section within the underlying container
            std::uint64_t FileOffset;
            // Generation number of this copy
            std::uint64_t Generation;
            // 64bit checksum for the metadata section
            std::uint64_t BlockChecksum;
            // Size of this section
            std::uint32_t SectionSize;
            // Version
            std::uint32_t Version;
            // Number of bytes for checksum
            std::uint32_t ChecksumSize;
            // Reserved
            std::uint32_t Reserved;
            std::int64_t Timestamp;
            // Padding to 256 bytes
            std::uint64_t Reserved1[25];
        } MBInfoHeader;
        static_assert(sizeof(MBInfoHeader) == 256, "MBInfoHeader must be 256 bytes in size");
        
    private:
        //
        // This struct holds information about each block within the
        // metadata block info
        //
        typedef enum { NotKnown, CopyA, CopyB } CopyTypeEnum;
        
        struct BlockInfo
        {
            std::uint64_t LatestGenerationNumber = 0;
            CopyTypeEnum LatestCopy = NotKnown;
            KIoBuffer::SPtr IoBuffer;
        };

        //
        // This method validates the section data read
        //
        ktl::StatusCode ValidateSection(
            KIoBuffer::SPtr& SectionData,
            CopyTypeEnum CopyType,
            std::uint64_t FileOffset,
            MBInfoHeader*& Header
        );

        //
        // This method initializes the header and sets the checksum
        // within it
        //
        ktl::StatusCode ChecksumSection(
            KIoBuffer::SPtr& SectionData,
            CopyTypeEnum CopyType,
            std::uint64_t GenerationNumber,
            std::uint64_t FileOffset
        );

        //
        // This method determines if the file offset is valid for use
        //
        bool IsValidFileOffset(
            std::uint64_t FileOffset
        )
        {
            if (((FileOffset % _BlockSize) != 0) ||
                 ((FileOffset + _BlockSize) > _TotalBlockSize))
            {
                return(false);
            }
            
            return(true);
        }

        //
        // This method will compute the actual file offset based on the
        // copy to be used
        //
        std::uint64_t ActualFileOffset(
            CopyTypeEnum CopyType,
            std::uint64_t FileOffset
        )
        {
            KInvariant((CopyType == CopyA) || (CopyType == CopyB));

            return( (CopyType == CopyA) ? FileOffset : (FileOffset + _TotalBlockSize) );
        }

        //
        // This method flags the whole metadata block as having an
        // error. All subsequent operations fail with this error
        //
        void SetError(
            ktl::StatusCode Status
        )
        {
            _ObjectState = InError;
            _LastError = Status;
        }
        
    protected:
        void
        OnStart(
            );

        void
        OnReuse(
            );

    private:
        enum { Unassigned,
               InitializeInitial = 0x100, InitializeDeleteFile, InitializeCreateFile, InitializeAllocateSpace,
                                          InitializeWriteCopyA, InitializeWriteCopyB,
                                          InitializeCloseFile,
                                          
               CleanupInitial =    0x200, CleanupFileRemoved,
               
               OpenInitial =       0x300, OpenOpenFile,         OpenReadBlocks,
                                          OpenFreeReadBuffers,
                                          
               CloseInitial =      0x400, CloseFileClosed,
               
               Completed, CompletedWithError } _OperationState;

        void DoComplete(
            ktl::StatusCode Status
            );
                
        void InitializeMetadataFSM(
            ktl::StatusCode Status
            );

        void CleanupMetadataFSM(
            ktl::StatusCode Status
            );

        void OpenMetadataFSM(
            ktl::StatusCode Status
            );

        void CloseMetadataFSM(
            ktl::StatusCode Status
            );

        void DispatchToFSM(
            ktl::StatusCode Status
            );
        
        void MBInfoAccessCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
    private:
        //
        // General members
        //
        enum { Closed,        // No access available; this is initial state or state after object closed
               Opened,        // Access available; this is state after a successful open
               Initializing,  // No access available; the file is being initialized
               Opening,       // No access available; the file is being opened
               InError        // Error encountered accessing MB info
                         } _ObjectState;

        std::wstring _FileName;

        KBlockFile::SPtr _File;
        
        std::uint32_t _NumberOfBlocks;
        std::uint32_t _BlockSize;
        std::uint32_t _TotalBlockSize;
        std::vector<BlockInfo> _BlockInfo;
        
        ktl::StatusCode _LastError;    // If object is InError ObjectState then this is the error that caused it
        
        KAsyncEvent _ExclAccessEvent;

        //
        // Parameters to api
        //
        KArray<KIoBuffer::SPtr>* _InitializationData;

        //
        // Members needed for functionality
        //
        std::uint32_t _CompletionCounter;
        ktl::StatusCode _FinalStatusOfWrites;
        ktl::StatusCode _FinalStatus;

    public:
        class AsyncAcquireExclusiveContext;
        
    private:
        AsyncAcquireExclusiveContext* _OwningAsync;


    public:

        //
        // This async is used to read a section from the metadata block
        //
        class AsyncReadSectionContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncReadSectionContext);

            friend MBInfoAccess;
            
            public:
                void StartReadSection(
                    std::uint64_t FileOffset,
                    std::uint32_t SectionSize,
                    bool CacheResults,
                    KIoBuffer::SPtr* SectionData,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                enum { NotAssigned, Initial, DetermineBlockToRead, GetBlockA, GetBlockB, GetLatestBlock, ReadBlockFromDisk,
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    ktl::StatusCode Status
                    );

                void ReadSectionFSM(
                    ktl::StatusCode Status
                    );
            
                void ReadSectionCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                MBInfoAccess::SPtr _MBInfo;         
                
                //
                // Parameters to api
                //
                bool _CacheResults;
                std::uint64_t _FileOffset;
                std::uint32_t _SectionSize;
                KIoBuffer::SPtr* _SectionData;
                                
                //
                // Members needed for functionality
                //
                BlockInfo* _BlockInfo;
                KIoBuffer::SPtr _CopyAIoBuffer;
                KIoBuffer::SPtr _CopyBIoBuffer;
        };
        
        friend AsyncReadSectionContext;
        
        ktl::StatusCode CreateAsyncReadSectionContext(AsyncReadSectionContext::SPtr& Context);
            
        //
        // This async is used to write a section from the metadata
        // block. 
        //
        class AsyncWriteSectionContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncWriteSectionContext);
            
            friend MBInfoAccess;
            
            public:             
                void StartWriteSection(
                    std::uint64_t FileOffset,
                    KIoBuffer::SPtr& SectionData,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );
            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                enum { NotAssigned, Initial, DetermineBlockToWrite, WriteBlock,
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    ktl::StatusCode Status
                    );

                void WriteSectionFSM(
                    ktl::StatusCode Status
                    );
            
                void WriteSectionCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                

            private:
                //
                // General members
                //
                MBInfoAccess::SPtr _MBInfo;         
                
                //
                // Parameters to api
                //
                std::uint64_t _FileOffset;
                KIoBuffer::SPtr _SectionData;
                                
                //
                // Members needed for functionality
                //
                BlockInfo* _BlockInfo;
                MBInfoAccess::CopyTypeEnum _CopyType;
                std::uint64_t _NextGenerationNumber;
        };

        friend AsyncWriteSectionContext;
        
        ktl::StatusCode CreateAsyncWriteSectionContext(AsyncWriteSectionContext::SPtr& Context);

        //
        // This async is used to acquire an exclusive lock on the
        // metadata info blocks
        //
        class AsyncAcquireExclusiveContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncAcquireExclusiveContext);
            
            friend MBInfoAccess;
            
            public:             
                void StartAcquireExclusive(
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

                ktl::StatusCode ReleaseExclusive(
                );
                
            protected:
                void OnStart();
                void OnCancel();
                void OnReuse();

            private:
                void AcquireExclusiveCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );              
                
            private:
                //
                // General members
                //
                MBInfoAccess::SPtr _MBInfo;         
                
                //
                // Parameters to api
                //
                                
                //
                // Members needed for functionality
                //
                bool _OwningExclusive;
                KAsyncEvent::WaitContext::SPtr _ExclWaitContext;
        };

        friend AsyncAcquireExclusiveContext;
        
        ktl::StatusCode CreateAsyncAcquireExclusiveContext(AsyncAcquireExclusiveContext::SPtr& Context);

};

//
// This class accesses the metadata block information that is associated
// with a shared log container.
//
class SharedLCMBInfoAccess : public KAsyncContextBase
{
    K_FORCE_SHARED(SharedLCMBInfoAccess);

    public:
        //
        // This creates an object that can be used to interact with the
        // shared log container metadata block information.
        //
        static ktl::StatusCode Create(
            SharedLCMBInfoAccess::SPtr& Context,
            KGuid DiskId,
            std::optional<std::wstring_view> Path,
            KtlLogContainerId ContainerId,
            std::uint32_t MaxNumberStreams,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );

        //
        // Each entry contains the extra information required for a logical
        // log stream. It is padded to 1024 bytes for future expansion and
        // ease of use. There are 63 entries in each section with a header
        // of 1K which means each section is 64K in size. The entire
        // metadata block can be composed of many different sections.
        //
        // NOTE: SharedLCEntryWithoutPadding and SharedLCEntry along
        // with SharedLCSectionWithoutPadding and SharedLCSection must
        // be kept in sync with each other to ensure correct alignment
        // and padding of entries.
        //
        static const std::uint32_t _EntriesPerSection = 63;
        inline std::uint32_t GetEntriesPerSection()
        {
            return(_EntriesPerSection);
        }

        enum DispositionFlags
        {
            FlagDeleted = 0,            
            FlagCreating = 1,
            FlagCreated = 2,
            FlagDeleting = 3
        };
                
    private:
        typedef struct
        {
            KtlLogStreamId LogStreamId;
            std::uint32_t Index;
            std::uint32_t MaxLLMetadataSize;
            std::uint32_t MaxRecordSize;
            std::int64_t StreamSize;
            DispositionFlags Flags;
            opensf::utf16::code_unit AliasName[KtlLogContainer::MaxAliasLength+1];
            opensf::utf16::code_unit PathToDedicatedContainer[KtlLogManager::MaxPathnameLengthInChar];
            std::uint8_t Padding[1];
        } SharedLCEntryWithoutPadding;

        //
        // Ensure that max pathname fits within an entry
        //
        static const std::uint32_t _SpaceAvailableForPathname = 1024 - FIELD_OFFSET(SharedLCEntryWithoutPadding, PathToDedicatedContainer);
        static_assert(KtlLogManager::MaxPathnameLengthInChar <= (_SpaceAvailableForPathname/sizeof(opensf::utf16::code_unit)), "KtlLogManager::MaxPathnameLengthInChar is too large");

    public:
        typedef struct
        {
            KtlLogStreamId LogStreamId;
            std::uint32_t Index;
            std::uint32_t MaxLLMetadataSize;
            std::uint32_t MaxRecordSize;
            std::int64_t StreamSize;
            DispositionFlags Flags;
            opensf::utf16::code_unit AliasName[KtlLogContainer::MaxAliasLength+1];
            opensf::utf16::code_unit PathToDedicatedContainer[KtlLogManager::MaxPathnameLengthInChar];
            std::uint8_t PaddingTo1024Bytes[1024 - FIELD_OFFSET(SharedLCEntryWithoutPadding, Padding)];
        } SharedLCEntry;

        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t SectionIndex;
            std::uint32_t TotalNumberSections;
            std::uint32_t TotalMaxNumberEntries;
            std::uint8_t Padding[1];
        } SharedLCSectionWithoutPadding;
        
        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t SectionIndex;
            std::uint32_t TotalNumberSections;
            std::uint32_t TotalMaxNumberEntries;
            std::uint8_t PadTo1024Bytes[1024 - FIELD_OFFSET(SharedLCSectionWithoutPadding, Padding)];
            SharedLCEntry Entries[_EntriesPerSection];
        } SharedLCSection;
        static_assert( (sizeof(SharedLCSection) == (64 * 1024)), "SharedLCSection must be 64K in size" );

    private:
        bool IsValidSection(
            SharedLCSection* Section,
            std::uint32_t EntryIndex
        )
        {
            std::uint32_t sectionIndex = EntryIndex / _EntriesPerSection;

            //
            // There are 2 cases where a section can be considered
            // valid. The first is when, right after initialization,
            // that the fields are all 0. The second is after the first
            // time the section has been written that the fields are
            // set correctly.
            //
            return(( (Section->SectionIndex == 0) &&
                     (Section->TotalNumberSections == 0) &&
                     (Section->TotalMaxNumberEntries == 0) )  ||
                   ( (Section->SectionIndex == sectionIndex) &&
                     (Section->TotalNumberSections == _NumberOfBlocks) &&
                     (Section->TotalMaxNumberEntries == _MaxNumberEntries) ));
        }

        void SetSectionHeader(
            SharedLCSection* Section,
            std::uint32_t EntryIndex
        )
        {
            std::uint32_t sectionIndex = EntryIndex / _EntriesPerSection;
                                
            Section->SectionIndex = sectionIndex;
            Section->TotalNumberSections = _NumberOfBlocks;
            Section->TotalMaxNumberEntries = _MaxNumberEntries;
        }

    public:
        //
        // This method will initialize a new SharedLCMB metadata block by
        // allocating space for it from the underlying physical
        // container. It should only be called when the log container
        // is initially created. If the metadata block has already been
        // initialized then this will return an error
        //
        void StartInitializeMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will cleanup any resources allocated when the
        // SharedLCMB metadata block was initialized. It should only be
        // called when the container associated with it is deleted.
        //
        void StartCleanupMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will open access to a previously initialized
        // SharedLCMB metadata block. The metadata block will remain open until
        // the metadata block is closed using StartCloseMetadataBlock.
        //

        //
        // As part of the open process, all sections are processed to
        // ensure validity and then a callback is made for each entry
        // in the table so the caller can do any processing on each
        // stream found.
        //

        class LCEntryEnumAsync;
        
        typedef KDelegate<ktl::StatusCode(
                LCEntryEnumAsync& Context
            )> LCEntryEnumCallback;
        
        class LCEntryEnumAsync : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(LCEntryEnumAsync);

            friend SharedLCMBInfoAccess;

            public:
                SharedLCEntry& GetEntry()
                {
                    return(_Entry);
                }

                void CompleteIt(ktl::StatusCode Status)
                {
                    Complete(Status);
                }
            
            private:
                void StartCallback(
                    SharedLCEntry& Entry,
                    LCEntryEnumCallback EnumCallback,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void OnStart();

            private:

                //
                // Parameters to API
                //
                SharedLCEntry _Entry;
                LCEntryEnumCallback _EnumCallback;
        };
        
        void StartOpenMetadataBlock(
            LCEntryEnumCallback EnumCallback,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will close access to a previously opened
        // SharedLCMB metadata block. 
        //
        void StartCloseMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

    private:        
        ktl::StatusCode AllocateAvailableEntry(
            std::uint32_t& Index
            );
        
        void FreeAvailableEntry(
            std::uint32_t Index
        );

        std::uint32_t EntryIndexToFileOffset(
            std::uint32_t Index
        )
        {
            return( (Index/_EntriesPerSection) * sizeof(SharedLCSection) );
        }

        std::uint32_t EntryIndexToSectionIndex(
            std::uint32_t Index
        )
        {
            return( (Index % _EntriesPerSection) );
        }
                
        void
        OnStart(
            )  override ;

        void
        OnReuse(
            ) override ;

    private:
        enum { Unassigned,
               InitializeInitial = 0x100, InitializeCreateFile, 
                                          
               CleanupInitial =    0x200, CleanupDeleteFile,
               
               OpenInitial =       0x300, OpenCloseOnError,          OpenOpenFile,       OpenProcessSectionData,  
                                          
               CloseInitial =      0x400, CloseFileClosed,
               
               Completed, CompletedWithError } _OperationState;


        void DoComplete(
            ktl::StatusCode Status
            );
                
        void InitializeMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void CleanupMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void OpenMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void CloseMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void DispatchToFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );
        
        void SharedLCMBInfoAccessCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        

    private:
        class LCSectionAsync : public KAsyncContextBase
        {
            K_FORCE_SHARED(LCSectionAsync);

            public:
                LCSectionAsync(
                    SharedLCMBInfoAccess& LCMBInfo
                );
                
                void
                StartProcessLCSection(
                    std::uint32_t BlockIndex,
                    LCEntryEnumCallback EnumCallback,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                    );
                
            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;
                
                void
                OnCompleted(
                    ) override ;
                
            private:
                enum { Initial, ReadLCSection, ProcessLCSection } _State;
                
                void FSMContinue(
                    ktl::StatusCode Status
                    );
                
                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );


                //
                // General members
                //
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                LCEntryEnumAsync::SPtr _EnumAsync;
                MBInfoAccess::AsyncReadSectionContext::SPtr _ReadAsync;
                
                //
                // Parameters to api
                //
                std::uint32_t _BlockIndex;
                LCEntryEnumCallback _EnumCallback;
                
                //
                // Members needed for functionality (reused)
                //
                std::uint32_t _Index;
                std::uint32_t _EntryIndex;
                KIoBuffer::SPtr _SectionData;
        };
        
        ktl::StatusCode
        CreateLCSectionAsync(
            LCSectionAsync::SPtr& Context
            );
        

    public:
        inline std::uint32_t GetBlockSize()
        {
            return(_BlockSize);
        }
        
        inline void MarkAvailableEntry(
            std::uint32_t EntryIndex,
            bool Available
        )
        {
            // CONSIDER: Is this thread safe ?
             _AvailableEntries[EntryIndex] = Available;
        }
                
                
    private:
        //
        // General members
        //
        MBInfoAccess::SPtr _MBInfo;

        std::uint32_t _MaxNumberStreams;
        std::uint32_t _BlockSize;
        std::uint32_t _NumberOfBlocks;
        std::uint32_t _MaxNumberEntries;

        std::mutex _Lock;
        KArray<bool> _AvailableEntries;

        //
        // Parameters to api
        //
        LCEntryEnumCallback _EnumCallback;

        //
        // Members needed for functionality
        //
        ktl::StatusCode _FinalStatus;
        std::uint32_t _CompletionCounter;
        std::uint32_t _NextBlockIndexToRead;

        static const std::uint32_t _ParallelCount = 16;
        LCSectionAsync::SPtr _SectionAsync[_ParallelCount];
        
        
    public:     
        //
        // This async is used to add a new stream entry
        //
        class AsyncAddEntryContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncAddEntryContext);

            friend SharedLCMBInfoAccess;
            
            public:             
                void StartAddEntry(
                    KtlLogStreamId StreamId,
                    std::uint32_t MaxLLMetadataSize,
                    std::uint32_t MaxRecordSize,
                    std::int64_t StreamSize,
                    DispositionFlags Flags,
                    KStringView const * DedicatedContainerPath,
                    KStringView const * Alias,
                    std::uint32_t* EntryIndex,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

            private:
                enum { NotAssigned, InitialError, Initial, AcquireExclusiveLock, FindFreeEntry, WriteSection, 
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    ktl::StatusCode Status
                    );

                void AddEntryFSM(
                    ktl::StatusCode Status
                    );
            
                void AddEntryCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                SharedLCMBInfoAccess::SPtr _SLCMB;         
                MBInfoAccess::AsyncAcquireExclusiveContext::SPtr _MBInfoLock;
                MBInfoAccess::AsyncWriteSectionContext::SPtr _WriteContext;             
                MBInfoAccess::AsyncReadSectionContext::SPtr _ReadContext;               
                
                //
                // Parameters to api
                //
                std::uint32_t _MaxLLMetadataSize;
                std::uint32_t _MaxRecordSize;
                std::int64_t _StreamSize;
                DispositionFlags _Flags;
                KtlLogStreamId _StreamId;
                KString::CSPtr _DedicatedContainerPath;
                KString::CSPtr _Alias;
                std::uint32_t* _EntryIndexPtr;
                                
                //
                // Members needed for functionality
                //
                ktl::StatusCode _FinalStatus;
                std::uint32_t _EntryIndex;
                KIoBuffer::SPtr _EntrySection;
        };
        
        friend AsyncAddEntryContext;
        
        ktl::StatusCode CreateAsyncAddEntryContext(AsyncAddEntryContext::SPtr& Context);

                
        //
        // This async is used to update or remove a new stream entry
        //
        class AsyncUpdateEntryContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncUpdateEntryContext);

            friend SharedLCMBInfoAccess;
            
            public:             
                void StartUpdateEntry(
                    KtlLogStreamId StreamId,
                    KStringView const * DedicatedContainerPath,
                    KStringView const * Alias,
                    DispositionFlags Flags,
                    bool RemoveEntry,
                    std::uint32_t EntryIndex,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

            private:
                enum { NotAssigned, InitialError, Initial, AcquireExclusiveLock, FindEntry, WriteSection, 
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    ktl::StatusCode Status
                    );

                void UpdateEntryFSM(
                    ktl::StatusCode Status
                    );
            
                void UpdateEntryCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                SharedLCMBInfoAccess::SPtr _SLCMB;         
                MBInfoAccess::AsyncAcquireExclusiveContext::SPtr _MBInfoLock;
                MBInfoAccess::AsyncWriteSectionContext::SPtr _WriteContext;             
                MBInfoAccess::AsyncReadSectionContext::SPtr _ReadContext;               
                
                //
                // Parameters to api
                //
                KtlLogStreamId _StreamId;
                KString::CSPtr _DedicatedContainerPath;
                KString::CSPtr _Alias;
                DispositionFlags _Flags;
                bool _RemoveEntry;
                std::uint32_t _EntryIndex;
                                
                //
                // Members needed for functionality
                //
                ktl::StatusCode _FinalStatus;
                KIoBuffer::SPtr _EntrySection;
        };
        
        friend AsyncUpdateEntryContext;
        
        ktl::StatusCode CreateAsyncUpdateEntryContext(AsyncUpdateEntryContext::SPtr& Context);
};

//
// This class accesses the metadata block information that is associated
// with a dedicated log container.
//
class DedicatedLCMBInfoAccess : public KAsyncContextBase
{
    K_FORCE_SHARED(DedicatedLCMBInfoAccess);

    public:
        //
        // This creates an object that can be used to interact with the
        // dedicated log container metadata block information.
        //
        static ktl::StatusCode Create(
            DedicatedLCMBInfoAccess::SPtr& Context,
            KGuid DiskId,
            std::optional<std::wstring_view> Path,
            KtlLogContainerId ContainerId,
            std::uint32_t MaxMetadataSize,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );

        void CompleteRequest(ktl::StatusCode Status)
        {
            Complete(Status);
        }

    private:
        //
        // The metadata block has only a single section which is written in
        // its entirety. The fixed header is 4K and the data following
        // is the metadata written by the application
        //
        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t MaxMetadataSize;
            std::uint32_t SecurityDescriptorSize;
            std::uint32_t ActualMetadataSize;
            std::uint8_t SecurityDescriptor[1];
        } DedicatedLCHeaderNoPadding;

    public:
        static const int _MaxSecurityDescriptorSize = 0x1000 - FIELD_OFFSET(DedicatedLCHeaderNoPadding, SecurityDescriptor);

    private:
        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t MaxMetadataSize;
            std::uint32_t SecurityDescriptorSize;
            std::uint32_t ActualMetadataSize;
            std::uint8_t SecurityDescriptor[_MaxSecurityDescriptorSize];
        } DedicatedLCHeader;
        static_assert( (sizeof(DedicatedLCHeader) == 0x1000), "DedicatedLCHeader must be 4K in size" );     

        bool IsValidHeader(
            DedicatedLCHeader* Header
        )
        {
            return( (Header->MaxMetadataSize == _MaxMetadataSize) &&
                    (Header->SecurityDescriptorSize <= _MaxSecurityDescriptorSize) &&
                    ((Header->ActualMetadataSize <= _MaxMetadataSize) ||
                     (Header->ActualMetadataSize == (std::uint32_t)-1)));
        }
        
    public:
        //
        // This method will initialize a new DedicatedLCMB metadata block by
        // allocating space for it from the underlying physical
        // container. It should only be called when the dedicated log container
        // is initially created. If the metadata block has already been
        // initialized then this will return an error
        //
        void StartInitializeMetadataBlock(
            KBuffer::SPtr& SecurityDescriptor,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will cleanup any resources allocated when the
        // DedicatedLCMB metadata block was initialized. It should only be
        // called when the container associated with it is deleted.
        //
        void StartCleanupMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will open access to a previously initialized
        // DedicatedLCMB metadata block. The metadata block will remain open until
        // the metadata block is closed using StartCloseMetadataBlock.
        //        
        void StartOpenMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will close access to a previously opened
        // DedicatedLCMB metadata block. 
        //
        void StartCloseMetadataBlock(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr
        );

    protected:
        void
        OnStart(
            )  override ;

        void
        OnReuse(
            ) override ;

    private:
        enum { Unassigned,
               InitializeInitial = 0x100, InitializeCreateFile,
                                          
               CleanupInitial =    0x200, CleanupDeleteFile,

               OpenInitial =       0x300, OpenCloseOnError,            OpenOpenFile,                OpenReadHeader,
                                          
               CloseInitial =      0x400, CloseFileClosed,
               
               Completed, CompletedWithError } _OperationState;

        void DoComplete(
            ktl::StatusCode Status
            );
                
        void InitializeMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void CleanupMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void OpenMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void CloseMetadataFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );

        void DispatchToFSM(
            ktl::StatusCode Status,
            KAsyncContextBase* Async
            );
        
        void DedicatedLCMBInfoAccessCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
    private:
        //
        // General members
        //
        MBInfoAccess::SPtr _MBInfo;
        std::uint32_t _MaxMetadataSize;
        std::uint32_t _BlockSize;
        std::uint32_t _NumberOfBlocks;
        KIoBuffer::SPtr _HeaderIoBuffer;
        DedicatedLCHeader* _Header;

        //
        // Parameters to api
        //
        KBuffer::SPtr _SecurityDescriptor;

        //
        // Members needed for functionality
        //
        KArray<KIoBuffer::SPtr> _InitialData;
        ktl::StatusCode _FinalStatus;
        
    public:     
        //
        // This async is used to write logical log metadata
        //
        class AsyncWriteMetadataContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncWriteMetadataContext);

            friend DedicatedLCMBInfoAccess;
            
            public:             
                void StartWriteMetadata(
                    KIoBuffer::SPtr& LLMetadata,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

            private:
                enum { NotAssigned, Initial, AcquireExclusiveLock, WriteMetadata, 
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    ktl::StatusCode Status
                    );

                void WriteMetadataFSM(
                    ktl::StatusCode Status
                    );
            
                void WriteMetadataCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                DedicatedLCMBInfoAccess::SPtr _DLCMB;         
                MBInfoAccess::AsyncAcquireExclusiveContext::SPtr _MBInfoLock;
                MBInfoAccess::AsyncWriteSectionContext::SPtr _WriteContext;             
                
                //
                // Parameters to api
                //
                KIoBuffer::SPtr _LLMetadata;
                                
                //
                // Members needed for functionality
                //
                
        };
        
        friend AsyncWriteMetadataContext;
        
        ktl::StatusCode CreateAsyncWriteMetadataContext(AsyncWriteMetadataContext::SPtr& Context);

                
        //
        // This async is used to read logical log metadata
        //
        class AsyncReadMetadataContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncReadMetadataContext);

            friend DedicatedLCMBInfoAccess;
            
            public:             
                void StartReadMetadata(
                    KIoBuffer::SPtr& LLMetadata,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

            private:
                enum { NotAssigned, Initial, AcquireExclusiveLock, ReadMetadata, ExtractLLMetadata,
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    ktl::StatusCode Status
                    );

                void ReadMetadataFSM(
                    ktl::StatusCode Status
                    );
            
                void ReadMetadataCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                DedicatedLCMBInfoAccess::SPtr _DLCMB;         
                MBInfoAccess::AsyncAcquireExclusiveContext::SPtr _MBInfoLock;
                MBInfoAccess::AsyncReadSectionContext::SPtr _ReadContext;               
                
                //
                // Parameters to api
                //
                KIoBuffer::SPtr* _LLMetadata;
                                
                //
                // Members needed for functionality
                //
                KIoBuffer::SPtr _IoBuffer;
        };
        
        friend AsyncReadMetadataContext;
        
        ktl::StatusCode CreateAsyncReadMetadataContext(AsyncReadMetadataContext::SPtr& Context);
};
