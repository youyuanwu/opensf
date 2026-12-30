// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include <vector>
#if defined(PLATFORM_UNIX)
import opensf.win32.scalars;
import opensf.win32.security;
#else
#include <windows.h>
#endif
#include "Common/ByteBufferTypes.h"
#include "Common/ErrorCode.h"
#include "Common/SecurityFwd.h"
#include "Common/macro.h"

namespace Common
{
    class Sid
    {
        DENY_COPY(Sid)

    protected:
        Sid(PSID const pSid);

    public:
        virtual ~Sid();

        __declspec(property(get=get_PSID)) PSID const PSid;
        PSID const get_PSID() const { return pSid_; }

        SID_IDENTIFIER_AUTHORITY GetAuthority() const;
        UCHAR GetSubAuthorityCount() const;
        DWORD GetSubAuthority(DWORD subAuthority) const;
        Common::ErrorCode GetAllowDacl(std::wstring & allowDacl) const;
        Common::ErrorCode ToString(std::wstring & stringSid) const;

        bool IsLocalSystem() const;
        bool IsNetworkService() const;
        bool IsAnonymous() const;

        static bool IsValid(PSID pSid);
        static Common::ErrorCode LookupAccount(PSID pSid, std::wstring & domainName, std::wstring & userName);
        static Common::ErrorCode ToString(PSID pSid, std::wstring & stringSid);

    private:
        PSID const pSid_;
    };

    class BufferedSid : public Sid
    {
        DENY_COPY(BufferedSid)

    public:
        BufferedSid(Common::ByteBuffer && buffer);
        virtual ~BufferedSid();

        static Common::ErrorCode CreateUPtr(PSID pSid, SidUPtr & sid);
        static Common::ErrorCode CreateSPtr(PSID pSid, SidSPtr & sid);

        static Common::ErrorCode CreateUPtrFromStringSid(std::wstring const & stringSid, SidUPtr & sid);
        static Common::ErrorCode CreateSPtrFromStringSid(std::wstring const & stringSid, SidSPtr & sid);

        static Common::ErrorCode CreateUPtr(std::wstring const & accountName, SidUPtr & sid);
        static Common::ErrorCode CreateSPtr(std::wstring const & accountName, SidSPtr & sid);

#if defined(PLATFORM_UNIX)
        static Common::ErrorCode CreateGroupSPtr(std::wstring const & accountName, SidSPtr & sid);
#endif

        static Common::ErrorCode CreateUPtr(WELL_KNOWN_SID_TYPE wellKnownSid, SidUPtr & sid);
        static Common::ErrorCode CreateSPtr(WELL_KNOWN_SID_TYPE wellKnownSid, SidSPtr & sid);
        
        static Common::ErrorCode CreateUPtr(SID_IDENTIFIER_AUTHORITY const & identifierAuthority, std::vector<DWORD> const & subAuthority, SidUPtr & sid);
        static Common::ErrorCode CreateSPtr(SID_IDENTIFIER_AUTHORITY const & identifierAuthority, std::vector<DWORD> const & subAuthority, SidSPtr & sid);

        static Common::ErrorCode GetCurrentUserSid(SidUPtr & sid);

        static Common::ErrorCode Create(std::wstring const & accountName, Common::ByteBuffer & buffer);

    private:
        static Common::ErrorCode Create(PSID pSid, Common::ByteBuffer & buffer);
        static Common::ErrorCode Create(WELL_KNOWN_SID_TYPE wellKnownSid,  Common::ByteBuffer & buffer);
        static Common::ErrorCode Create(SID_IDENTIFIER_AUTHORITY const & identifierAuthority, std::vector<DWORD> const & subAuthority,  Common::ByteBuffer & buffer);

        static PSID GetPSID(Common::ByteBuffer const & buffer);

    private:
        Common::ByteBuffer const buffer_;
    };
}
