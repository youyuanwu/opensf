// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/RwLock.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"

import std;
import opensf.common.error;
import opensf.hosting.principals;

using namespace Common;
using namespace Hosting2;

StringLiteral const TracePrincipalsProviderContext("PrincipalsProviderContext");

PrincipalsProviderContext::PrincipalsProviderContext() 
    : securityPrincipalInformation_(),
    lock_()
{
}

PrincipalsProviderContext::~PrincipalsProviderContext()
{
}

void PrincipalsProviderContext::AddSecurityPrincipals(std::vector<SecurityPrincipalInformation> const & principalsInfo)
{
    for(auto iter = principalsInfo.begin(); iter != principalsInfo.end(); ++iter)
    {
        auto principal = std::make_shared<SecurityPrincipalInformation>((*iter).Name, (*iter).SecurityPrincipalId, (*iter).SidString, (*iter).IsLocalUser);
        securityPrincipalInformation_.push_back(std::move(principal));
    }
}

ErrorCode PrincipalsProviderContext::TryGetPrincipalId(std::wstring const & name, /* [out] */ std::wstring & userId) const
{
    AcquireReadLock lock(lock_);
    for (auto it = securityPrincipalInformation_.begin(); it != securityPrincipalInformation_.end(); ++it)
    {
        if (StringUtility::AreEqualCaseInsensitive((*it)->Name, name))
        {
            userId = (*it)->SecurityPrincipalId;
            return ErrorCode(ErrorCodeValue::Success);
        }
    }
    return ErrorCode(ErrorCodeValue::ApplicationPrincipalDoesNotExist);
}

std::vector<SidSPtr> const & PrincipalsProviderContext::GetPrincipalSids()
{
    ASSERT_IF(principalSids_.size() != securityPrincipalInformation_.size(), "InitializaeSecurityPrincipalSids must be called before GetPrincipalSids");
    return principalSids_;
}

ErrorCode PrincipalsProviderContext::InitializeSecurityPrincipalSids()
{
    if(principalSids_.empty())
    {
        AcquireWriteLock lock(lock_);
        if(principalSids_.empty())
        {
            for (auto it = securityPrincipalInformation_.begin(); it != securityPrincipalInformation_.end(); ++it)
            {
                SidSPtr userSid;
                auto error = BufferedSid::CreateSPtrFromStringSid((*it)->SidString, userSid);
                if(!error.IsSuccess())
                {
                    principalSids_.clear();
                    return error;
                }
                principalSids_.push_back(std::move(userSid));
            }
        }
    }
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode PrincipalsProviderContext::TryGetPrincipalInfo(
    std::wstring const & name,
    /* [out] */ SecurityPrincipalInformationSPtr & principalInfo)
{
    for (auto it = securityPrincipalInformation_.begin(); it != securityPrincipalInformation_.end(); ++it)
    {
        if (StringUtility::AreEqualCaseInsensitive((*it)->Name, name))
        {
            principalInfo = *it;
            return ErrorCode(ErrorCodeValue::Success);
        }
    }
    return ErrorCode(ErrorCodeValue::ApplicationPrincipalDoesNotExist);
}
