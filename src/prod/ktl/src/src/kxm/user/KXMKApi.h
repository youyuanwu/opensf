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
                        HANDLE CompHandle, std::uintptr_t CompletionKey,
                        std::uint32_t MaxConcurrentThreads);

std::expected<KXMCompletionEvent, std::error_code> GetQueuedCompletionStatusK(
    HANDLE DevFD, HANDLE CompHandle, std::uint32_t MilliSecondsTimeout);

std::error_code PostQueuedCompletionStatusK(HANDLE DevFD, HANDLE CompHandle,
                        std::uint32_t DataXfred, std::uintptr_t CompletionKey,
                        OVERLAPPED* Overlapped);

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

ktl::StatusCode KXMReadFileAsyncK(HANDLE DevFD, HANDLE FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped);

ktl::StatusCode KXMWriteFileAsyncK(HANDLE DevFD, HANDLE FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped);

ktl::StatusCode KXMReadFileScatterAsyncK(HANDLE DevFD, HANDLE FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped);

ktl::StatusCode KXMWriteFileGatherAsyncK(HANDLE DevFD, HANDLE FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped);

ktl::StatusCode KXMCloseFileK(HANDLE DevFD, HANDLE FileHandle);

ktl::StatusCode KXMFlushBuffersFileK(HANDLE DevFD, HANDLE FileHandle);
