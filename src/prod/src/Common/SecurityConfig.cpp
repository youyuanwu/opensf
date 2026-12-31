// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SecurityConfig.h"
#include <stddef.h>
#include "Common/ComponentConfig.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/Win32Types.h"
#include "Common/X509Identity.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

DEFINE_SINGLETON_COMPONENT_CONFIG(SecurityConfig)

static const StringLiteral TraceComponent("SecurityConfig");
static const StringLiteral TraceX509NameMap("X509NameMap");

SecurityConfig::IssuerStoreKeyValueMap SecurityConfig::IssuerStoreKeyValueMap::Parse(StringMap const & entries)
{
    IssuerStoreKeyValueMap result;

    for (auto const & entry : entries)
    {
        std::vector<std::wstring> storeNamesVector;
        StringUtility::Split<std::wstring>(entry.second, storeNamesVector, L",", true);
        std::set<std::wstring, X509IssuerStoreNameIsLess> storeNamesSet(storeNamesVector.begin(), storeNamesVector.end());
        result.Add(entry.first, storeNamesSet);
    }

    return result;
}

void SecurityConfig::IssuerStoreKeyValueMap::WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const
{
    for (auto const & entry : *this)
    {
        bool isFirstStore = true;
        w.Write("('{0}', Store = ", entry.first);
        for (auto const & store : entry.second)
        {
            if (isFirstStore)
            {
                w.Write("{0}", store);
                isFirstStore = false;
            }
            else
            {
                w.Write(",{0}", store);
            }
        }
        w.Write(")");
    }
}

bool SecurityConfig::IssuerStoreKeyValueMap::operator == (IssuerStoreKeyValueMap const & rhs) const
{
    if (this == &rhs)
    {
        return true;
    }

    for (auto const & entry : *this)
    {
        auto iter = rhs.find(entry.first);
        if (iter == rhs.cend())
        {
            return false;
        }

        if (entry.second != iter->second)
        {
            return false;
        }
    }

    for (auto const & entry : rhs)
    {
        auto iter = this->find(entry.first);
        if (iter == this->cend())
        {
            return false;
        }

        if (entry.second != iter->second)
        {
            return false;
        }
    }

    return true;
}

bool SecurityConfig::IssuerStoreKeyValueMap::operator != (IssuerStoreKeyValueMap const & rhs) const
{
    return !(rhs == *this);
}

void SecurityConfig::IssuerStoreKeyValueMap::Add(std::wstring const & name, std::set<std::wstring, X509IssuerStoreNameIsLess> const & issuerStores)
{
    auto iter = find(name);
    if (iter == cend())
    {
        emplace(std::pair<std::wstring, std::set<std::wstring, X509IssuerStoreNameIsLess>>(name, issuerStores));
    }
    else
    {
        iter->second.insert(issuerStores.cbegin(), issuerStores.cend());
    }

}

void SecurityConfig::IssuerStoreKeyValueMap::Add(std::wstring const & name, std::wstring const & issuerStore)
{
    auto iter = find(name);
    if (iter == cend())
    {
        std::set<std::wstring, X509IssuerStoreNameIsLess> issuerStores;
        issuerStores.insert(issuerStore);
        emplace(std::pair<std::wstring, std::set<std::wstring, X509IssuerStoreNameIsLess>>(name, issuerStores));
    }
    else
    {
        iter->second.insert(issuerStore);
    }

    return;
}

void SecurityConfig::IssuerStoreKeyValueMap::AddIssuerEntries(PCFABRIC_X509_ISSUER_NAME x509Issuers, Win32ULong count)
{
    for (std::uint32_t i = 0; i < count; ++i)
    {
        for (std::uint32_t j = 0; j < x509Issuers[i].IssuerStoreCount; ++j)
        {
            if (x509Issuers[i].Name == nullptr)
            {
                Add(L"", x509Issuers[i].IssuerStores[j]);
            }
            else
            {
                Add(x509Issuers[i].Name, x509Issuers[i].IssuerStores[j]);
            }
        }
    }
}

