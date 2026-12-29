/*++

Copyright (c) Microsoft Corporation

Module Name:

    KXMKApi.cpp

Abstract:

    Implementation of user space APIs to acces KXM driver.

--*/

#pragma once

#include <expected>
#include <system_error>
#include <KXMApi.h>

//////////////////////////////////////
//////////////////////////////////////
////////CompletionPort APIs///////////
//////////////////////////////////////
//////////////////////////////////////

// Kernel
std::expected<HANDLE, std::error_code> CreateIoCompletionPortK(HANDLE DevFD, HANDLE FileHandle,
                        HANDLE CompHandle, ULONG_PTR CompletionKey, 
                        std::uint32_t MaxConcurrentThreads);

std::expected<KXMCompletionEvent, std::error_code> GetQueuedCompletionStatusK(
    HANDLE DevFD, HANDLE CompHandle, std::uint32_t MilliSecondsTimeout);

std::error_code PostQueuedCompletionStatusK(HANDLE DevFD, HANDLE CompHandle,
                        std::uint32_t DataXfred, ULONG_PTR CompletionKey,
                        LPOVERLAPPED Overlapped);

std::error_code SetCompletionThreadK(HANDLE DevFD, HANDLE CompHandle, CPortExecuteCommand Command);

std::error_code CloseIoCompletionPortK(HANDLE DevFD, HANDLE CompHandle);

//////////////////////////////////////
//////////////////////////////////////
////////////KXM File APIs/////////////
//////////////////////////////////////
//////////////////////////////////////


// Kernel
std::expected<HANDLE, std::error_code> KXMCreateFileK(HANDLE DevFD, const char *FileName,
                            unsigned long *NumCacheEntries, std::uint8_t IsEventFile, FileMode Mode,
                            pid_t RemotePID, std::uint32_t Flags);

NTSTATUS KXMReadFileAsyncK(HANDLE DevFD, HANDLE FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped);

NTSTATUS KXMWriteFileAsyncK(HANDLE DevFD, HANDLE FileHandle, void *UserAddress,
                        int NumPages, LPOVERLAPPED Overlapped);

NTSTATUS KXMReadFileScatterAsyncK(HANDLE DevFD, HANDLE FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped);

NTSTATUS KXMWriteFileGatherAsyncK(HANDLE DevFD, HANDLE FileHandle, 
                        KXMFileOffset Frag[], int NumEntries, 
                        LPOVERLAPPED Overlapped);

NTSTATUS KXMCloseFileK(HANDLE DevFD, HANDLE FileHandle);

NTSTATUS KXMFlushBuffersFileK(HANDLE DevFD, HANDLE FileHandle);
