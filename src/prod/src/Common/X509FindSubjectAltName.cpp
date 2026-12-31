// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/X509FindSubjectAltName.h"
import opensf.win32.scalars;
import opensf.win32.certificates;
#include "Common/NtStatusInterop.h"
#include <cstring>
#include <KtlStatus.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/macro.h"
#include "Common/ReferenceArray.h"
#include "Common/ReferencePointer.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"
#include "Common/TraceTaskCodes.h"
#include "Common/X509FindType.h"
#include "Common/X509FindValue.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

static StringLiteral const TraceType("Security");

X509FindSubjectAltName::X509FindSubjectAltName() : certAltName_()
{
}

ErrorCode X509FindSubjectAltName::Create(std::wstring const & nameTypeAndValue, SPtr & result)
{
    result = std::make_shared<X509FindSubjectAltName>();
    auto error = result->Initialize(nameTypeAndValue);
    if (!error.IsSuccess())
    {
        result.reset();
    }

    return error;
}

ErrorCode X509FindSubjectAltName::Create(CERT_ALT_NAME_ENTRY const & certAltName, SPtr & result)
{
    result = std::make_shared<X509FindSubjectAltName>();
    auto error = result->Initialize(certAltName);
    if (!error.IsSuccess())
    {
        result.reset();
    }

    return error;
}

ErrorCode X509FindSubjectAltName::Initialize(CERT_ALT_NAME_ENTRY const & certAltName)
{
    certAltName_.dwAltNameChoice = certAltName.dwAltNameChoice;
    if (certAltName_.dwAltNameChoice != opensf::win32::DnsName)
        return Common::NtStatusInterop::ToErrorCode(ktl::status::not_supported);

    std::wstring dnsName(certAltName.pwszDNSName);
    nameBuffer_.resize((dnsName.size() + 1) * sizeof(WCHAR));
    std::memcpy(nameBuffer_.data(), dnsName.c_str(), nameBuffer_.size());

    certAltName_.pwszDNSName = (LPWSTR)nameBuffer_.data();
    return ErrorCode::Success();
}

ErrorCode X509FindSubjectAltName::Initialize(std::wstring const & nameTypeAndValue)
{
    auto pos = nameTypeAndValue.find_first_of(L'=');
    if (pos == std::wstring::npos) return ErrorCodeValue::InvalidArgument;

    std::wstring nameType = nameTypeAndValue.substr(0, pos);
    std::wstring nameValue = nameTypeAndValue.substr(pos + 1, nameTypeAndValue.size() - pos - 1);
    StringUtility::TrimWhitespaces(nameValue);

    if (!StringUtility::TryFromWString(nameType, certAltName_.dwAltNameChoice, 10))
    {
        TraceError(
            TraceTaskCodes::Common,
            TraceType,
            "X509FindSubjectAltName::Initialize: Failed to parse '{0}' as alternative name type",
            nameType);

        return ErrorCodeValue::InvalidArgument;
    }

    certAltName_.pwszDNSName = (LPWSTR)(nameValue.c_str());
    return Initialize(certAltName_);
}

X509FindType::Enum X509FindSubjectAltName::Type() const
{
    return X509FindType::FindByExtension;
}

void const * X509FindSubjectAltName::Value() const
{
    return &certAltName_;
}

void X509FindSubjectAltName::WriteTo(TextWriter & w, FormatOptions const &) const
{
    // The output must be parsable by X509FindValue::Create()
    w << opensf::win32::SubjectAltNameOid << L':' << certAltName_.dwAltNameChoice << L'=' << certAltName_.pwszDNSName;
}

void X509FindSubjectAltName::OnWriteTo(TextWriter & w, FormatOptions const & f) const
{
    WriteTo(w, f);
}

bool X509FindSubjectAltName::EqualsTo(X509FindValue const & other) const
{
    auto rhs = dynamic_cast<X509FindSubjectAltName const *>(&other);
    if (!rhs) return false;

    switch (certAltName_.dwAltNameChoice)
    {
    case opensf::win32::DnsName:
        return StringUtility::AreEqualCaseInsensitive(
            certAltName_.pwszDNSName,
            ((X509FindSubjectAltName const &)other).certAltName_.pwszDNSName);

    default:
        return false;
    }
}

bool X509FindSubjectAltName::PrimaryValueEqualsTo(X509FindSubjectAltName const & other) const
{
    return EqualsTo(other);
}

void* X509FindSubjectAltName::PrimaryValueToPublicPtr(Common::ScopedHeap & heap) const
{
    ReferenceArray<::byte> bufferRPtr = heap.AddArray<::byte>(nameBuffer_.size());
    std::copy(nameBuffer_.begin(), nameBuffer_.end(), bufferRPtr.GetRawArray());

    ReferencePointer<CERT_ALT_NAME_ENTRY> certAltNameRPtr = heap.AddItem<CERT_ALT_NAME_ENTRY>();
    Invariant(certAltName_.dwAltNameChoice == opensf::win32::DnsName);
    certAltNameRPtr->dwAltNameChoice = certAltName_.dwAltNameChoice;
    certAltNameRPtr->pwszDNSName = (LPWSTR)bufferRPtr.GetRawArray();

    return certAltNameRPtr.GetRawPointer();
}