void SecurityConfig::IssuerStoreKeyValueMap::ToPublicApi(Common::ScopedHeap & heap, FABRIC_X509_CREDENTIALS_EX3 & x509Ex3) const
{
    auto remoteCertIssuerArray = heap.AddArray<FABRIC_X509_ISSUER_NAME>(size());
    x509Ex3.RemoteCertIssuerCount = static_cast<Win32ULong>(size());
    int i =0, j = 0;
    for (auto const & entry : *this)
    {
        remoteCertIssuerArray[i].Name = heap.AddString(entry.first, true);
        auto remoteCertIssuerStoresArray = heap.AddArray<wchar_t const *>(entry.second.size());
        j = 0;
        for (auto const & issuerStore : entry.second)
        {
            remoteCertIssuerStoresArray[j++] = heap.AddString(issuerStore);
        }
        remoteCertIssuerArray[i].IssuerStoreCount = static_cast<Win32ULong>(entry.second.size());
        remoteCertIssuerArray[i].IssuerStores = remoteCertIssuerStoresArray.GetRawArray();
        i++;
    }
    x509Ex3.RemoteCertIssuers = remoteCertIssuerArray.GetRawArray();
}

SecurityConfig::X509NameMap::X509NameMap() : parseError_(ErrorCodeValue::Success)
{
}

SecurityConfig::X509NameMap SecurityConfig::X509NameMap::Parse(StringMap const & entries)
{
    X509NameMap result;

    for (auto const & entry : entries)
    {
        X509IdentitySet certIssuers;
        result.parseError_ = certIssuers.SetToThumbprints(entry.second).ReadValue();
        if (result.parseError_ != ErrorCodeValue::Success) return result;

        result.emplace(std::pair<std::wstring, X509IdentitySet>(entry.first, std::move(certIssuers)));
    }

    return result;
}

ErrorCode SecurityConfig::X509NameMap::AddNames(PCFABRIC_X509_NAME x509Names, Win32ULong count)
{
    for (std::uint32_t i = 0; i < count; ++i)
    {
        if (x509Names[i].Name == nullptr)
            return parseError_ = ErrorCodeValue::InvalidX509NameList;

        std::wstring name(x509Names[i].Name);
        if (name.empty())
            return parseError_ = ErrorCodeValue::InvalidX509NameList;

        if (StringUtility::StartsWith<std::wstring>(name, L" ") || StringUtility::EndsWith<std::wstring>(name, L" "))
        {
            Trace.WriteWarning(TraceX509NameMap, "X509Name '{0}' has leading/trailing space, probably unintended", name); 
        }

        X509IdentitySet issuers;
        if (x509Names[i].IssuerCertThumbprint)
        {
            auto error = issuers.AddThumbprint(x509Names[i].IssuerCertThumbprint);
            if (!error.IsSuccess())
                return parseError_ = error.ReadValue();
        }

        auto iter = find(x509Names[i].Name);
        if (iter == cend())
        {
            emplace(std::pair<std::wstring, X509IdentitySet>(std::move(name), std::move(issuers)));
            continue;
        }

        // The same name appeared twice, once with an empty issuer list
        if (iter->second.IsEmpty() || issuers.IsEmpty())
            return parseError_ = ErrorCodeValue::InvalidX509NameList;

        iter->second.Add(issuers);
    }

    return parseError_;
}

void SecurityConfig::X509NameMap::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    for (auto const & entry : *this)
    {
        w.Write("('{0}',issuer={1})", entry.first, entry.second);
    }
}

ErrorCode SecurityConfig::X509NameMap::ParseError() const
{
    return parseError_;
}

bool SecurityConfig::X509NameMap::operator == (X509NameMap const & rhs) const
{
    if (this == &rhs) return true;

    for (auto const & entry : *this)
    {
        auto iter = rhs.find(entry.first);
        if (iter == rhs.cend()) return false;

        if (entry.second != iter->second) return false;
    }

    for (auto const & entry : rhs)
    {
        auto iter = this->find(entry.first);
        if (iter == this->cend()) return false;

        if (entry.second != iter->second) return false;
    }

    return true;
}

