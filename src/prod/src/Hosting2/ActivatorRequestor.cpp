// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimeSpan.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricConstants.h"
#include "Common/Global.h"
#include "Common/StringUtility.h"
#include "Common/TraceTaskCodes.h"
#include "Hosting2/Constants.h"
#if defined(PLATFORM_UNIX)
#include <pwd.h>
#endif

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.hosting.accounts;
import opensf.hosting.config;
import opensf.hosting.principals;
import opensf.hosting.process;

using namespace Common;
using namespace Hosting2;

StringLiteral const TraceSource("ActivatorRequestor");

ActivatorRequestor::ActivatorRequestor(
    ProcessActivationManagerHolder const & activatorHolder,
    FabricHostClientProcessTerminationCallback const & terminationCallback,
    ActivatorRequestorType::Enum requestorType,
    std::wstring const & requestorId,
    std::wstring const & callbackAddress,
    std::uint32_t processId,
    std::int32_t obtainToken,
    std::uint64_t nodeInstanceId)
    : activatorHolder_(activatorHolder)
    , terminationCallback_(terminationCallback)
    , requestorType_(requestorType)
    , requestorId_(requestorId)
    , callbackAddress_(callbackAddress)
    , processId_(processId)
    , obtainToken_(obtainToken)
    , processMonitor_()
    , accessTokenRestricted_()
    , accessTokenUnrestricted_()
    , nodeInstanceId_(nodeInstanceId)
{
}

ActivatorRequestor::~ActivatorRequestor()
{
}

ErrorCode ActivatorRequestor::GetDefaultSecurityUser(/* [out] */ SecurityUserSPtr & secUser, bool isWinFabAdminGroupMember)
{
    AccessTokenSPtr accessToken;
    if (isWinFabAdminGroupMember)
    {
        accessToken = accessTokenUnrestricted_;
    }
    else
    {
        accessToken = accessTokenRestricted_;
    }

    if(accessToken)
    {
#if !defined(PLATFORM_UNIX)
        AccessTokenSPtr dupToken;
        auto error = accessToken->DuplicateToken(TOKEN_ALL_ACCESS, dupToken);
        if(!error.IsSuccess())
        {
            return error;
        }
        SecurityUserSPtr tokenUser = std::make_shared<TokenSecurityAccount>(std::move(dupToken));
        secUser = std::move(tokenUser);
#else
        ServiceModel::SecurityPrincipalAccountType::Enum runasAccountType = ServiceModel::SecurityPrincipalAccountType::LocalUser;
        std::vector<std::wstring> runasGroupMembership;
        if (isWinFabAdminGroupMember)
        {
            runasGroupMembership.push_back(FabricConstants::WindowsFabricAdministratorsGroupName);
        }
        uid_t uid = accessToken->Uid;
        struct passwd *pw = getpwuid(uid);
        std::wstring runasAccount;
        StringUtility::Utf8ToUtf16(pw->pw_name, runasAccount);

        secUser = SecurityUser::CreateSecurityUser(
                L"",
                runasAccount,
                runasAccount,
                L"",
                false,
                false,
                false,
                ServiceModel::NTLMAuthenticationPolicyDescription(),
                runasAccountType,
                runasGroupMembership);

        secUser->ConfigureAccount();
#endif
    }
    return ErrorCode(ErrorCodeValue::Success);
}

#if defined(PLATFORM_UNIX)
ErrorCode ActivatorRequestor::GetDefaultAppSecurityUser(/* [out] */ SecurityUserSPtr & secUser)
{
    std::vector<std::wstring> runasGroupMembership;
    secUser = SecurityUser::CreateSecurityUser(
            L"",
            Constants::AppRunAsAccount,
            Constants::AppRunAsAccount,
            L"",
            false,
            false,
            false,
            ServiceModel::NTLMAuthenticationPolicyDescription(),
            ServiceModel::SecurityPrincipalAccountType::LocalUser,
            runasGroupMembership);

    secUser->ConfigureAccount();
    return ErrorCode(ErrorCodeValue::Success);
}
#endif

