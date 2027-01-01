// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#if defined(PLATFORM_UNIX)
#include <sys/types.h>
struct group;
struct passwd;
#else
#include <windows.h>
#include <aclapi.h>
#include "Common/Dacl.h"
#endif
#include "Common/ErrorCode.h"
#include "Common/NativeHandle.h"
#include "Common/SecurityFwd.h"
#include "Common/X509FindType.h"

namespace Common
{
    class ProcessHandle;
    class TimeSpan;
#if defined(PLATFORM_UNIX)
    class X509Context;
#endif

    struct SecurityUtility
    {
    public:
        using PrincipalPermissions = std::vector<std::pair<SidSPtr, std::uint32_t>>;

        static Common::ErrorCode UpdateFolderAcl(
            Common::SidSPtr const & sid,
            std::wstring const & folderName,
            std::uint32_t const accessMask,
            Common::TimeSpan const timeout);

        static Common::ErrorCode UpdateFolderAcl(
            std::vector<Common::SidSPtr> const & sids,
            std::wstring const & folderName,
            std::uint32_t const accessMask,
            Common::TimeSpan const timeout,
            bool removeInvalidSids = false);

        static Common::ErrorCode UpdateFolderAclWithStampFile(
            std::wstring const & folderName,
            PrincipalPermissions const & principalPermissions,
            bool removeInvalidSids,
            Common::TimeSpan const timeout);

        static Common::ErrorCode UpdateFileAcl(
            std::vector<Common::SidSPtr> const & sids,
            std::wstring const & fileName, 
            std::uint32_t const accessMask,
            Common::TimeSpan const timeout);

        static Common::ErrorCode UpdateProcessAcl(
            ProcessHandle const & processHandle,
            Common::SidSPtr const & sid,
            std::uint32_t accessMask);

		static Common::ErrorCode UpdateProcessAcl(
			NativeHandle const & processHandle,
			Common::SidSPtr const & sid,
			std::uint32_t accessMask);

        static Common::ErrorCode RemoveFolderAcl(
            Common::SidSPtr const & sid,
            std::wstring const & folderName,
            bool const disableInheritence,            
            Common::TimeSpan const timeout);

        static Common::ErrorCode RemoveFileAcl(
            Common::SidSPtr const & sid,
            std::wstring const & folderName,
            bool const disableInheritence,
            Common::TimeSpan const timeout);

        static Common::ErrorCode RemoveInvalidFolderAcls(
            std::wstring const & folderName,
            Common::TimeSpan const timeout);

        static Common::ErrorCode RemoveInvalidFileAcls(
            std::wstring const & fileName,
            Common::TimeSpan const timeout);

        static Common::ErrorCode EnsurePrivilege(
            std::wstring const & privilege);

        static Common::ErrorCode GetCertificatePrivateKeyFile(
            std::wstring const & x509FindValue,
            std::wstring const & x509StoreName,
            X509FindType::Enum findType,
            std::wstring & privateKeyFileName);

        static Common::ErrorCode GetCertificatePrivateKeyFile(
            std::wstring const & x509FindValue,
            std::wstring const & x509StoreName,
            X509FindType::Enum findType,
            std::vector<std::wstring> & privateKeyFileNames);

        static Common::ErrorCode SetCertificateAcls(
            std::wstring const & x509FindValue,
            std::wstring const & x509StoreName,
            X509FindType::Enum findType,
            std::vector<SidSPtr> const & sids,
            std::uint32_t accessMask,
            Common::TimeSpan const & timeout);

        static Common::ErrorCode OverwriteFolderACL(
            std::wstring const & folderName,
            PrincipalPermissions const & principalPermissions,
            bool disableInheritence,
            bool ignoreInheritence, 
            Common::TimeSpan const & timeout);

       static Common::ErrorCode OverwriteFileAcl(
            std::vector<SidSPtr> const & sids,
            std::wstring const & fileName,
            std::uint32_t const accessMask,
            TimeSpan const timeout);