bool SecurityConfig::X509NameMap::operator != (X509NameMap const & rhs) const
{
    return !(rhs == *this);
}

void SecurityConfig::X509NameMap::Add(std::wstring const & name, X509IdentitySet const & certIssuers, bool overwrite)
{
    if (StringUtility::StartsWith<std::wstring>(name, L" ") || StringUtility::EndsWith<std::wstring>(name, L" "))
    {
        Trace.WriteWarning(TraceX509NameMap, "X509Name '{0}' has leading/trailing space, probably unintended", name); 
    }

    auto iter = find(name);
    if (iter == cend())
    {
        emplace(std::pair<std::wstring, X509IdentitySet>(name, certIssuers));
        return;
    }

    if (overwrite)
    {
        Trace.WriteInfo(TraceX509NameMap, "Overwriting existing X509Name '{0}' with new issuer {1}", name, certIssuers);
        iter->second = certIssuers;
        return;
    }

    if (iter->second.IsEmpty())
    {
        if (certIssuers.IsEmpty())
        {
            Trace.WriteInfo(TraceX509NameMap, "X509Name '{0}' already added, ignoring new addition", name);
            return;
        }

        Trace.WriteWarning(
            TraceX509NameMap,
            "X509Name '{0}' already added without issuer pinning, ignoring new addition with issuer restricted to {1}",
            name,
            certIssuers);

        return;
    }

    if (certIssuers.IsEmpty())
    {
        Trace.WriteWarning(
            TraceX509NameMap,
            "X509Name '{0}' already added with issuer pinned to {1}, new addition without issuer pinning will disable issuer pinning",
            name,
            iter->second);

        iter->second = certIssuers;
        return;
    }

    // merge issuer set
    iter->second.Add(certIssuers);
}

ErrorCode SecurityConfig::X509NameMap::Add(std::wstring const & name, std::wstring const & issuerCertThumbprints)
{
    X509IdentitySet issuers;
    auto error = issuers.SetToThumbprints(issuerCertThumbprints);
    if (!error.IsSuccess()) return error;

    Add(name, issuers);
    return error;
}

void SecurityConfig::X509NameMap::Add(std::wstring const & name, X509Identity::SPtr const & issuerId)
{
    X509IdentitySet issuers;
    issuers.Add(issuerId);
    Add(name, issuers);
}

void SecurityConfig::X509NameMap::Add(X509NameMap const & rhs)
{
    for (auto const & name : rhs)
    {
        Add(name.first, name.second);
    }
}

ErrorCode SecurityConfig::X509NameMap::AddNames(std::wstring const & names, std::wstring const & issuerCertThumbprints)
{
    std::vector<std::wstring> nameList;
    StringUtility::Split<std::wstring>(names, nameList, L",", true);
    ErrorCode error;
    for (auto const & name : nameList)
    {
        error = Add(name, issuerCertThumbprints);
        if (!error.IsSuccess()) return error;
    }

    return error;
}

bool SecurityConfig::X509NameMap::MatchIssuer(
    X509Identity::SPtr const & issuerId1,
    X509Identity::SPtr const & issuerId2,
    X509NameMapBase::const_iterator toMatch)
{
    return
        toMatch->second.IsEmpty() ||
        toMatch->second.Contains(issuerId1) ||
        toMatch->second.Contains(issuerId2);
}

bool SecurityConfig::X509NameMap::MatchIssuer(
    X509Identity::SPtr const & issuerId,
    X509NameMapBase::const_iterator toMatch)
{
    return
        toMatch->second.IsEmpty() ||
        toMatch->second.Contains(issuerId);
}


