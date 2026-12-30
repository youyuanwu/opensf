// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SecurityPrincipalHelper.h"
import opensf.win32.errors;
#include "Common/AssertWF.h"
#include "Common/LinuxAccounts.h"
#include "Common/Sid.h"
#include <cerrno>
#include <pwd.h>

import std;
import opensf.common.strings;
import opensf.os.identity;
import opensf.os.process;

using namespace std;
using namespace Common;

string SecurityPrincipalHelper::LookupName(wstring const & name)
{
    // Match the byte limit used when SF provisions Linux users and groups.
    return StringUtility::Utf16ToUtf8(name).substr(0, 32);
}

ErrorCode SecurityPrincipalHelper::MissingMembershipError()
{
    return ErrorCode::FromWin32Error(opensf::win32::InvalidParameter);
}

void SecurityPrincipalHelper::SetupServiceAccount(wstring const &, wstring const &)
{
    Assert::CodingError("not implemented");
}

namespace
{
    LinuxAccounts Accounts()
    {
        return {[](LinuxAccounts::Arguments const & args, string_view input) {
            return opensf::os::run_process(args, {}, {}, input);
        }};
    }

    ErrorCode CheckGroup(string const & group)
    {
        auto members = opensf::os::group_members(group);
        if (members) return ErrorCodeValue::Success;
        if (members.error() == errc::no_such_file_or_directory) return ErrorCodeValue::NotFound;
        return ErrorCode::FromErrno(members.error().value());
    }

    ErrorCode RemoveProfile(string const & name, SidSPtr const & sid, bool ignoreProfileError)
    {
        // A stale SID must not remove a new account that reused the same name.
        vector<char> storage(1024);
        passwd entry{}, *user = nullptr;
        int rc;
        while ((rc = ::getpwnam_r(name.c_str(), &entry, storage.data(), storage.size(), &user)) == ERANGE)
            storage.resize(storage.size() * 2);
        if (rc) return ErrorCode::FromErrno(rc);
        if (!user) return ErrorCodeValue::Success;
        if (user->pw_uid == 0 || (sid &&
            (sid->GetSubAuthority(opensf::win32::DomainIndex) != opensf::win32::UserDomainId ||
             sid->GetSubAuthority(opensf::win32::UserIdIndex) != user->pw_uid)))
        {
            return ErrorCodeValue::InvalidArgument;
        }
        return Accounts().DeleteProfile(name, ignoreProfileError);
    }
}

ErrorCode SecurityPrincipalHelper::CreateUserAccount(wstring const & name, wstring const & password, wstring const & comment)
{
    return Accounts().CreateUser(LookupName(name), password, StringUtility::Utf16ToUtf8(comment));
}

ErrorCode SecurityPrincipalHelper::CreateGroupAccount(wstring const & name, wstring const & comment)
{
    return Accounts().CreateGroup(LookupName(name), StringUtility::Utf16ToUtf8(comment));
}

ErrorCode SecurityPrincipalHelper::DeleteUserAccount(wstring const & name)
{
    return Accounts().DeleteUser(LookupName(name));
}

ErrorCode SecurityPrincipalHelper::DeleteUserProfile(wstring const & name, SidSPtr const & sid)
{
    return RemoveProfile(LookupName(name), sid, false);
}

ErrorCode SecurityPrincipalHelper::DeleteUserAccountIgnoreDeleteProfileError(wstring const & name, SidSPtr const & sid)
{
    return RemoveProfile(LookupName(name), sid, true);
}

ErrorCode SecurityPrincipalHelper::DeleteGroupAccount(wstring const & name)
{
    return Accounts().DeleteGroup(LookupName(name));
}

ErrorCode SecurityPrincipalHelper::GetGroupComment(wstring const & accountName, /* [out] */ wstring & comment)
{
    auto name = LookupName(accountName);
    auto error = CheckGroup(name);
    if (!error.IsSuccess()) return error;
    auto result = opensf::os::user_comment(LinuxAccounts::ShadowUser(name));
    if (!result)
    {
        // NotFound tells Hosting to create a new group. This group already exists,
        // but without its metadata we cannot establish SF ownership.
        if (result.error() == errc::no_such_file_or_directory) return ErrorCodeValue::InvalidState;
        return ErrorCode::FromErrno(result.error().value());
    }
    comment = StringUtility::Utf8ToUtf16(*result);
    return ErrorCodeValue::Success;
}

ErrorCode SecurityPrincipalHelper::UpdateUserComment(wstring const & name, wstring const & comment)
{
    return Accounts().UpdateComment(LookupName(name), StringUtility::Utf16ToUtf8(comment));
}

ErrorCode SecurityPrincipalHelper::UpdateGroupComment(wstring const & accountName, wstring const & comment)
{
    auto name = LookupName(accountName);
    auto error = CheckGroup(name);
    if (!error.IsSuccess()) return error;
    return Accounts().UpdateComment(LinuxAccounts::ShadowUser(name), StringUtility::Utf16ToUtf8(comment));
}

ErrorCode SecurityPrincipalHelper::AddMemberToLocalGroup(wstring const & group, wstring const & user)
{
    return Accounts().AddMember(LookupName(group), LookupName(user));
}

ErrorCode SecurityPrincipalHelper::RemoveMemberFromLocalGroup(wstring const & group, wstring const & user)
{
    return Accounts().RemoveMember(LookupName(group), LookupName(user));
}

ErrorCode SecurityPrincipalHelper::SetLocalGroupMembers(wstring const & groupName, vector<PSID> const & membersToSet)
{
    if (membersToSet.empty() || groupName.empty()) return ErrorCodeValue::InvalidArgument;
    auto name = LookupName(groupName);
    set<string> requested;
    vector<char> storage(16384);
    for (auto sid : membersToSet)
    {
        if (!Sid::IsValid(sid)) return ErrorCodeValue::InvalidArgument;
        auto uid = static_cast<PLSID>(sid)->SubAuthority[opensf::win32::UserIdIndex];
        passwd entry{}, *user = nullptr;
        int rc = getpwuid_r(uid, &entry, storage.data(), storage.size(), &user);
        if (rc) return ErrorCode::FromErrno(rc);
        if (!user) return ErrorCodeValue::InvalidArgument;
        requested.emplace(user->pw_name);
    }

    auto current = opensf::os::group_members(name);
    if (!current)
    {
        if (current.error() == errc::no_such_file_or_directory) return ErrorCodeValue::NotFound;
        return ErrorCode::FromErrno(current.error().value());
    }
    auto accounts = Accounts();
    for (auto const & member : *current)
    {
        if (requested.erase(member)) continue;
        auto error = accounts.RemoveMember(name, member);
        if (!error.IsSuccess()) return error;
    }
    for (auto const & user : requested)
    {
        auto error = accounts.AddMember(name, user, true);
        if (!error.IsSuccess()) return error;
    }
    return ErrorCodeValue::Success;
}
