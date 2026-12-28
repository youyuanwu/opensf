module;

#include <memory>
using std::make_unique;
#include "Common/AssertWF.h"
#include "Common/TraceEventContext.h"
#include "Common/FabricSerializer.h"
#include <security.h>
#include <schannel.h>
#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/CommonEventSource.h"
#include "Common/CryptoUtility.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/FabricNodeConfig.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/ScopedHeap.h"
#include "Common/Sid.h"
#include "Common/SecurityConfig.h"
#include "Common/X509PubKey.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/Claim.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "ServiceModel/transport/ComSecurityCredentialsResult.h"
#include "ServiceModel/transport/ClaimsRetrievalMetadata.h"
#include "ServiceModel/AccessControl/ResourceType.h"
#include "ServiceModel/AccessControl/ResourceIdentifier.h"
#include "ServiceModel/AccessControl/SecurityPrincipal.h"
#include "ServiceModel/AccessControl/FabricAcl.h"

export module opensf.servicemodel.security;

template void Common::TraceEventWriter<uint16, Common::StringLiteral>::operator()(
    uint16 const &, Common::StringLiteral const &) const;
template void Common::TraceEvent::AddField<uint32>(std::string const &);
template std::multimap<std::wstring, std::wstring, Common::IsLessCaseInsensitiveComparer<std::wstring>>::~multimap();
template bool std::function<bool(bool)>::operator()(bool) const;
template std::function<bool(bool)> & std::function<bool(bool)>::operator=(std::function<bool(bool)> const &);
template Common::ComPointer<IFabricConfigurationPackage2>::ComPointer(
    Common::ComPointer<IFabricConfigurationPackage2> const &) noexcept;
template IFabricSecurityCredentialsResult *
    Common::ComPointer<IFabricSecurityCredentialsResult>::DetachNoRelease() noexcept;
template Common::ComPointer<IFabricSecurityCredentialsResult>
    Common::make_com<Transport::ComSecurityCredentialsResult, IFabricSecurityCredentialsResult>(
        Transport::SecuritySettings &);

export using ::IFabricSecurityCredentialsResult;
export using ::IID_IFabricConfigurationPackage2;
export using ::PCCERT_CONTEXT;
export using ::CERT_ALT_NAME_ENTRY;

export namespace opensf::abi
{
    inline constexpr auto DnsAltName = CERT_ALT_NAME_DNS_NAME;
}

export namespace Common
{
    using ::Common::BufferedSid;
    using ::Common::CertContextUPtr;
    using ::Common::CommonEventSource;
    using ::Common::CryptoUtility;
    using ::Common::FabricNodeConfig;
    using ::Common::FabricNodeConfigSPtr;
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::SecureString;
    using ::Common::SecurityConfig;
    using ::Common::Sid;
    using ::Common::StringMap;
    using ::Common::Thumbprint;
    using ::Common::ThumbprintSet;
    using ::Common::TimeSpan;
    using ::Common::X509Default;
    using ::Common::X509FindValue;
    using ::Common::X509IdentitySet;
    using ::Common::X509PubKey;

    namespace X509FindType
    {
        using ::Common::X509FindType::Enum;
        using ::Common::X509FindType::FindByThumbprint;
        using ::Common::X509FindType::ToPublic;
    }

    namespace X509StoreLocation
    {
        using ::Common::X509StoreLocation::Enum;
        using ::Common::X509StoreLocation::CurrentUser;
        using ::Common::X509StoreLocation::LocalMachine;
        using ::Common::X509StoreLocation::FromPublic;
        using ::Common::X509StoreLocation::ToPublic;
        using ::Common::X509StoreLocation::Parse;
        using ::Common::X509StoreLocation::WriteToTextWriter;
    }
}

export namespace ServiceModel
{
    using ::ServiceModel::Claim;
}

