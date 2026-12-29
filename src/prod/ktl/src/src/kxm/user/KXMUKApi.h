/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMUKApi.cpp

Abstract:

    Implementation of user space APIs to acces KXM driver.

--*/

#include "KXMKApi.h"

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

    int Close();

    inline void SetOpen()
    {
        _IsOpen = 1;
    }
    
    inline std::uint8_t IsOpen()
    {
        return(_IsOpen == 1);
    }
    
    inline void SetKxmHandle(HANDLE KxmHandle)
    {
        _KxmHandle = KxmHandle;
    }

    inline HANDLE GetKxmHandle()
    {
        return(_KxmHandle);
    }

    inline void SetUseFileSystemOnly()
    {
        _UseFileSystemOnly = true;
    }
    
    inline std::uint8_t UseFileSystemOnly()
    {
        return(_UseFileSystemOnly);
    }

    inline std::uint8_t SetCompletionPort(HANDLE CompletionPortHandle)
    {
        if (_CompletionPort != NULL)
        {
            return(true);
        }
        _CompletionPort = CompletionPortHandle;
        
        return(false);
    }
    
    inline HANDLE GetCompletionPort()
    {
        return(_CompletionPort);
    }

    inline void SetCompletionKey(ULONG_PTR CompletionKey)
    {
        _CompletionKey = CompletionKey;
    }
    
    inline ULONG_PTR GetCompletionKey()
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
    std::atomic<std::int32_t> _IsOpen;
    std::uint8_t _UseFileSystemOnly;
    HANDLE _KxmHandle;
    HANDLE _CompletionPort;
    ULONG_PTR _CompletionKey;
    std::uint32_t _MaxConcurrentThreads;
};


// User
std::expected<int, std::error_code> GetDirectDiskDeviceFD(const char* fileName);

NTSTATUS KXMReadFileAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped);

NTSTATUS KXMWriteFileAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped);

NTSTATUS KXMReadFileScatterAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped);

NTSTATUS KXMWriteFileGatherAsyncU(HANDLE DevFD, KXMFileHandle& FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped);

NTSTATUS KXMCloseFileU(HANDLE DevFD, KXMFileHandle& FileHandle);

NTSTATUS KXMFlushBuffersFileU(HANDLE DevFD, KXMFileHandle& FileHandle);

