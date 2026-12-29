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

    BOOL Close();

    inline VOID SetOpen()
    {
        _IsOpen = 1;
    }
    
    inline BOOLEAN IsOpen()
    {
        return(_IsOpen == 1);
    }
    
    inline VOID SetKxmHandle(HANDLE KxmHandle)
    {
        _KxmHandle = KxmHandle;
    }

    inline HANDLE GetKxmHandle()
    {
        return(_KxmHandle);
    }

    inline VOID SetUseFileSystemOnly()
    {
        _UseFileSystemOnly = TRUE;
    }
    
    inline BOOLEAN UseFileSystemOnly()
    {
        return(_UseFileSystemOnly);
    }

    inline BOOLEAN SetCompletionPort(HANDLE CompletionPortHandle)
    {
        if (_CompletionPort != NULL)
        {
            return(TRUE);
        }
        _CompletionPort = CompletionPortHandle;
        
        return(FALSE);
    }
    
    inline HANDLE GetCompletionPort()
    {
        return(_CompletionPort);
    }

    inline VOID SetCompletionKey(ULONG_PTR CompletionKey)
    {
        _CompletionKey = CompletionKey;
    }
    
    inline ULONG_PTR GetCompletionKey()
    {
        return(_CompletionKey);
    }

    inline VOID SetMaxConcurrentThreads(ULONG MaxConcurrentThreads)
    {
        _MaxConcurrentThreads = MaxConcurrentThreads;
    }

    inline ULONG GetMaxConcurrentThreads()
    {
        return(_MaxConcurrentThreads);
    }
    
private:
    std::atomic<LONG> _IsOpen;
    BOOLEAN _UseFileSystemOnly;
    HANDLE _KxmHandle;
    HANDLE _CompletionPort;
    ULONG_PTR _CompletionKey;
    ULONG _MaxConcurrentThreads;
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

