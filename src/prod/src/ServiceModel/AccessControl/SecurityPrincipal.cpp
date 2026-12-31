// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/EnumTraceMacros.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"
#include "ServiceModel/AccessControl/IdentifierType.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.os.identity;
import opensf.servicemodel.security;

using namespace AccessControl;
using namespace Common;
using namespace Serialization;

static StringLiteral TraceType("SecurityPrincipal");

const SecurityPrincipalType::Enum SecurityPrincipal::type_;

const SecurityPrincipalType::Enum SecurityPrincipalX509::type_;
DEFINE_IDENTIFIER_TYPE(SecurityPrincipalX509, SecurityPrincipalType)

const SecurityPrincipalType::Enum SecurityPrincipalClaim::type_;
DEFINE_IDENTIFIER_TYPE(SecurityPrincipalClaim, SecurityPrincipalType)

const SecurityPrincipalType::Enum SecurityPrincipalWindows::type_;
DEFINE_IDENTIFIER_TYPE(SecurityPrincipalWindows, SecurityPrincipalType)

namespace AccessControl
{
    namespace SecurityPrincipalType
    {
        bool IsValid(Enum value)
        {
            return
                (value == X509) ||
                (value == Windows) ||
                (value == Claim) ||
                (value == Role);
        }

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
        {
            switch (e)
            {
            case Invalid: w << L"Invalid"; return;
            case X509: w << L"X509"; return;
            case Windows: w << L"Windows"; return;
            case Claim: w << L"Claim"; return;
            case Role: w << L"FabricRole"; return;
            }

            w << "UnknownSecurityPrincipalType(" << static_cast<int>(e) << ')';
        }

        BEGIN_ENUM_STRUCTURED_TRACE(SecurityPrincipalType)
            ADD_ENUM_MAP_VALUE_RANGE(SecurityPrincipalType, Invalid, Claim)
            ADD_ENUM_MAP_VALUE(SecurityPrincipalType, Role)
        END_ENUM_STRUCTURED_TRACE(SecurityPrincipalType)
    }
}

ErrorCode SecurityPrincipal::FromPublic(
    FABRIC_SECURITY_PRINCIPAL_IDENTIFIER const * input,
    SPtr & result)
{
    if (!input)
    {
        result = nullptr;
        return ErrorCodeValue::ArgumentNull;
    }

    switch (input->Kind)
    {
    case SecurityPrincipalType::X509:
        result = std::make_shared<SecurityPrincipalX509>(((FABRIC_SECURITY_X509_PRINCIPAL_IDENTIFIER*)input->Value)->CommonName);
        return result->Status();

    case SecurityPrincipalType::Claim:
        result = std::make_shared<SecurityPrincipalClaim>(((FABRIC_SECURITY_CLAIM_PRINCIPAL_IDENTIFIER*)input->Value)->Claim);
        return result->Status();

    case SecurityPrincipalType::Windows:
        result = std::make_shared<SecurityPrincipalWindows>(((FABRIC_SECURITY_WINDOWS_PRINCIPAL_IDENTIFIER*)input->Value)->AccountName);
        return result->Status();

    default:
        return ErrorCodeValue::InvalidArgument;
    }
}

IFabricSerializable * SecurityPrincipal::FabricSerializerActivator(FabricTypeInformation typeInformation)
{
    if (typeInformation.buffer == nullptr || typeInformation.length != sizeof(SecurityPrincipalType::Enum))
    {
        return nullptr;
    }

    switch (*((SecurityPrincipalType::Enum*)typeInformation.buffer))
    {
    case SecurityPrincipalType::X509:
        return new SecurityPrincipalX509();

    case SecurityPrincipalType::Claim:
        return new SecurityPrincipalClaim();

    case SecurityPrincipalType::Windows:
        return new SecurityPrincipalWindows();

    default:
        return nullptr;
    }
}

ErrorCode SecurityPrincipal::Status() const
{
    return error_;
}

bool SecurityPrincipal::CheckCommonName(std::wstring const &) const
{
    return false;
}

bool SecurityPrincipal::CheckClaim(Transport::SecuritySettings::RoleClaims const &) const
{
    return false;
}

bool SecurityPrincipal::CheckTokenMembership(TokenHandle) const
{
    return false;
}

void SecurityPrincipal::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    switch (Type())
    {
    case SecurityPrincipalType::Invalid:
        w.Write("{0}:n/a", Type(), ((SecurityPrincipalX509*)this)->CommonName());
        return;

    case SecurityPrincipalType::X509:
        w.Write("{0}:{1}", Type(), ((SecurityPrincipalX509*)this)->CommonName());
        return;

    case SecurityPrincipalType::Claim:
        w.Write("{0}:{1}", Type(), ((SecurityPrincipalClaim*)this)->Claim());
        return;

    case SecurityPrincipalType::Windows:
        {
            std::wstring accountName;
            auto error = ((SecurityPrincipalWindows*)this)->GetAccountName(accountName);
            if (error.IsSuccess())
            {
                w.Write("{0}:{1}", Type(), accountName);
            }
            else
            {
                w.Write("{0}:{1}", Type(), error);
            }

            return;
        }

    default:
        w.Write("{0}:n/a", Type());
    }
}

std::string SecurityPrincipal::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    SecurityPrincipalType::Trace::AddField(traceEvent, name + ".type");
    traceEvent.AddField<std::wstring>(name + ".value");
    return "{0}:{1}";
}

