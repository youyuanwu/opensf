// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/RwLock.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.hosting.endpoints;

using namespace Common;
using namespace Hosting2;

StringLiteral const TraceSource("PortAclRef");

PortAclRef::PortAclRef(
    std::wstring const & principalSid,
    unsigned int port,
    bool isHttps,
    std::vector<std::wstring> const & prefixes)
    : ownerIds_()
    , principalSid_(principalSid)
    , port_(port)
    , isHttps_(isHttps)
    , prefixes_(prefixes)
    , refCount_(0)
    , lock_()
    , closed_(false)
{
}

PortAclRef::~PortAclRef()
{
}

ErrorCode PortAclRef::ConfigurePortAclsIfNeeded(
    std::wstring const & nodeId,
    std::wstring const & servicePackageId,
    std::wstring const & sddl,
    HttpPortAclCallback const & callback)
{
    ErrorCode error(ErrorCodeValue::Success);
    {
        AcquireWriteLock lock(lock_);
        if (closed_)
        {
            return ErrorCodeValue::ObjectClosed;
        }
        if (refCount_ == 0)
        {
            error = callback(sddl, port_, isHttps_, prefixes_);
            if (!error.IsSuccess())
            {
                WriteWarning(
                    TraceSource,
                    "RegisterHttpUrlAcl returned errorcode {0} for port {1}",
                    error,
                    port_);
                closed_ = true;
                return error;
            }
        }
        auto it = ownerIds_.find(nodeId);
        if (it == ownerIds_.end())
        {
            std::set<std::wstring> packageIds;
            packageIds.insert(servicePackageId);
            ownerIds_.insert(std::make_pair(nodeId, packageIds));
        }
        else
        {
            auto iter = it->second.find(servicePackageId);
            if (iter != it->second.end())
            {
                return ErrorCodeValue::Success;
            }
            else
            {
                it->second.insert(servicePackageId);
            }
        }
        refCount_++;
    }
    return error;
}

ErrorCode PortAclRef::RemovePortAclsIfNeeded(
    std::wstring const & nodeId,
    std::wstring const & servicePackageId,
    std::wstring const & sddl,
    HttpPortAclCallback const & callback)
{
    ErrorCode error(ErrorCodeValue::Success);
    AcquireWriteLock lock(lock_);
    
    auto it = ownerIds_.find(nodeId);
    if (it != ownerIds_.end())
    {
        auto it2 = it->second.find(servicePackageId);
        if (it2 != it->second.end())
        {
            it->second.erase(it2);
            refCount_--;
            if (refCount_ == 0)
            {
                error = callback(sddl, port_, isHttps_, prefixes_);
                closed_ = true;
            }
            if (it->second.empty())
            {
                ownerIds_.erase(it);
            }
        }
        else
        {
            error = ErrorCodeValue::NotFound;
        }
    }
    else
    {
        error = ErrorCodeValue::NotFound;
    }
    return error;
}

ErrorCode PortAclRef::RemoveAllForNode(
    std::wstring const & nodeId,
    std::wstring const & sddl,
    HttpPortAclCallback const & callback)
{
    ErrorCode error(ErrorCodeValue::Success);
    {
        AcquireWriteLock lock(lock_);
        auto it = ownerIds_.find(nodeId);
        if (it != ownerIds_.end())
        {
            if (!it->second.empty())
            {
                refCount_ -= static_cast<unsigned int>(it->second.size());
                if (refCount_ == 0 )
                {
                    if (!sddl.empty())
                    {
                        error = callback(sddl, port_, isHttps_, prefixes_);
                    }
                    closed_ = true;
                }
            }
        }
    }
    return error;
}
