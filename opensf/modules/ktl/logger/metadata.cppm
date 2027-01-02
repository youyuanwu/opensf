// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;
#include <cstddef>

export module opensf.ktl.logger.metadata;
import std;
export import opensf.ktl.logger;
import opensf.ktl.blockfile;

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

export class MBInfoAccess : public KAsyncContextBase
{
    private:
        friend void ::_delete<MBInfoAccess>(MBInfoAccess*);
        MBInfoAccess();
        ~MBInfoAccess() override;

    public:
        using SPtr = KSharedPtr<MBInfoAccess>;
        using CSPtr = KSharedPtr<MBInfoAccess const>;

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
            /* [out] */ MBInfoAccess::SPtr& Context,
            /* [in] */ KGuid DiskId,
            /* [in][optional] */ std::optional<std::wstring_view> Path,
            /* [in] */ KtlLogContainerId ContainerId,
            /* [in] */ std::uint32_t NumberOfBlocks,
            /* [in] */ std::uint32_t BlockSize,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        //
        // This method will initialize a new metadata block by
        // allocating space for it from the underlying physical
        // container. It should only be called when the log container
        // is initially created. If the metadata block has already been
        // initialized then this will return an error.
        //
        void StartInitializeMetadataBlock(
            /* [in][optional] */ KArray<KIoBuffer::SPtr>* const InitializationData,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will cleanup any resources allocated when the
        // metadata block was initialized.
        //
        void StartCleanupMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will open access to a previously initialized
        // metadata block. The metadata block will remain open until
        // the metadata block is closed using StartCloseMetadataBlock
        //
        void StartOpenMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will close access to a previously opened
        // metadata block.
        //
        void StartCloseMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
            static constexpr std::uint64_t Sig = 0xabacadaeeadacaba;
            static constexpr std::uint32_t CurrentVersion = 1;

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
            /* [in] */ KIoBuffer::SPtr& SectionData,
            /* [in] */ CopyTypeEnum CopyType,
            /* [in] */ std::uint64_t FileOffset,
            /* [out] */ MBInfoHeader*& Header
        );

        //
        // This method initializes the header and sets the checksum
        // within it
        //
        ktl::StatusCode ChecksumSection(
            /* [in] */ KIoBuffer::SPtr& SectionData,
            /* [in] */ CopyTypeEnum CopyType,
            /* [in] */ std::uint64_t GenerationNumber,
            /* [in] */ std::uint64_t FileOffset
        );

        //
        // This method determines if the file offset is valid for use
        //
        bool IsValidFileOffset(
            /* [in] */ std::uint64_t FileOffset
        )
        {
            return FileOffset < _TotalBlockSize && FileOffset % _BlockSize == 0;
        }

        //
        // This method will compute the actual file offset based on the
        // copy to be used
        //
        std::uint64_t ActualFileOffset(
            /* [in] */ CopyTypeEnum CopyType,
            /* [in] */ std::uint64_t FileOffset
        )
        {
            ktl::Invariant((CopyType == CopyA) || (CopyType == CopyB), "(CopyType == CopyA) || (CopyType == CopyB)");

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
            ) override;

