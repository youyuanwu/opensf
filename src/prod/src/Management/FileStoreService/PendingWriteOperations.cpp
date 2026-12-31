// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Path.h"
#include "FileRecordTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management;
using namespace FileStoreService;

ErrorCode PendingWriteOperations::TryAdd(std::wstring const & key, bool const isFolder)
{
    Common::AcquireWriteLock lock(this->setLock_);
    if (closed_) return ErrorCodeValue::ObjectClosed;
    
    std::wstring path = key;
    while(!path.empty())
    {
        auto iter = this->set_.find(path);
        if (iter != this->set_.end())
        {
            return ErrorCodeValue::FileUpdateInProgress;
        }

        path = Path::GetDirectoryName(path);
    }

    if(isFolder)
    {
        bool pendingWrite = std::any_of(
            set_.cbegin(),
            set_.cend(),
            [&key](std::wstring const & path) { return StringUtility::StartsWithCaseInsensitive<std::wstring>(path, key); });

        if(pendingWrite)
        {
            return ErrorCodeValue::FileUpdateInProgress;
        }
    }

    this->set_.insert(key);

    return ErrorCodeValue::Success;
}

ErrorCode PendingWriteOperations::Contains(std::wstring const & key, /* [out] */ bool & contains)
{
    Common::AcquireReadLock lock(this->setLock_);
    if (closed_) return ErrorCodeValue::ObjectClosed;

    auto iter = this->set_.find(key);

    contains = (iter != this->set_.end());

    return ErrorCodeValue::Success;
}

bool PendingWriteOperations::Remove(std::wstring const & key)
{
    Common::AcquireWriteLock lock(this->setLock_);
    if (closed_) { return false; }

    auto iter = this->set_.find(key);
    if (iter != this->set_.end())
    {
        this->set_.erase(iter);

        return true;
    }

    return false;
}

std::size_t PendingWriteOperations::Count()
{
    Common::AcquireReadLock lock(this->setLock_);
    return this->set_.size();
}

void PendingWriteOperations::Clear()
{
    Common::AcquireWriteLock lock(this->setLock_);
    this->set_.clear();
}

std::set<std::wstring, IsLessCaseInsensitiveComparer<std::wstring>> PendingWriteOperations::Close()
{
    Common::AcquireWriteLock lock(this->setLock_);

    closed_ = true;

    auto removedSet(std::move(this->set_));

    return removedSet;
}
