// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ThreadErrorMessages.h"
#include <cstdint>
#include "Common/ProcessInfo.h"

#include <string>
#include "Common/RwLock.h"

using namespace std;
using namespace Common;

// Should always be written and read through FabricCommon.dll.
//
// Cleanup happens when the ErrorCode object that set the 
// message destructs.
//
ThreadErrorMessages GlobalThreadErrorMessages;

ThreadErrorMessages::ThreadErrorMessages()
    : tidMessages_()
    , lock_()
{
}

std::uint32_t ThreadErrorMessages::SetMessage(wstring const & msg)
{
    auto tid = ProcessInfo::CurrentThreadId();

    AcquireWriteLock lock(lock_);

    tidMessages_[tid] = msg;

    return tid;
}

wstring ThreadErrorMessages::GetMessage()
{
    auto tid = ProcessInfo::CurrentThreadId();

    AcquireReadLock lock(lock_);

    auto it = tidMessages_.find(tid);
    if (it != tidMessages_.end())
    {
        return it->second;
    }

    return L"";
}

void ThreadErrorMessages::ClearMessage(std::uint32_t tid)
{
    AcquireWriteLock lock(lock_);

    tidMessages_.erase(tid);
}