        void
        OnReuse(
            ) override;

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
            /* [in] */ ktl::StatusCode Status
            );

        void InitializeMetadataFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void CleanupMetadataFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void OpenMetadataFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void CloseMetadataFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void DispatchToFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void MBInfoAccessCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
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
                         } _ObjectState = Closed;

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
            private:
                friend class MBInfoAccess;
                friend void ::_delete<AsyncReadSectionContext>(AsyncReadSectionContext*);
                AsyncReadSectionContext();
                ~AsyncReadSectionContext() override;

            public:
                using SPtr = KSharedPtr<AsyncReadSectionContext>;
                using CSPtr = KSharedPtr<AsyncReadSectionContext const>;

                void StartReadSection(
                    /* [in] */ std::uint64_t FileOffset,
                    /* [in] */ std::uint32_t SectionSize,
                    /* [in] */ bool CacheResults,
                    /* [out] */ KIoBuffer::SPtr* SectionData,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void
                OnStart(
                    ) override;

                void
                OnReuse(
                    ) override;

            private:
                enum { NotAssigned, Initial, DetermineBlockToRead, GetBlockA, GetBlockB, GetLatestBlock, ReadBlockFromDisk,
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void ReadSectionFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void ReadSectionCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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

        ktl::StatusCode CreateAsyncReadSectionContext(/* [out] */ AsyncReadSectionContext::SPtr& Context);

        //
        // This async is used to write a section from the metadata
        // block.
        //
        class AsyncWriteSectionContext : public KAsyncContextBase
        {
            private:
                friend class MBInfoAccess;
                friend void ::_delete<AsyncWriteSectionContext>(AsyncWriteSectionContext*);
                AsyncWriteSectionContext();
                ~AsyncWriteSectionContext() override;

            public:
                using SPtr = KSharedPtr<AsyncWriteSectionContext>;
                using CSPtr = KSharedPtr<AsyncWriteSectionContext const>;

                void StartWriteSection(
                    /* [in] */ std::uint64_t FileOffset,
                    /* [in] */ KIoBuffer::SPtr& SectionData,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                );
            protected:
                void
                OnStart(
                    ) override;

                void
                OnReuse(
                    ) override;

            private:
                enum { NotAssigned, Initial, DetermineBlockToWrite, WriteBlock,
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void WriteSectionFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void WriteSectionCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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

        ktl::StatusCode CreateAsyncWriteSectionContext(/* [out] */ AsyncWriteSectionContext::SPtr& Context);

        //
        // This async is used to acquire an exclusive lock on the
        // metadata info blocks
        //
        class AsyncAcquireExclusiveContext : public KAsyncContextBase
        {
            private:
                friend class MBInfoAccess;
                friend void ::_delete<AsyncAcquireExclusiveContext>(AsyncAcquireExclusiveContext*);
                AsyncAcquireExclusiveContext();
                ~AsyncAcquireExclusiveContext() override;

            public:
                using SPtr = KSharedPtr<AsyncAcquireExclusiveContext>;
                using CSPtr = KSharedPtr<AsyncAcquireExclusiveContext const>;

                void StartAcquireExclusive(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                );

                ktl::StatusCode ReleaseExclusive(
                );

            protected:
                void OnStart() override;
                void OnCancel() override;
                void OnReuse() override;

            private:
                void AcquireExclusiveCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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
                bool _OwningExclusive = false;
                KAsyncEvent::WaitContext::SPtr _ExclWaitContext;
        };

        friend AsyncAcquireExclusiveContext;

        ktl::StatusCode CreateAsyncAcquireExclusiveContext(/* [out] */ AsyncAcquireExclusiveContext::SPtr& Context);

};

//
// This class accesses the metadata block information that is associated
// with a shared log container.
//
export class SharedLCMBInfoAccess : public KAsyncContextBase
{
    private:
        friend void ::_delete<SharedLCMBInfoAccess>(SharedLCMBInfoAccess*);
        SharedLCMBInfoAccess();
        ~SharedLCMBInfoAccess() override;

    public:
        using SPtr = KSharedPtr<SharedLCMBInfoAccess>;
        using CSPtr = KSharedPtr<SharedLCMBInfoAccess const>;

        //
        // This creates an object that can be used to interact with the
        // shared log container metadata block information.
        //
        static ktl::StatusCode Create(
            /* [out] */ SharedLCMBInfoAccess::SPtr& Context,
            /* [in] */ KGuid DiskId,
            /* [in][optional] */ std::optional<std::wstring_view> Path,
            /* [in] */ KtlLogContainerId ContainerId,
            /* [in] */ std::uint32_t MaxNumberStreams,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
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
        static constexpr std::uint32_t _EntriesPerSection = 63;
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
            std::byte Padding[1];
        } SharedLCEntryWithoutPadding;

        //
        // Ensure that max pathname fits within an entry
        //
        static constexpr std::uint32_t _SpaceAvailableForPathname = 1024 - offsetof(SharedLCEntryWithoutPadding, PathToDedicatedContainer);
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
            std::byte PaddingTo1024Bytes[1024 - offsetof(SharedLCEntryWithoutPadding, Padding)];
        } SharedLCEntry;

        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t SectionIndex;
            std::uint32_t TotalNumberSections;
            std::uint32_t TotalMaxNumberEntries;
            std::byte Padding[1];
        } SharedLCSectionWithoutPadding;

        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t SectionIndex;
            std::uint32_t TotalNumberSections;
            std::uint32_t TotalMaxNumberEntries;
            std::byte PadTo1024Bytes[1024 - offsetof(SharedLCSectionWithoutPadding, Padding)];
            SharedLCEntry Entries[_EntriesPerSection];
        } SharedLCSection;
        static_assert(sizeof(SharedLCEntry) == 1024 && offsetof(SharedLCSection, Entries) == 1024);
        static_assert(sizeof(SharedLCSection) == 64 * 1024);

    private:
        bool IsValidSection(
            /* [in] */ SharedLCSection* Section,
            /* [in] */ std::uint32_t EntryIndex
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
            /* [in] */ SharedLCSection* Section,
            /* [in] */ std::uint32_t EntryIndex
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
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will cleanup any resources allocated when the
        // SharedLCMB metadata block was initialized. It should only be
        // called when the container associated with it is deleted.
        //
        void StartCleanupMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
            protected:
                friend class SharedLCMBInfoAccess;
                friend void ::_delete<LCEntryEnumAsync>(LCEntryEnumAsync*);
                LCEntryEnumAsync();
                ~LCEntryEnumAsync() override;

            public:
                using SPtr = KSharedPtr<LCEntryEnumAsync>;
                using CSPtr = KSharedPtr<LCEntryEnumAsync const>;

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
                    /* [in] */ SharedLCEntry& Entry,
                    /* [in] */ LCEntryEnumCallback EnumCallback,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                );

            protected:
                void OnStart() override;

            private:

                //
                // Parameters to API
                //
                SharedLCEntry _Entry;
                LCEntryEnumCallback _EnumCallback;
        };

        void StartOpenMetadataBlock(
            /* [in][optional] */ LCEntryEnumCallback EnumCallback,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will close access to a previously opened
        // SharedLCMB metadata block.
        //
        void StartCloseMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

    private:
        ktl::StatusCode AllocateAvailableEntry(
            /* [out] */ std::uint32_t& Index
            );

        void FreeAvailableEntry(
            /* [in] */ std::uint32_t Index
        );

        std::uint32_t EntryIndexToFileOffset(
            /* [in] */ std::uint32_t Index
        )
        {
            return( (Index/_EntriesPerSection) * sizeof(SharedLCSection) );
        }

        std::uint32_t EntryIndexToSectionIndex(
            /* [in] */ std::uint32_t Index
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
            /* [in] */ ktl::StatusCode Status
            );

        void InitializeMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void CleanupMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void OpenMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void CloseMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void DispatchToFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void SharedLCMBInfoAccessCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

    private:
        class LCSectionAsync : public KAsyncContextBase
        {
            private:
                friend void ::_delete<LCSectionAsync>(LCSectionAsync*);
                ~LCSectionAsync() override;

            public:
                using SPtr = KSharedPtr<LCSectionAsync>;
                using CSPtr = KSharedPtr<LCSectionAsync const>;

                LCSectionAsync(
                    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
                );

                void
                StartProcessLCSection(
                    /* [in] */ std::uint32_t BlockIndex,
                    /* [in][optional] */ LCEntryEnumCallback EnumCallback,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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
            /* [out] */ LCSectionAsync::SPtr& Context
            );

    public:
        inline std::uint32_t GetBlockSize()
        {
            return(_BlockSize);
        }

        inline void MarkAvailableEntry(
            /* [in] */ std::uint32_t EntryIndex,
            /* [in] */ bool Available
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

        static constexpr std::uint32_t _ParallelCount = 16;
        LCSectionAsync::SPtr _SectionAsync[_ParallelCount];

    public:
        //
        // This async is used to add a new stream entry
        //
        class AsyncAddEntryContext : public KAsyncContextBase
        {
            private:
                friend class SharedLCMBInfoAccess;
                friend void ::_delete<AsyncAddEntryContext>(AsyncAddEntryContext*);
                AsyncAddEntryContext();
                ~AsyncAddEntryContext() override;

            public:
                using SPtr = KSharedPtr<AsyncAddEntryContext>;
                using CSPtr = KSharedPtr<AsyncAddEntryContext const>;

                void StartAddEntry(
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
                    /* [in] */ ktl::StatusCode Status
                    );

                void AddEntryFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void AddEntryCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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

        ktl::StatusCode CreateAsyncAddEntryContext(/* [out] */ AsyncAddEntryContext::SPtr& Context);

        //
        // This async is used to update or remove a new stream entry
        //
        class AsyncUpdateEntryContext : public KAsyncContextBase
        {
            private:
                friend class SharedLCMBInfoAccess;
                friend void ::_delete<AsyncUpdateEntryContext>(AsyncUpdateEntryContext*);
                AsyncUpdateEntryContext();
                ~AsyncUpdateEntryContext() override;

            public:
                using SPtr = KSharedPtr<AsyncUpdateEntryContext>;
                using CSPtr = KSharedPtr<AsyncUpdateEntryContext const>;

                void StartUpdateEntry(
                    /* [in] */ KtlLogStreamId StreamId,
                    /* [in] */ KStringView const * DedicatedContainerPath,
                    /* [in] */ KStringView const * Alias,
                    /* [in] */ DispositionFlags Flags,
                    /* [in] */ bool RemoveEntry,
                    /* [in] */ std::uint32_t EntryIndex,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                    /* [in] */ ktl::StatusCode Status
                    );

                void UpdateEntryFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void UpdateEntryCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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

        ktl::StatusCode CreateAsyncUpdateEntryContext(/* [out] */ AsyncUpdateEntryContext::SPtr& Context);
};

//
// This class accesses the metadata block information that is associated
// with a dedicated log container.
//
export class DedicatedLCMBInfoAccess : public KAsyncContextBase
{
    private:
        friend void ::_delete<DedicatedLCMBInfoAccess>(DedicatedLCMBInfoAccess*);
        DedicatedLCMBInfoAccess();
        ~DedicatedLCMBInfoAccess() override;

    public:
        using SPtr = KSharedPtr<DedicatedLCMBInfoAccess>;
        using CSPtr = KSharedPtr<DedicatedLCMBInfoAccess const>;

        //
        // This creates an object that can be used to interact with the
        // dedicated log container metadata block information.
        //
        static ktl::StatusCode Create(
            /* [out] */ DedicatedLCMBInfoAccess::SPtr& Context,
            /* [in] */ KGuid DiskId,
            /* [in][optional] */ std::optional<std::wstring_view> Path,
            /* [in] */ KtlLogContainerId ContainerId,
            /* [in] */ std::uint32_t MaxMetadataSize,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        void CompleteRequest(/* [in] */ ktl::StatusCode Status)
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
            std::byte SecurityDescriptor[1];
        } DedicatedLCHeaderNoPadding;

    public:
        static constexpr int _MaxSecurityDescriptorSize = 0x1000 - offsetof(DedicatedLCHeaderNoPadding, SecurityDescriptor);

    private:
        typedef struct
        {
            MBInfoAccess::MBInfoHeader Header;
            std::uint32_t MaxMetadataSize;
            std::uint32_t SecurityDescriptorSize;
            std::uint32_t ActualMetadataSize;
            std::byte SecurityDescriptor[_MaxSecurityDescriptorSize];
        } DedicatedLCHeader;
        static_assert( (sizeof(DedicatedLCHeader) == 0x1000), "DedicatedLCHeader must be 4K in size" );

        bool IsValidHeader(
            /* [in] */ DedicatedLCHeader* Header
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
            /* [in] */ KBuffer::SPtr& SecurityDescriptor,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will cleanup any resources allocated when the
        // DedicatedLCMB metadata block was initialized. It should only be
        // called when the container associated with it is deleted.
        //
        void StartCleanupMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will open access to a previously initialized
        // DedicatedLCMB metadata block. The metadata block will remain open until
        // the metadata block is closed using StartCloseMetadataBlock.
        //
        void StartOpenMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        );

        //
        // This method will close access to a previously opened
        // DedicatedLCMB metadata block.
        //
        void StartCloseMetadataBlock(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
            /* [in] */ ktl::StatusCode Status
            );

        void InitializeMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void CleanupMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void OpenMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void CloseMetadataFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void DispatchToFSM(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ KAsyncContextBase* Async
            );

        void DedicatedLCMBInfoAccessCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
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
            private:
                friend class DedicatedLCMBInfoAccess;
                friend void ::_delete<AsyncWriteMetadataContext>(AsyncWriteMetadataContext*);
                AsyncWriteMetadataContext();
                ~AsyncWriteMetadataContext() override;

            public:
                using SPtr = KSharedPtr<AsyncWriteMetadataContext>;
                using CSPtr = KSharedPtr<AsyncWriteMetadataContext const>;

                void StartWriteMetadata(
                    /* [in] */ KIoBuffer::SPtr& LLMetadata,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                    /* [in] */ ktl::StatusCode Status
                    );

                void WriteMetadataFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void WriteMetadataCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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

        ktl::StatusCode CreateAsyncWriteMetadataContext(/* [out] */ AsyncWriteMetadataContext::SPtr& Context);

        //
        // This async is used to read logical log metadata
        //
        class AsyncReadMetadataContext : public KAsyncContextBase
        {
            private:
                friend class DedicatedLCMBInfoAccess;
                friend void ::_delete<AsyncReadMetadataContext>(AsyncReadMetadataContext*);
                AsyncReadMetadataContext();
                ~AsyncReadMetadataContext() override;

            public:
                using SPtr = KSharedPtr<AsyncReadMetadataContext>;
                using CSPtr = KSharedPtr<AsyncReadMetadataContext const>;

                void StartReadMetadata(
                    /* [out] */ KIoBuffer::SPtr& LLMetadata,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                    /* [in] */ ktl::StatusCode Status
                    );

                void ReadMetadataFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void ReadMetadataCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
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

        ktl::StatusCode CreateAsyncReadMetadataContext(/* [out] */ AsyncReadMetadataContext::SPtr& Context);
};
