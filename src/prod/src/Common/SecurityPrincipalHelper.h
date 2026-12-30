// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include <vector>
#include "Common/ErrorCode.h"
#include "Common/MutexHandle.h"
#include "Common/SecurityFwd.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class SecurityPrincipalHelper : protected Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
    public:

        static Common::ErrorCode AddMemberToLocalGroup(std::wstring const & parentGroupAccountName, std::wstring const & memberToAddAccountName);
        static Common::ErrorCode RemoveMemberFromLocalGroup(std::wstring const & parentGroupAccountName, std::wstring const & memberToAddAccountName);
        static Common::ErrorCode SetLocalGroupMembers(std::wstring const & parentGroupAccountName, std::vector<SidPointer> const & membersToSet);

        static Common::ErrorCode CreateUserAccount(std::wstring const & accountName, std::wstring const & password, std::wstring const & comment);
        static Common::ErrorCode CreateGroupAccount(std::wstring const & groupName, std::wstring const & comment);
        static void SetupServiceAccount(std::wstring const & serviceName, std::wstring const & accountName);

        static Common::ErrorCode DeleteUserProfile(std::wstring const & accountName, Common::SidSPtr const& sid = Common::SidSPtr());
        static Common::ErrorCode DeleteUserAccount(std::wstring const & accountName);
        static Common::ErrorCode DeleteUserAccountIgnoreDeleteProfileError(std::wstring const & accountName, Common::SidSPtr const& sid = Common::SidSPtr());

        static Common::ErrorCode DeleteGroupAccount(std::wstring const & groupName);

        static Common::ErrorCode DeleteUsersWithCommentPrefix(std::wstring const & commentPrefix);
        static Common::ErrorCode DeleteGroupWithCommentPrefix(std::wstring const & commentPrefix);

        static Common::ErrorCode GetMembership(std::wstring const & accountName, /* [out] */ std::vector<std::wstring> & memberOf);
        static Common::ErrorCode GetMembers(std::wstring const & accountName, /* [out] */ std::vector<std::wstring> & members);

        static Common::ErrorCode GetGroupComment(std::wstring const & accountName, /* [out] */ std::wstring & comment);
        static Common::ErrorCode GetUserComment(std::wstring const & accountName, /* [out] */ std::wstring & comment);

        static Common::ErrorCode UpdateGroupComment(std::wstring const & accountName, std::wstring const& comment);
        static Common::ErrorCode UpdateUserComment(std::wstring const & accountName, std::wstring const& comment);

        static std::wstring GetMembershipString(std::vector<std::wstring> const& membership);

        static Common::ErrorCode AcquireMutex(std::wstring const& mutexName, /* [out] */ Common::MutexHandleUPtr & mutex);

    private:
        static std::string LookupName(std::wstring const & name);
        static Common::ErrorCode MissingMembershipError();
    };
}
