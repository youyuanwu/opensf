// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SecurityPrincipalHelper.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.identity;

using namespace Common;

StringLiteral const TraceSecurityPrincipalHelper("SecurityPrincipalHelper");

ErrorCode SecurityPrincipalHelper::AcquireMutex(std::wstring const & mutexName, /* [out] */ MutexHandleUPtr & mutex)
{
    mutex = MutexHandle::CreateUPtr(mutexName);
    WriteNoise(TraceSecurityPrincipalHelper, "{0}: Wait for mutex", mutexName);
    auto error = mutex->WaitOne();
    if (!error.IsSuccess())
    {
        WriteTrace(error.ToLogLevel(), TraceSecurityPrincipalHelper,
            "{0}: Error waiting for mutex: error={1}", mutexName, error);
    }
    return error;
}

std::wstring SecurityPrincipalHelper::GetMembershipString(std::vector<std::wstring> const & membership)
{
    std::wstring result(L"Membership = ");
    for (std::size_t i = 0; i < membership.size(); ++i)
    {
        if (i) result += L",";
        result += membership[i];
    }
    return result;
}

ErrorCode SecurityPrincipalHelper::GetMembers(std::wstring const & accountName, /* [out] */ std::vector<std::wstring> & members)
{
    auto result = opensf::os::group_members(LookupName(accountName));
    if (!result)
    {
        if (result.error() == std::errc::no_such_file_or_directory) return ErrorCodeValue::NotFound;
        auto error = ErrorCode::FromWin32Error(result.error().value());
        WriteWarning(TraceSecurityPrincipalHelper, "Error getting group members for {0}: {1}", accountName, error);
        return error;
    }
    for (auto const & member : *result) members.push_back(StringUtility::Utf8ToUtf16(member));
    return ErrorCodeValue::Success;
}

ErrorCode SecurityPrincipalHelper::GetMembership(std::wstring const & accountName, /* [out] */ std::vector<std::wstring> & memberOf)
{
    auto result = opensf::os::user_groups(LookupName(accountName));
    if (!result)
    {
        auto error = result.error() == std::errc::no_such_file_or_directory
            ? MissingMembershipError() : ErrorCode::FromWin32Error(result.error().value());
        WriteWarning(TraceSecurityPrincipalHelper, "Error getting membership for {0}: {1}", accountName, error);
        return error;
    }
    for (auto const & group : *result) memberOf.push_back(StringUtility::Utf8ToUtf16(group));
    return ErrorCodeValue::Success;
}

ErrorCode SecurityPrincipalHelper::GetUserComment(std::wstring const & accountName, /* [out] */ std::wstring & comment)
{
    auto result = opensf::os::user_comment(LookupName(accountName));
    if (!result)
    {
        if (result.error() == std::errc::no_such_file_or_directory) return ErrorCodeValue::NotFound;
        auto error = ErrorCode::FromWin32Error(result.error().value());
        WriteWarning(TraceSecurityPrincipalHelper, "Error getting user information for {0}: {1}", accountName, error);
        return error;
    }
    comment = StringUtility::Utf8ToUtf16(*result);
    WriteNoise(TraceSecurityPrincipalHelper, "User {0}: retrieved comment \"{1}\"", accountName, comment);
    return ErrorCodeValue::Success;
}
