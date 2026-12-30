// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <map>
#include <memory>
#include "Common/RwLock.h"
#include "Common/StringUtility.h"
#include "Common/ErrorCode.h"
#include "Hosting2/SecurityIdentityMap.h"

import std;

using namespace std;
using namespace Common;
using namespace Hosting2;

template <class T>
SecurityIdentityMap<T>::SecurityIdentityMap()
    : lock_(),
    map_(),
    isClosed_(false)
{
}

template <class T>
SecurityIdentityMap<T>::~SecurityIdentityMap()
{
}

template <class T>
ErrorCode SecurityIdentityMap<T>::Add(
    wstring const & principalId,
    T const & principal)
{
    {
        AcquireWriteLock writeLock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(principalId);
        if (iter != map_.end())
        {
            return ErrorCode(ErrorCodeValue::AlreadyExists);
        }
        else
        {
            map_.insert(make_pair(principalId, principal));
        }
    }
    return ErrorCode(ErrorCodeValue::Success);
}

template <class T>
ErrorCode SecurityIdentityMap<T>::Contains(wstring const & principalId, /* [out] */ bool & contains)
{
    T principal;
    auto error = this->Get(principalId, principal);
    if (error.IsSuccess())
    {
        contains = true;
        return ErrorCode(ErrorCodeValue::Success);
    }
    else if (error.IsError(ErrorCodeValue::NotFound))
    {
        contains = false;
        return ErrorCode(ErrorCodeValue::Success);
    }
    else
    {
        contains = false;
        return error;
    }
}

template <class T>
ErrorCode SecurityIdentityMap<T>::Get(
    wstring const & principalId, 
    /* [out] */ T & principal)
{
    {
        AcquireReadLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(principalId);
        if (iter == map_.end())
        {
            return ErrorCode(ErrorCodeValue::NotFound);
        }
        principal = iter->second;
    }

    return ErrorCode(ErrorCodeValue::Success);
}

template <class T>
ErrorCode SecurityIdentityMap<T>::Remove(
    wstring const & principalId,
    /* [out] */ T & obj)
{
    {
        AcquireWriteLock lock(lock_);
        if (isClosed_) { return ErrorCode(ErrorCodeValue::ObjectClosed); }

        auto iter = map_.find(principalId);
        if (iter == map_.end())
        {
            return ErrorCode(ErrorCodeValue::NotFound);
        }
        obj = iter->second;
        map_.erase(iter);
    }
    return ErrorCode(ErrorCodeValue::Success);
}

template <class T>
vector<T> SecurityIdentityMap<T>::Close()
{
    vector<T> retval;

    {
        AcquireWriteLock writelock(lock_);
        if (!isClosed_)
        {
            for(auto i = map_.begin(); i != map_.end(); ++i)
            {
                retval.push_back(move(i->second));
            }

            map_.clear();
            isClosed_ = true;
        }
    }

    return retval;
}

template <class T>
vector<T> SecurityIdentityMap<T>::GetAll()
{
    vector<T> retval;

    {
        AcquireReadLock lock(lock_);
        if (!isClosed_)
        {
            for (auto i = map_.begin(); i != map_.end(); ++i)
            {
                retval.push_back(i->second);
            }
        }
    }

    return retval;
}

namespace Hosting2
{
    class SecurityGroup;
    class NodeEnvironmentManager;
    class ActivatorRequestor;

    template class SecurityIdentityMap<std::shared_ptr<SecurityGroup>>;
    template class SecurityIdentityMap<std::shared_ptr<NodeEnvironmentManager>>;
    template class SecurityIdentityMap<std::shared_ptr<ActivatorRequestor>>;
}