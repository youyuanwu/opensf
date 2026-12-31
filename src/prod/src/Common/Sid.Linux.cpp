// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Sid.h"
#include <cerrno>
#include <cstring>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ByteBuffer.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/StringLiteral.h"
#include "Common/TraceTaskCodes.h"
#include "Common/Utility.h"
#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>
#include <grp.h>

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

StringLiteral TraceType_Sid = "Sid";

Sid::Sid(PSID const pSid)
    : pSid_(pSid)
{
    ASSERT_IFNOT(IsValid(pSid_), "The SID must be valid.");
}

Sid::~Sid()
{
}

bool Sid::IsLocalSystem() const
{
    return ((PLSID)pSid_)->SubAuthority[opensf::win32::UserIdIndex] == 0;
}

bool Sid::IsNetworkService() const
{
    return false;
}

bool Sid::IsAnonymous() const
{
    return false;
}

SID_IDENTIFIER_AUTHORITY Sid::GetAuthority() const
{
    return ((PLSID)(pSid_))->IdentifierAuthority;
}

UCHAR Sid::GetSubAuthorityCount() const
{
    return opensf::win32::SubAuthorityCount;
}

DWORD Sid::GetSubAuthority(DWORD subAuthority) const
{
    return ((PLSID)pSid_)->SubAuthority[subAuthority];
}

ErrorCode Sid::ToString(/* [out] */ std::wstring & stringSid) const
{
    return ToString(pSid_, stringSid);
}

ErrorCode Sid::GetAllowDacl(/* [out] */ std::wstring & allowDacl) const
{
    std::wstring stringSid;
    auto error = ToString(stringSid);
    if (!error.IsSuccess()) { return error; }

    std::wstringstream sddlstream;
    sddlstream << L"D:(A;;GX;;;" << stringSid << L")";
    allowDacl = sddlstream.str();

    return ErrorCode(ErrorCodeValue::Success);
}

bool Sid::IsValid(PSID pSid)
{
    if (pSid == NULL) { return false; }

    PLSID plSID = (PLSID)pSid;
    return (plSID->Revision == opensf::win32::SidRevision);
}

ErrorCode Sid::LookupAccount(PSID pSid, /* [out] */ std::wstring & domainName, /* [out] */ std::wstring & userName)
{
    ErrorCode err = ErrorCodeValue::InvalidArgument;

    if(!pSid) return err;

    uid_t uid = ((PLSID)pSid)->SubAuthority[1];
    struct passwd *pw = getpwuid(uid);
    if(pw)
    {
        std::string domainNameA = ".", userNameA = pw->pw_name;
        StringUtility::Utf8ToUtf16(domainNameA, domainName);
        StringUtility::Utf8ToUtf16(userNameA, userName);
        err = ErrorCodeValue::Success;
    }
    return err;
}

ErrorCode Sid::ToString(PSID pSid, /* [out] */ std::wstring & stringSid)
{
    PLSID plSid = (PLSID)pSid;
    stringSid = wformatString("S-{0}-{1}-{2}-{3}",
                        plSid->Revision,
                        plSid->IdentifierAuthority.Value[5],
                        plSid->SubAuthority[opensf::win32::DomainIndex],
                        plSid->SubAuthority[opensf::win32::UserIdIndex]);
    return ErrorCode(ErrorCodeValue::Success);
}


BufferedSid::BufferedSid(ByteBuffer && buffer)
    : Sid(GetPSID(buffer)),
    buffer_(std::move(buffer))
{
}

BufferedSid::~BufferedSid()
{
}