bool SecurityConfig::X509NameMap::Match(
    std::wstring const & name,
    X509Identity::SPtr const & issuerId,
    X509NameMapBase::const_iterator & matched) const
{
    matched = find(name);
    return (matched != cend()) && MatchIssuer(issuerId, matched);
}

bool SecurityConfig::X509NameMap::Match(
    std::wstring const & name,
    X509Identity::SPtr const & issuerId1,
    X509Identity::SPtr const & issuerId2,
    X509NameMap::const_iterator & matched) const
{
    matched = find(name);
    return (matched != cend()) && MatchIssuer(issuerId1, issuerId2, matched);
}

ErrorCode SecurityConfig::X509NameMap::OverwriteIssuers(X509IdentitySet const & certIssuers)
{
    for (auto & entry : *this)
    {
        Add(entry.first, certIssuers, true);
    }

    return ErrorCodeValue::Success;
}

X509IdentitySet SecurityConfig::X509NameMap::GetAllIssuers() const
{
    X509IdentitySet allIssuers;
    for (auto & entry : *this)
    {
        allIssuers.Add(entry.second);
    }

    return allIssuers;
}

ErrorCode SecurityConfig::X509NameMap::SetDefaultIssuers(X509IdentitySet const & certIssuers)
{
    for (auto & name : *this)
    {
        if (!name.second.IsEmpty())
        {
            // Default issuers cannot be used when some name already has issuers set
            return ErrorCodeValue::InvalidX509NameList;
        }

        name.second = certIssuers;
    }

    return ErrorCodeValue::Success;
}

std::vector<std::pair<std::wstring, std::wstring>> SecurityConfig::X509NameMap::ToVector() const
{
    std::vector<std::pair<std::wstring, std::wstring>> nameList;

    for (auto const & name : *this)
    {
        if (name.second.IsEmpty())
        {
            nameList.emplace_back(std::pair<std::wstring, std::wstring>(name.first, L""));
            continue;
        }

        std::vector<std::wstring> thumbprints = name.second.ToStrings();
        if (thumbprints.empty())
        {
            nameList.emplace_back(std::pair<std::wstring, std::wstring>(name.first, L""));
        }
        else
        {
            for (auto const & thumbprint : thumbprints)
            {
                nameList.emplace_back(std::pair<std::wstring, std::wstring>(name.first, thumbprint));
            }
        }
    }

    return nameList;
}

#define ADD_CONFIG_MAP( ConfigName, ConfigValue ) \
    configs[GetConfig().ConfigName##Entry.Key] = ConfigValue; \

#define ADD_CONFIG_MAP_ENTRY( ConfigName ) \
    ADD_CONFIG_MAP(ConfigName, GetConfig().ConfigName) \

std::map<std::wstring, std::wstring> SecurityConfig::GetDefaultAzureActiveDirectoryConfigurations()
{
    std::map<std::wstring, std::wstring> configs;

    ADD_CONFIG_MAP_ENTRY( AADTenantId )
    ADD_CONFIG_MAP_ENTRY( AADClusterApplication )
    ADD_CONFIG_MAP_ENTRY( AADClientApplication )
    ADD_CONFIG_MAP_ENTRY( AADClientRedirectUri )
    ADD_CONFIG_MAP_ENTRY( AADLoginEndpoint )
    ADD_CONFIG_MAP_ENTRY( AADTokenIssuerFormat )
    ADD_CONFIG_MAP_ENTRY( AADCertEndpointFormat )
    ADD_CONFIG_MAP_ENTRY( AADRoleClaimKey )
    ADD_CONFIG_MAP_ENTRY( AADAdminRoleClaimValue )
    ADD_CONFIG_MAP_ENTRY( AADUserRoleClaimValue )
    ADD_CONFIG_MAP( AADSigningCertRolloverCheckInterval, wformatString("{0}", GetConfig().AADSigningCertRolloverCheckInterval.TotalSeconds()) )

    for (auto const & config : configs)
    {
        Trace.WriteInfo(TraceComponent, "AAD config: {0}={1}", config.first, config.second);
    }

    return configs;
}