        static Common::ErrorCode UpdateRegistryKeyAcl(
            Common::SidSPtr const & sid,
            std::wstring const & registryKeyName,
            std::uint32_t const accessMask,
            Common::TimeSpan const timeout);

		static Common::ErrorCode GetRegistryKeyAcl(
			Common::SidSPtr const & sid,
			std::wstring const & registryKeyName,
			std::uint32_t & accessMask);

        static Common::ErrorCode UpdateServiceAcl(
            Common::SidSPtr const & sid,
            std::wstring const & serviceName,
            std::uint32_t const accessMask,
            Common::TimeSpan const timeout);

        static Common::ErrorCode ContainsACE(
            std::wstring const & folderName,
            Common::SidSPtr const & sid,
            std::uint32_t accessMask,
            bool & containsAce);

        static Common::ErrorCode CheckACE(
            std::wstring const & folderName,
            PrincipalPermissions const & principalPermissions,
            PrincipalPermissions & nonExistentPrincipalPermissions);

        static Common::ErrorCode IsCurrentUserAdmin(bool & isAdminUser);

#ifdef PLATFORM_UNIX
        static int GetPwByUid(uid_t uid, passwd & pwd);
        static int GetGrByGid(gid_t gid, group & grp);
        static Common::ErrorCode SetCertificateAcls(
            X509Context & certContextUPtr,
			std::vector<std::string> const & userNames,
            std::vector<SidSPtr> const & sids,
            std::uint32_t accessMask,
            TimeSpan const & timeout);
        static Common::ErrorCode InstallCoreFxCertificate(
			std::wstring const & userName,
            std::wstring const & x509FindValue,
            std::wstring const & x509StoreName,
            X509FindType::Enum findType);
		static Common::ErrorCode SetCertificateAcls(
			std::wstring const & x509FindValue,
			std::wstring const & x509StoreName,
			X509FindType::Enum findType,
			std::vector<std::string> const & userNames, //List of usernames to acl certificates in there corefx directory
			std::vector<SidSPtr> const & sids,
			std::uint32_t accessMask,
			Common::TimeSpan const & timeout);
#endif

    private:

#ifndef PLATFORM_UNIX
        static Common::ErrorCode UpdateAcl(
            SE_OBJECT_TYPE const objectType, 
            std::wstring const & resourceName, 
            PrincipalPermissions const & principalPermissions,
            Common::TimeSpan const timeout,
            bool callerHoldsLock = false,
            std::wstring const & lockFile = L"",
            bool removeInvalidSids = false,
            bool overwriteAcl = false);

        static Common::ErrorCode UpdateAcl(
            SE_OBJECT_TYPE const objectType,
            std::wstring const & resourceName,
            std::vector<Dacl::ACEInfo> additionalACEs,
            bool removeInvalidSids = false);

       static Common::ErrorCode OverwriteAcl(
            SE_OBJECT_TYPE const objectType,
            std::wstring const & objectName,
            std::vector<Dacl::ACEInfo> additionalACEs);

       static Common::ErrorCode SetPrivateKeyFileAcls(
           std::wstring const & privateKeyFile,
           std::vector<SidSPtr> const & sids,
           std::uint32_t accessMask,
           TimeSpan const & timeout);
#endif

        static Common::ErrorCode RemoveAcl(std::wstring const & resourceName, std::vector<Common::SidSPtr> const & removeACLsOn, bool const disableInheritence);
        static Common::ErrorCode RemoveInvalidAcl(std::wstring const & resourceName);
        static Common::ErrorCode IsDACLProtected(std::wstring const & resourceName, bool & isProtected);
        static Common::ErrorCode WriteACLStampFile(std::wstring const & fileLocation);
        static std::wstring const DaclLockFileName;
        static std::wstring const DaclStampFileName;
    };
}