ErrorCode BufferedSid::CreateUPtr(/* [in] */ PSID pSid, /* [out] */ SidUPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(pSid, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_unique<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateSPtr(/* [in] */ PSID pSid, /* [out] */ SidSPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(pSid, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_shared<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateGroupSPtr(std::wstring const & accountName, /* [out] */ SidSPtr & sid)
{
    ByteBuffer sidbuf;
    sidbuf.resize(opensf::win32::MaxSidSize, 0);
    PLSID plSid = (PLSID)GetPSID(sidbuf);

    std::string accountNameA;
    StringUtility::Utf16ToUtf8(accountName, accountNameA);
    long buflen = 16384; // large enough
    std::unique_ptr<char[]> buf(new char[buflen]);
    struct group grbuf, *grbufp;
    auto result = getgrnam_r(accountNameA.c_str(), &grbuf, buf.get(), buflen, &grbufp);
    if (result == 0 && grbufp) {
        gid_t gid = grbuf.gr_gid;
        plSid->Revision = opensf::win32::SidRevision;
        plSid->SubAuthorityCount = 2;
        plSid->IdentifierAuthority = opensf::win32::LocalAuthority;
        plSid->SubAuthority[0] = opensf::win32::GroupDomainId;
        plSid->SubAuthority[1] = gid;

        sid = std::make_shared<BufferedSid>(std::move(sidbuf));
        return ErrorCodeValue::Success;
    }
    TraceError(
        TraceTaskCodes::Common,
        TraceType_Sid,
        "CreateGroupSPtr failed. getgrnam_r result={0}. buflen: {1}. account: {2}",
        result, buflen, accountNameA);

    return ErrorCodeValue::NotFound;
}

ErrorCode BufferedSid::CreateUPtrFromStringSid(std::wstring const & stringSid, /* [out] */ SidUPtr & sid)
{
    PSID pSid = NULL;
    try
    {
        std::vector<std::wstring> tokens;
        StringUtility::Split<std::wstring>(stringSid, tokens, L"-");
        int uid;
        if(StringUtility::TryFromWString<int>(tokens.back(), uid))
        {
            // TODO: memory reclamation..
            pSid = new LSID {opensf::win32::SidRevision, 2, opensf::win32::LocalAuthority, {opensf::win32::UserDomainId, uid}};
            auto error = BufferedSid::CreateUPtr(pSid, sid);
            delete pSid; pSid = NULL;
            return error;
        }
        else
        {
            return ErrorCode::TraceReturn(
                ErrorCode::FromWin32Error(),
                TraceTaskCodes::Common,
                TraceType_Sid,
                "ConvertStringSidToSid"); 
        }
    }
    catch(...)
    {
        if (pSid != NULL) { delete pSid; }
        throw;
    }
}

ErrorCode BufferedSid::CreateSPtrFromStringSid(std::wstring const & stringSid, /* [out] */ SidSPtr & sid)
{
    PSID pSid = NULL;
    try
    {
        std::vector<std::wstring> tokens;
        StringUtility::Split<std::wstring>(stringSid, tokens, L"-");
        int utype, uid;
        if(StringUtility::TryFromWString<int>(tokens[tokens.size()-2], utype)
           && StringUtility::TryFromWString<int>(tokens[tokens.size()-1], uid))
        {
            pSid = new LSID {opensf::win32::SidRevision, 2, opensf::win32::LocalAuthority, {utype, uid}};
            auto error = BufferedSid::CreateSPtr(pSid, sid);
            delete pSid; pSid = NULL;

            return ErrorCodeValue::Success;
        }
        else
        {
            return ErrorCode::TraceReturn(
                ErrorCode::FromWin32Error(),
                TraceTaskCodes::Common,
                TraceType_Sid,
                "ConvertStringSidToSid"); 
        }
    }
    catch(...)
    {
        if (pSid != NULL) { delete pSid; }
        throw;
    }
}

ErrorCode BufferedSid::CreateUPtr(std::wstring const & accountName, /* [out] */ SidUPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(accountName, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_unique<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateSPtr(std::wstring const & accountName, /* [out] */ SidSPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(accountName, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_shared<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateUPtr(WELL_KNOWN_SID_TYPE wellKnownSid, /* [out] */ SidUPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(wellKnownSid, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_unique<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateSPtr(WELL_KNOWN_SID_TYPE wellKnownSid, /* [out] */ SidSPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(wellKnownSid, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_shared<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateUPtr(SID_IDENTIFIER_AUTHORITY const & identifierAuthority, std::vector<DWORD> const & subAuthority, /* [out] */ SidUPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(identifierAuthority, subAuthority, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_unique<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::CreateSPtr(SID_IDENTIFIER_AUTHORITY const & identifierAuthority, std::vector<DWORD> const & subAuthority, /* [out] */ SidSPtr & sid)
{
    ByteBuffer buffer;
    auto error = Create(identifierAuthority, subAuthority, buffer);
    if (!error.IsSuccess()) { return error; }

    sid = std::make_shared<BufferedSid>(std::move(buffer));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::Create(/* [in] */ PSID pSid, /* [in][out] */ ByteBuffer & buffer)
{
    ASSERT_IFNOT(Sid::IsValid(pSid), "The specified Sid must be valid.");

    PLSID lpSid = (PLSID)pSid;
    UINT sidLength = sizeof(LSID);
    buffer.resize(sidLength, 0);
    PSID pNewSid = GetPSID(buffer);

    memcpy(pNewSid, pSid, sidLength);
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::Create(std::wstring const & accountName,  /* [in][out] */ ByteBuffer & buffer)
{
    ASSERT_IF(accountName.empty(), "Account name cannot be empty"); 

    SID_NAME_USE accountType;
    DWORD sidLength = opensf::win32::MaxSidSize;
    buffer.resize(sidLength, 0);
    PLSID plSid = (PLSID)GetPSID(buffer);

    std::string accountNameA;
    StringUtility::Utf16ToUtf8(accountName, accountNameA);

    long buflen = std::max(sysconf(_SC_GETPW_R_SIZE_MAX), sysconf(_SC_GETGR_R_SIZE_MAX));

    while(true)
    {
        int err = 0;
        std::unique_ptr<char[]> buf(new char[buflen]);
        struct passwd pwbuf, *pwbufp;
        struct group grbuf, *grbufp;
        if (0 == (err = getpwnam_r(accountNameA.c_str(), &pwbuf, buf.get(), buflen, &pwbufp)) && pwbufp) {
            uid_t uid = pwbuf.pw_uid;
            plSid->Revision = opensf::win32::SidRevision;
            plSid->SubAuthorityCount = 2;
            plSid->IdentifierAuthority = opensf::win32::LocalAuthority;
            plSid->SubAuthority[0] = opensf::win32::UserDomainId;
            plSid->SubAuthority[1] = uid;

            return ErrorCodeValue::Success;
        }
        else if (0 == (err = getgrnam_r(accountNameA.substr(0, 32).c_str(), &grbuf, buf.get(), buflen, &grbufp)) && grbufp) {
            gid_t gid = grbuf.gr_gid;
            plSid->Revision = opensf::win32::SidRevision;
            plSid->SubAuthorityCount = 2;
            plSid->IdentifierAuthority = opensf::win32::LocalAuthority;
            plSid->SubAuthority[0] = opensf::win32::GroupDomainId;
            plSid->SubAuthority[1] = gid;

            return ErrorCodeValue::Success;
        }
        if(err == ERANGE)
        {
            buflen *= 2;
            continue;
        }
        else
        {
            return ErrorCodeValue::NotFound;
        }
    }
}

ErrorCode BufferedSid::Create(WELL_KNOWN_SID_TYPE wellKnownSid,  /* [in][out] */ Common::ByteBuffer & buffer)
{
    // The SF Linux identity mapping uses root, group 0 and the sfuser account.
    LSID sid{opensf::win32::SidRevision, 2, opensf::win32::LocalAuthority, {opensf::win32::UserDomainId, 0}};
    switch (wellKnownSid)
    {
    case WinLocalSystemSid:
        break;
    case WinBuiltinAdministratorsSid:
        sid.SubAuthority[0] = opensf::win32::GroupDomainId;
        break;
    case WinNetworkServiceSid:
    case WinAnonymousSid:
    case WinWorldSid:
    {
        std::vector<char> storage(16384);
        passwd entry{}, *user = nullptr;
        int error;
        do
        {
            error = getpwnam_r("sfuser", &entry, storage.data(), storage.size(), &user);
            if (error == ERANGE) storage.resize(storage.size() * 2);
        } while (error == ERANGE || error == EINTR || error == EAGAIN);
        if (error) return ErrorCode::FromErrno(error);
        if (!user) return ErrorCodeValue::NotFound;
        sid.SubAuthority[1] = user->pw_uid;
        break;
    }
    default:
        return ErrorCodeValue::InvalidArgument;
    }
    return Create(&sid, buffer);
}

ErrorCode BufferedSid::Create(SID_IDENTIFIER_AUTHORITY const & identifierAuthority, std::vector<DWORD> const & subAuthority,  /* [in][out] */ ByteBuffer & buffer)
{
    ASSERT_IF(subAuthority.empty(), "SubAuthorities cannot be empty");

    buffer.resize(opensf::win32::MaxSidSize, 0);
    PSID pSid = GetPSID(buffer);

    PLSID plSid = (PLSID)pSid;
    plSid->Revision = opensf::win32::SidRevision;
    plSid->SubAuthorityCount = subAuthority.size();
    for (UINT index = 0; index < subAuthority.size(); index++)
    {
        plSid->SubAuthority[index] = subAuthority[index];
    }
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode BufferedSid::GetCurrentUserSid(/* [out] */ SidUPtr & sid)
{
    uid_t uid = geteuid();
    PSID pSid = new LSID {opensf::win32::SidRevision, 2, opensf::win32::LocalAuthority, {opensf::win32::UserDomainId, uid}};
    return BufferedSid::CreateUPtr(pSid, sid);
}

PSID BufferedSid::GetPSID(ByteBuffer const & buffer)
{
    if (buffer.size() == 0)
    {
        return NULL;
    }
    else
    {
        auto pByte = const_cast<BYTE*>(buffer.data());
        return reinterpret_cast<PSID>(pByte);
    }
}
