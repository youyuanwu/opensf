// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <cstdint>
#include "Hosting2/DeploymentTypes.h"
#include "Hosting2/SecurityUserTypes.h"
#include "Hosting2/BuiltinServiceAccount.h"
#include "Hosting2/DomainUser.h"
#include "Hosting2/SecurityGroup.h"
#if DBG
#include "Hosting2/HostingConfig.h"
#endif

export module opensf.hosting.accounts;
import std;
import opensf.win32.security;

export namespace Common
{
    using ::Common::AccessToken;
    using ::Common::AccessTokenSPtr;
    using ::Common::AccountHelper;
    using ::Common::BufferedSid;
    using ::Common::CryptoUtility;
    using ::Common::SecureString;
    using ::Common::SecurityPrincipalHelper;
    using ::Common::Sid;
}

export namespace ServiceModel
{
    using ::ServiceModel::NTLMAuthenticationPolicyDescription;
    using ::ServiceModel::SecurityGroupDescription;
    using ::ServiceModel::SecurityUserDescription;
}

export namespace ServiceModel::SecurityPrincipalAccountType
{
    using ::ServiceModel::SecurityPrincipalAccountType::Enum;
    using enum ::ServiceModel::SecurityPrincipalAccountType::Enum;
}

#if DBG
namespace Hosting2
{
    // LocalUser reads this configuration only in debug builds.
    using ::Hosting2::HostingConfig;
}
#endif

export namespace Hosting2
{
    using ::Hosting2::BuiltinServiceAccount;
    using ::Hosting2::DomainUser;
    using ::Hosting2::SecurityGroup;
    using ::Hosting2::SecurityUser;
    using ::Hosting2::SecurityUserSPtr;
    using SidPointer = ::PSID;

    inline Common::ErrorCode EnsureRequestorPrivilege()
    {
        return Common::SecurityUtility::EnsurePrivilege(opensf::win32::DebugPrivilege);
    }

    inline Common::ErrorCode CreateRequestorToken(Common::Handle const & process, Common::AccessTokenSPtr & token)
    {
        return Common::AccessToken::CreateProcessToken(process.Value, opensf::win32::ReadControl | opensf::win32::WriteDac | opensf::win32::TokenDuplicate, token);
    }

    inline Common::ErrorCode CreateBuiltinSid(
        ServiceModel::SecurityPrincipalAccountType::Enum accountType, Common::SidSPtr & sid)
    {
        auto type = WinNetworkServiceSid;
        if (accountType == ServiceModel::SecurityPrincipalAccountType::LocalService)
            type = WinLocalServiceSid;
        else if (accountType == ServiceModel::SecurityPrincipalAccountType::LocalSystem)
            type = WinLocalSystemSid;
        return Common::BufferedSid::CreateSPtr(type, sid);
    }

    inline Common::ErrorCode CreateLocalSid(Common::SidSPtr & sid)
    {
        return Common::BufferedSid::CreateSPtr(WinLocalSid, sid);
    }

    class LocalUser : public ISecurityPrincipal, public SecurityUser
    {
        DENY_COPY(LocalUser)

    public:
        LocalUser(
            std::wstring const& applicationId,
            ServiceModel::SecurityUserDescription const & userDescription);
        LocalUser(
             std::wstring const & applicationId,
            std::wstring const & name,
            std::wstring const & accountName,
            std::wstring const & password,
            bool isPasswordEncrypted,
            bool loadProfile,
            bool performInteractiveLogon,
            ServiceModel::NTLMAuthenticationPolicyDescription const & ntlmAuthenticationPolicy,
            std::vector<std::wstring> parentApplicationGroups,
            std::vector<std::wstring> parentSystemGroups);

        virtual ~LocalUser();

        __declspec(property(get=get_AccountName)) std::wstring const & AccountName;
        virtual std::wstring const & get_AccountName()
        {
            ASSERT_IF(accountName_.empty(), "SecurityUser.AccountName called without calling CreateAccount() or LoadAccount()");
            return this->accountName_;
        }

        __declspec(property(get = get_NTLMAuthenticationPolicy)) ServiceModel::NTLMAuthenticationPolicyDescription const & NTLMAuthenticationPolicy;
        virtual ServiceModel::NTLMAuthenticationPolicyDescription const & get_NTLMAuthenticationPolicy() { return this->ntlmAuthenticationDesc_; }

        // Creates new account with specified name. Returns an error if account with same name already exists
        virtual Common::ErrorCode CreateAccountwithName(std::wstring const& accountName, std::wstring const& comment);
        // Creates new account with a random name.
        virtual Common::ErrorCode CreateAccountwithRandomName(std::wstring const& comment);
        // Deletes existing account. Fails with NotFound if account not found
        virtual Common::ErrorCode DeleteAccount();

        // Loads an already existing account. Will fail if account not found
        virtual Common::ErrorCode LoadAccount(std::wstring const& accountName);
        // Only Unloads an account. No deletion
        virtual void UnloadAccount();

        virtual Common::ErrorCode CreateLogonToken(/* [out] */ Common::AccessTokenSPtr & userToken);

    private:
        static Common::GlobalWString PasswordPrefix;
        static Common::GlobalWString AccountNamePrefix;
        static std::uint32_t const RandomDigitsInPassword;
        static int const RandomAccountNameLength;

        Common::ErrorCode GeneratePasswordForNTLMAuthenticatedUser(
            std::wstring const & accountName,
            ServiceModel::NTLMAuthenticationPolicyDescription const & ntlmAuthenticationPolicy,
            /* [out] */ std::wstring & password);

        static Common::ErrorCode DeleteUserAccount(
            std::wstring const & accountName,
            std::wstring const & stringSid,
            bool ignoreDeleteProfileError);
    };

    class ServiceAccount : public SecurityUser
    {
        DENY_COPY(ServiceAccount)

    public:
        ServiceAccount(
            std::wstring const& applicationId,
            ServiceModel::SecurityUserDescription const & userDescription);
        ServiceAccount(
            std::wstring const & applicationId,
            std::wstring const & name,
            std::wstring const & accountName,
            std::wstring const & password,
            bool isPasswordEncrypted,
            bool loadProfile,
            ServiceModel::SecurityPrincipalAccountType::Enum accountType,
            std::vector<std::wstring> parentApplicationGroups,
            std::vector<std::wstring> parentSystemGroups);

        virtual ~ServiceAccount();

        virtual Common::ErrorCode LoadAccount(std::wstring const& accountName);
        virtual Common::ErrorCode CreateLogonToken(/* [out] */ Common::AccessTokenSPtr & userToken);

    private:

        static constexpr auto ManagedAccountPassword = opensf::abi::ServiceAccountPassword;

        std::wstring domain_;
        std::wstring serviceAccountName_;

    };

    class TokenSecurityAccount : public SecurityUser
    {
        DENY_COPY(TokenSecurityAccount)

    public:
        TokenSecurityAccount(Common::AccessTokenSPtr);
        virtual ~TokenSecurityAccount();

        virtual Common::ErrorCode LoadAccount(std::wstring const& accountName);
        virtual Common::ErrorCode CreateLogonToken(/* [out] */ Common::AccessTokenSPtr & userToken);

    private:
        Common::AccessTokenSPtr accessToken_;
    };
}
