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
std::expected<KXMHandle, std::error_code> CreateIoCompletionPortK(KXMHandle DevFD, KXMHandle FileHandle,
                        KXMHandle CompHandle, std::uintptr_t CompletionKey,
                        std::uint32_t MaxConcurrentThreads);

std::expected<KXMCompletionEvent, std::error_code> GetQueuedCompletionStatusK(
    KXMHandle DevFD, KXMHandle CompHandle, std::uint32_t MilliSecondsTimeout);

std::error_code PostQueuedCompletionStatusK(KXMHandle DevFD, KXMHandle CompHandle,
                        std::uint32_t DataXfred, std::uintptr_t CompletionKey,
                        OVERLAPPED* Overlapped);

std::error_code SetCompletionThreadK(KXMHandle DevFD, KXMHandle CompHandle, CPortExecuteCommand Command);

std::error_code CloseIoCompletionPortK(KXMHandle DevFD, KXMHandle CompHandle);

//////////////////////////////////////
//////////////////////////////////////
////////////KXM File APIs/////////////
//////////////////////////////////////
//////////////////////////////////////


// Kernel
std::expected<KXMHandle, std::error_code> KXMCreateEventFileK(KXMHandle device, const char* name,
                                                            FileMode mode, pid_t remotePid);

ktl::StatusCode KXMReadFileAsyncK(KXMHandle DevFD, KXMHandle FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped);

ktl::StatusCode KXMWriteFileAsyncK(KXMHandle DevFD, KXMHandle FileHandle, void *UserAddress,
                        int NumPages, OVERLAPPED* Overlapped);

ktl::StatusCode KXMReadFileScatterAsyncK(KXMHandle DevFD, KXMHandle FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped);

ktl::StatusCode KXMWriteFileGatherAsyncK(KXMHandle DevFD, KXMHandle FileHandle,
                        KXMFileOffset Frag[], int NumEntries, 
                        OVERLAPPED* Overlapped);

ktl::StatusCode KXMCloseFileK(KXMHandle DevFD, KXMHandle FileHandle);