void SecurityPrincipal::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<SecurityPrincipalType::Enum>(Type());
    switch (Type())
    {
    case SecurityPrincipalType::X509:
        context.Write(((SecurityPrincipalX509*)this)->CommonName());
        return;

    case SecurityPrincipalType::Claim:
        context.Write(((SecurityPrincipalClaim*)this)->Claim());
        return;

    case SecurityPrincipalType::Windows:
        {
            std::wstring accountName;
            auto error = ((SecurityPrincipalWindows*)this)->GetAccountName(accountName);
            if (error.IsSuccess())
            {
                context.Write(accountName);
            }
            else
            {
                context.Write(error.ErrorCodeValueToString());
            }

            return;
        }

    default:
        context.Write(std::wstring(L""));
    }
}

SecurityPrincipalX509::SecurityPrincipalX509()
{
}

SecurityPrincipalX509::SecurityPrincipalX509(std::wstring const & commonName) : commonName_(commonName)
{
    StringUtility::TrimSpaces(commonName_);
}

void SecurityPrincipalX509::ToPublic(Common::ScopedHeap & heap, FABRIC_SECURITY_PRINCIPAL_IDENTIFIER & securityPrincipal)
{
    securityPrincipal.Kind = FABRIC_SECURITY_PRINCIPAL_IDENTIFIER_KIND_X509;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_X509_PRINCIPAL_IDENTIFIER>();
    securityPrincipal.Value = refPtr.GetRawPointer();
    refPtr->CommonName = heap.AddString(commonName_);
}

bool SecurityPrincipalX509::CheckCommonName(std::wstring const & commonName) const
{
    return StringUtility::AreEqualCaseInsensitive(commonName, commonName_);
}

std::wstring const & SecurityPrincipalX509::CommonName() const
{
    return commonName_;
}

SecurityPrincipalClaim::SecurityPrincipalClaim()
{
}

SecurityPrincipalClaim::SecurityPrincipalClaim(std::wstring const & claim)
{
    error_ = TryParseClaim(claim, claimType_, claimValue_);
}

void SecurityPrincipalClaim::ToPublic(Common::ScopedHeap & heap, FABRIC_SECURITY_PRINCIPAL_IDENTIFIER & securityPrincipal)
{
    securityPrincipal.Kind = FABRIC_SECURITY_PRINCIPAL_IDENTIFIER_KIND_CLAIM;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_CLAIM_PRINCIPAL_IDENTIFIER>();
    securityPrincipal.Value = refPtr.GetRawPointer();
    refPtr->Claim = heap.AddString(Claim());
}

ErrorCode SecurityPrincipalClaim::TryParseClaim(
    std::wstring const & claim,
    std::wstring & claimType,
    std::wstring & claimValue)
{
    std::vector<std::wstring> claimParts;
    StringUtility::Split<std::wstring>(claim, claimParts, L"=", true);
    if (claimParts.size() != 2)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    StringUtility::TrimWhitespaces(claimParts.front());
    claimType = claimParts.front();

    StringUtility::TrimWhitespaces(claimParts.back());
    claimValue = claimParts.back();

    if (claimType.empty() || claimValue.empty())
    {
        return ErrorCodeValue::InvalidArgument;
    }

    return ErrorCodeValue::Success;
}

bool SecurityPrincipalClaim::CheckClaim(Transport::SecuritySettings::RoleClaims const & claims) const
{
    return claims.Contains(claimType_, claimValue_);
}

std::wstring SecurityPrincipalClaim::Claim() const
{
    return claimType_ + L"=" + claimValue_;
}

SecurityPrincipalWindows::SecurityPrincipalWindows()
{
}

SecurityPrincipalWindows::SecurityPrincipalWindows(std::wstring const & accountName)
{
    error_ = BufferedSid::Create(accountName, sid_);
}

void SecurityPrincipalWindows::ToPublic(Common::ScopedHeap & heap, FABRIC_SECURITY_PRINCIPAL_IDENTIFIER & securityPrincipal)
{
    securityPrincipal.Kind = FABRIC_SECURITY_PRINCIPAL_IDENTIFIER_KIND_WINDOWS;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_WINDOWS_PRINCIPAL_IDENTIFIER>();
    securityPrincipal.Value = refPtr.GetRawPointer();
    std::wstring accountName;
    auto error = GetAccountName(accountName);
    TESTASSERT_IFNOT(error.IsSuccess());
    refPtr->AccountName = heap.AddString(accountName);
}

bool SecurityPrincipalWindows::CheckTokenMembership(TokenHandle token) const
{
    auto member = opensf::os::token_membership(token, sid_);
    if (member) return *member;
    if (member.error() == std::make_error_code(std::errc::operation_not_supported))
    {
        Assert::CodingError("not implemented");
    }
    WriteWarning(TraceType, "CheckTokenMembership failed: {0}", ErrorCode::FromWin32Error(member.error().value()));
    return false;
}

ErrorCode SecurityPrincipalWindows::GetAccountName(std::wstring & accountName) const
{
    // This object was created by deserialization
    std::wstring domain;
    std::wstring account;
    auto error = Sid::LookupAccount((SidPointer)sid_.data(), domain, account);
    if (error.IsSuccess())
    {
        accountName = std::move(domain) +L"\\" + std::move(account);
        return error;
    }

    return Sid::ToString((SidPointer)sid_.data(), accountName);
}


