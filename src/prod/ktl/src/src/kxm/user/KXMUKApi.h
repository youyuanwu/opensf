/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMUKApi.cpp

Abstract:

    Implementation of user space APIs to acces KXM driver.

--*/

#include "KXMKApi.h"
#include "KxmDevice.h"
#include "../../KtlAsyncFile.h"

//////////////////////////////////////
//////////////////////////////////////
////////////KXM File APIs/////////////
//////////////////////////////////////
//////////////////////////////////////

#define KXM_FILEHANDLE_TAG 'KXFH'
class KXMFileHandle final : public KRTT, public KShared<KXMFileHandle>, public KObject<KXMFileHandle>
{
    K_RUNTIME_TYPED(KXMFileHandle);
    K_FORCE_SHARED(KXMFileHandle);

public:
    static KXMFileHandle::SPtr Create();

    bool Close();
    bool CreateCompletionPort(std::uint32_t workers);

    inline void SetOpen()
    {
        _IsOpen = true;
    }
    
    inline bool IsOpen() const
    {
        return _IsOpen.load();
    }
    
    inline void SetKxmHandle(KXMHandle KxmHandle)
    {
        _KxmHandle = KxmHandle;
    }

    inline KXMHandle GetKxmHandle()
    {
        return(_KxmHandle);
    }

    void SetFile(ktl::AsyncFileBinding const& binding)
    {
        _File = binding.file;
        _KxmHandle = reinterpret_cast<KXMHandle>(static_cast<std::intptr_t>(binding.descriptor));
    }

    opensf::os::async_file& GetFile() { return *_File; }
    
    inline bool UseFileSystemOnly() const
    {
        return _File.has_value();
    }

    inline bool SetCompletionPort(KXMHandle CompletionPortHandle)
    {
        if (_CompletionPort != NULL)
        {
            return(true);
        }
        _CompletionPort = CompletionPortHandle;
        
        return(false);
    }
    
    inline KXMHandle GetCompletionPort()
    {
        return(_CompletionPort);
    }

    inline void SetCompletionKey(std::uintptr_t CompletionKey)
    {
        _CompletionKey = CompletionKey;
    }
    
    inline std::uintptr_t GetCompletionKey()
    {
        return(_CompletionKey);
    }

    inline void SetMaxConcurrentThreads(std::uint32_t MaxConcurrentThreads)
    {
        _MaxConcurrentThreads = MaxConcurrentThreads;
    }

    inline std::uint32_t GetMaxConcurrentThreads()
    {
        return(_MaxConcurrentThreads);
    }
    
private:
    std::atomic<bool> _IsOpen{false};
    std::optional<opensf::os::async_file> _File;
    std::optional<ktl::KxmDevice> _OwnedPortDevice;
    KXMHandle _KxmHandle;
    KXMHandle _CompletionPort;
    std::uintptr_t _CompletionKey;
    std::uint32_t _MaxConcurrentThreads;
};


inline KXMFileHandle::SPtr ResolveFile(KXMHandle file)
{
    auto handle = static_cast<KXMFileHandle*>(file);
    KInvariant(is_type<KXMFileHandle>(handle));
    return handle;
}

// User
ktl::StatusCode KXMReadFileAsyncU(KXMHandle DevFD, KXMFileHandle& FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped);

ktl::StatusCode KXMWriteFileAsyncU(KXMHandle DevFD, KXMFileHandle& FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped);

ktl::StatusCode KXMReadFileScatterAsyncU(KXMHandle DevFD, KXMFileHandle& FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped);

ktl::StatusCode KXMWriteFileGatherAsyncU(KXMHandle DevFD, KXMFileHandle& FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped);

ktl::StatusCode KXMFlushBuffersFileU(KXMHandle DevFD, KXMFileHandle& FileHandle);

