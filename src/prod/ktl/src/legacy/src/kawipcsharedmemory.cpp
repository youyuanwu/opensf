/*++

Module Name:

    KAWIpc.cpp

Abstract:

    This file contains the implementation for the KAWIpc mechanism.
    This is a cross process IPC mechanism.

Author:

    Alan Warwick 05/2/2017

Environment:

    User mode

Notes:

Revision History:

--*/

#include <opensf/detail/guid_text.h>
#include <ktl.h>
#include <ktrace.h>
#include <kawipc.h>


#include <sys/mman.h>
#include <sys/stat.h>        /* For mode constants */
#include <fcntl.h>           /* For O_* constants */
#include <unistd.h>
#include <sys/types.h>
#include <dirent.h>

import std;

namespace
{
    auto section_name(const opensf::guid& id)
    {
        constexpr std::string_view prefix = KAWIpcSharedMemory::_SharedMemoryNamePrefixAnsi;
        auto guid = opensf::guid_text::format<opensf::guid_text::layout::braced>(id);
        std::array<char, prefix.size() + guid.size() + 2> name{'/'};
        auto out = std::copy(prefix.begin(), prefix.end(), name.begin() + 1);
        std::copy(guid.begin(), guid.end(), out);
        return name;
    }
}

KAWIpcSharedMemory::KAWIpcSharedMemory()
{
    // Not used
    KInvariant(false);
}

KAWIpcSharedMemory::~KAWIpcSharedMemory()
{
    if (_BaseAddress != nullptr)
    {
        munmap(_BaseAddress, _Size);
        _BaseAddress = nullptr;
    }
    
    if (_SectionFd != -1)
    {
        close(_SectionFd);
    }
    
    if (_OwnSection)
    {
        shm_unlink(section_name(_Id.Get()).data());
    }
}

KAWIpcSharedMemory::KAWIpcSharedMemory(
    /* [in] */ std::uint32_t Size
    )
{
    ktl::StatusCode status;
    KGuid guid;

    _OwnSection = false;
    _BaseAddress = nullptr;
    _SectionFd = -1;
    
    guid.CreateNew();
    _Id = guid; 
    auto name = section_name(guid);
    _Size = Size;
    int err;
    _SectionFd = shm_open(name.data(), O_RDWR | O_CREAT | O_EXCL | O_TRUNC, S_IRWXU);
    if (_SectionFd == -1)
    {
        status = LinuxError::LinuxErrorToNTStatus(errno);
        SetConstructorStatus(status);
        return;
    }
    _OwnSection = true;
    
    err = ftruncate(_SectionFd, Size);
    if (err == -1)
    {
        status = LinuxError::LinuxErrorToNTStatus(errno);
        SetConstructorStatus(status);
        return;
    }

    _ClientBaseOffset = 0;

    _BaseAddress = mmap(nullptr, Size, PROT_READ | PROT_WRITE, MAP_SHARED, _SectionFd, 0);
    if (_BaseAddress == MAP_FAILED)
    {
        status = LinuxError::LinuxErrorToNTStatus(errno);
        SetConstructorStatus(status);
        return;
    }
}


KAWIpcSharedMemory::KAWIpcSharedMemory(
    /* [in] */ SHAREDMEMORYID SharedMemoryId,
    /* [in] */ std::uint32_t StartingOffset,
    /* [in] */ std::uint32_t Size,
    /* [in] */ std::uint32_t ClientBaseOffset
    )
{
    ktl::StatusCode status;

    _OwnSection = false;
    
    auto name = section_name(SharedMemoryId.Get());
    _Size = Size;
    _ClientBaseOffset = ClientBaseOffset;

    _SectionFd = shm_open(name.data(), O_RDWR, 0);
    if (_SectionFd == -1)
    {
        status = LinuxError::LinuxErrorToNTStatus(errno);
        SetConstructorStatus(status);
        return;
    }

    _BaseAddress = mmap(nullptr, Size, PROT_READ | PROT_WRITE, MAP_SHARED, _SectionFd, StartingOffset);
    if (_BaseAddress == MAP_FAILED)
    {
        status = LinuxError::LinuxErrorToNTStatus(errno);
        SetConstructorStatus(status);
        return;
    }
    
}

ktl::StatusCode KAWIpcSharedMemory::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t Size,
    /* [out] */ KAWIpcSharedMemory::SPtr& Context
)
{
    KAWIpcSharedMemory::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcSharedMemory(Size);
    if (! context)
    {
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, nullptr, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(ktl::status::success);
}

ktl::StatusCode KAWIpcSharedMemory::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ SHAREDMEMORYID SharedMemoryId,
    /* [in] */ std::uint32_t StartingOffset,
    /* [in] */ std::uint32_t Size,
    /* [in] */ std::uint32_t ClientBaseOffset,
    /* [out] */ KAWIpcSharedMemory::SPtr& Context
)
{
    ktl::StatusCode status;
    KAWIpcSharedMemory::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcSharedMemory(SharedMemoryId, StartingOffset, Size, ClientBaseOffset);
    if (! context)
    {
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, nullptr, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);
    return(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcSharedMemory::CleanupFromPreviousCrashes(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;
    ktl::AwaitableCompletionSource<ktl::StatusCode>::SPtr acs;
    using MyWorkItemType = KThreadPool::ParameterizedWorkItem<ktl::AwaitableCompletionSource<ktl::StatusCode>&>;

    status = ktl::AwaitableCompletionSource<ktl::StatusCode>::Create(Allocator, AllocationTag, acs);
    if (! ktl::status::succeeded(status))
    {
        co_return(status);
    }

    MyWorkItemType::WorkItemProcessor worker = [](ktl::AwaitableCompletionSource<ktl::StatusCode>& Acs)
    {
        
        // CONSIDER: Encode PID in the filename so that only old files are
        //           deleted.
        ktl::StatusCode status = ktl::status::success;
        DIR *d;
        struct dirent *dir;

        d = opendir("/dev/shm");
        if (d)
        {
            while ((dir = readdir(d)) != nullptr)
            {
                if (std::string_view(dir->d_name).starts_with(_SharedMemoryNamePrefixAnsi))
                {
                    shm_unlink(dir->d_name);
                }
            }

            closedir(d);
        } else {
            status = LinuxError::LinuxErrorToNTStatus(errno);
        }
                
        Acs.SetResult(status);
    };

    MyWorkItemType      workItem(*acs, worker);

    Allocator.GetKtlSystem().DefaultSystemThreadPool().QueueWorkItem(workItem);
    
    status = co_await acs->GetAwaitable();

    co_return(status);  
}