ErrorCode ActivatorRequestor::OnOpen()
{
    HandleUPtr appHostProcessHandle;
    auto err = OpenProcessForWait(processId_, appHostProcessHandle, obtainToken_ != 0);
    if(!err.IsSuccess())
    {
        WriteWarning(
            TraceSource,
            "ProcessActivationManager: OpenProcess: ErrorCode={0}, ParentId={1}",
            err,
            processId_);
        return err;
    }

    AccessTokenSPtr requestorTokenRestricted;
    AccessTokenSPtr requestorTokenUnrestricted;
    if(this->obtainToken_)
    {
        err = this->GetRequestorUserToken(appHostProcessHandle, requestorTokenRestricted, requestorTokenUnrestricted);
        if(!err.IsSuccess())
        {
            return err;
        }
    }

    ProcessActivationManager & controller  = ActivationManager;

    auto root = controller.Root.CreateComponentRoot();
    std::uint32_t processId = this->processId_;
    std::wstring requestorId = this->requestorId_;
    std::uint64_t nodeInstanceId = this->nodeInstanceId_;

    auto hostMonitor = ProcessWait::CreateAndStart(
        std::move(*appHostProcessHandle),
        processId,
        [root, callback = terminationCallback_, requestorId, nodeInstanceId](pid_t processId, ErrorCode const & waitResult, std::uint32_t)
        {
            callback(processId, requestorId, waitResult, nodeInstanceId);
        });

    this->accessTokenRestricted_ = std::move(requestorTokenRestricted);
    this->accessTokenUnrestricted_ = std::move(requestorTokenUnrestricted);

    this->processMonitor_ = std::move(hostMonitor);

    if (requestorType_ == ActivatorRequestorType::FabricNode)
    {
        if (HostingConfig::GetConfig().RunAsPolicyEnabled)
        {
            ApplicationPrincipals::CleanupEnvironment(requestorId);
        }

#ifndef SF_PROCESS_ONLY_HOSTING
        //cleanup port acls from previous process if needed.
        controller.CleanupPortAclsForNode(requestorId_);
#endif
    }

    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode ActivatorRequestor::OnClose()
{
    return ErrorCode(ErrorCodeValue::Success);
}

void ActivatorRequestor::OnAbort()
{
}

ErrorCode ActivatorRequestor::GetRequestorUserToken(
    HandleUPtr const & appHostProcessHandle,
    /* [out] */ AccessTokenSPtr & requestorTokenRestricted,
    /* [out] */ AccessTokenSPtr & requestorTokenUnrestricted)
{
    if(this->obtainToken_)
    {
        auto err = EnsureRequestorPrivilege();
        if(!err.IsSuccess())
        {
            WriteWarning(
                TraceSource,
                "Ensure privilege check failed. ErrorCode={0}",
                err);
            return err;
        }
        err = CreateRequestorToken(*appHostProcessHandle, requestorTokenUnrestricted);
        if(!err.IsSuccess())
        {
            WriteWarning(
                TraceSource,
                "ActivatorRequestor: Failed to retrieve process token: ErrorCode={0}, RequestorId={1}",
                err,
                requestorId_);
            return err;
        }

#if !defined(PLATFORM_UNIX)
        SidSPtr fabAdminSid;
        err = BufferedSid::CreateSPtr(FabricConstants::WindowsFabricAdministratorsGroupName, fabAdminSid);
        if(!err.IsSuccess())
        {
            WriteWarning(
                TraceSource,
                "ActivatorRequestor: Failed to retrieve Sid for FabricAdministratorsGroup: ErrorCode={0}",
                err);
            return err;
        }

        err = requestorTokenUnrestricted->CreateRestrictedToken(fabAdminSid->PSid, requestorTokenRestricted);
        if(!err.IsSuccess())
        {
            WriteWarning(
                TraceSource,
                "ActivatorRequestor: Failed to duplicate process token: ErrorCode={0}, RequestorId={1}",
                err,
                requestorId_);
            return err;
        }
#else
        //on Linux these two are the same
        requestorTokenRestricted = requestorTokenUnrestricted;
#endif
    }
    return ErrorCode(ErrorCodeValue::Success);
}