export namespace Transport
{
    using ::Transport::ClaimsRetrievalMetadata;
    using ::Transport::ClaimsRetrievalMetadataSPtr;
    using ::Transport::ComSecurityCredentialsResult;
    using ::Transport::SecuritySettings;

    namespace SecurityProvider
    {
        using ::Transport::SecurityProvider::Enum;
        using enum ::Transport::SecurityProvider::Enum;
        using ::Transport::SecurityProvider::Trace;
        using ::Transport::SecurityProvider::IsWindowsProvider;
        using ::Transport::SecurityProvider::FromCredentialType;
        using ::Transport::SecurityProvider::FromPublic;
        using ::Transport::SecurityProvider::ToPublic;
        using ::Transport::SecurityProvider::WriteToTextWriter;
        using ::Transport::SecurityProvider::WriteMaskToTextWriter;
        using ::Transport::SecurityProvider::EnumToMask;
        using ::Transport::SecurityProvider::EnumsToMask;
        using ::Transport::SecurityProvider::MaskToEnums;
        using ::Transport::SecurityProvider::GetSspiProviderName;

        inline wchar_t NegotiateName[] = NEGOSSP_NAME;
        inline wchar_t KerberosName[] = MICROSOFT_KERBEROS_NAME;
        inline wchar_t SchannelName[] = UNISP_NAME;

        inline void RequireSsl(Enum provider)
        {
            KInvariant(provider == Ssl);
        }
    }
}

export namespace AccessControl
{
    using TokenHandle = ::HANDLE;
    using SidPointer = ::PSID;
    using ::AccessControl::FabricAce;
    using ::AccessControl::FabricAcl;
    using ::AccessControl::ResourceIdentifier;
    using ::AccessControl::ResourceIdentifierApplication;
    using ::AccessControl::ResourceIdentifierApplicationType;
    using ::AccessControl::ResourceIdentifierName;
    using ::AccessControl::ResourceIdentifierPathInImageStore;
    using ::AccessControl::ResourceIdentifierService;
    using ::AccessControl::SecurityPrincipal;
    using ::AccessControl::SecurityPrincipalClaim;
    using ::AccessControl::SecurityPrincipalWindows;
    using ::AccessControl::SecurityPrincipalX509;

    namespace FabricAceType
    {
        using ::AccessControl::FabricAceType::Enum;
        using enum ::AccessControl::FabricAceType::Enum;
        using ::AccessControl::FabricAceType::Trace;
        using ::AccessControl::FabricAceType::IsValid;
        using ::AccessControl::FabricAceType::WriteToTextWriter;
    }

    namespace SecurityPrincipalType
    {
        using ::AccessControl::SecurityPrincipalType::Enum;
        using enum ::AccessControl::SecurityPrincipalType::Enum;
        using ::AccessControl::SecurityPrincipalType::Trace;
        using ::AccessControl::SecurityPrincipalType::IsValid;
        using ::AccessControl::SecurityPrincipalType::WriteToTextWriter;
    }
}

export namespace Transport::ProtectionLevel
{
    using ::Transport::ProtectionLevel::Enum;
    using enum ::Transport::ProtectionLevel::Enum;
    using ::Transport::ProtectionLevel::Parse;
    using ::Transport::ProtectionLevel::FromPublic;
    using ::Transport::ProtectionLevel::ToPublic;
    using ::Transport::ProtectionLevel::WriteToTextWriter;
}

export namespace Transport::RoleMask
{
    using ::Transport::RoleMask::Enum;
    using enum ::Transport::RoleMask::Enum;
    using ::Transport::RoleMask::WriteToTextWriter;
    using ::Transport::RoleMask::TryParse;
    using ::Transport::RoleMask::EnumToString;
}

export namespace AccessControl::ResourceType
{
    using ::AccessControl::ResourceType::Enum;
    using enum ::AccessControl::ResourceType::Enum;
    using ::AccessControl::ResourceType::IsValid;
    using ::AccessControl::ResourceType::WriteToTextWriter;
    using ::AccessControl::ResourceType::Trace;
}
