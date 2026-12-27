// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SecurityPrincipalHelper.h"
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
    return ErrorCode::FromWin32Error(ERROR_INVALID_PARAMETER);
}

namespace
{
    // Use argv, not a shell: user and group names are data, not command text.
    ErrorCode UpdateMembership(vector<string> const & args, bool removing = false)
    {
        for (int attempt = 0; attempt <= 5; ++attempt)
        {
            if (attempt) this_thread::sleep_for(chrono::milliseconds(100));
            auto result = opensf::os::run_process(args);
            if (!result) return ErrorCode::FromErrno(result.error().value());
            int code = *result;
            // reproc reports signal termination as 128 + signal; don't retry it.
            if (code > 128) return ErrorCodeValue::OperationFailed;
            // Deletion is idempotent; a primary group cannot be removed this way.
            if (code == 0 || (removing && (code == 3 || code == 6 || code == 7 || code == 8)))
                return ErrorCodeValue::Success;
        }
        return ErrorCodeValue::OperationFailed;
    }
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
        auto uid = static_cast<PLSID>(sid)->SubAuthority[SID_SUBAUTH_ARRAY_UID];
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
    for (auto const & member : *current)
    {
        if (requested.erase(member)) continue;
        auto error = UpdateMembership({"/usr/bin/gpasswd", "-d", member, "--", name}, true);
        if (!error.IsSuccess()) return error;
    }
    for (auto const & user : requested)
    {
        auto error = UpdateMembership({"/usr/sbin/usermod", "-a", "-G", name, "--", user});
        if (!error.IsSuccess()) return error;

        // File Store service accounts keep their primary group outside the FSS group.
        bool fileStore = user == "P_FSSUserffffffff" || user == "S_FSSUserffffffff";
        if (user != "sfuser" && (!fileStore || name == "FSSGroupffffffff"))
        {
            error = UpdateMembership({"/usr/sbin/usermod", "-g", name, "--", user});
            if (!error.IsSuccess()) return error;
        }
    }
    return ErrorCodeValue::Success;
}
