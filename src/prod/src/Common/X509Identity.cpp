// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/X509Identity.h"
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/macro.h"
#include "Common/Thumbprint.h"
#include "Common/X509PubKey.h"

import std;
import opensf.common.strings;
import opensf.common.formatting;

using namespace Common;

X509Identity::X509Identity()
{
}

X509Identity::~X509Identity()
{
}

bool X509Identity::operator != (X509Identity const & rhs) const
{
    return !(*this == rhs);
}

void X509IdentitySet::Add(X509Identity::SPtr && x509Identity)
{
    Invariant(x509Identity);
    set_.emplace(std::move(x509Identity));
}

void X509IdentitySet::Add(X509Identity::SPtr const & x509Identity)
{
    Invariant(x509Identity);
    set_.emplace(x509Identity);
}

void X509IdentitySet::Add(X509IdentitySet const & other)
{
    set_.insert(other.set_.cbegin(), other.set_.cend());
}

ErrorCode X509IdentitySet::AddThumbprint(std::wstring const & thumbprintString)
{
    Thumbprint::SPtr thumbprint;
    auto error = Thumbprint::Create(thumbprintString, thumbprint);
    if (error.IsSuccess())
    {
        Add(std::move(thumbprint));
    }

    return error;
}

void X509IdentitySet::AddPublicKey(PCCertContext certContext)
{
    Add(std::make_shared<X509PubKey>(certContext));
}

std::size_t X509IdentitySet::Size() const
{
    return set_.size();
}

bool X509IdentitySet::IsEmpty() const
{
    return set_.empty();
}

ErrorCode X509IdentitySet::SetToThumbprints(std::wstring const & thumbprints)
{
    set_.clear();

    auto thumbprintsCopy(thumbprints);
    StringUtility::TrimWhitespaces(thumbprintsCopy);
    if (thumbprintsCopy.empty())
    {
        return ErrorCode();
    }

    std::vector<std::wstring> thumbprintList;
    StringUtility::Split<std::wstring>(thumbprintsCopy, thumbprintList, L",", true);
    if (thumbprintList.empty())
    {
        return ErrorCodeValue::InvalidArgument;
    }

    for (auto & thumbprintString : thumbprintList)
    {
        StringUtility::TrimWhitespaces(thumbprintString);
        ErrorCode error = AddThumbprint(thumbprintString);
        if (!error.IsSuccess())
        {
            return error;
        }
    }

    return ErrorCode();
}

bool X509IdentitySet::Contains(X509Identity::SPtr const & x509Identity) const
{
    return x509Identity && (set_.find(x509Identity) != set_.cend());
}

bool X509IdentitySet::Contains(X509IdentitySet const & rhs) const
{
    if (set_.size() < rhs.set_.size()) return false;

    for (auto const & element : rhs.set_)
    {
        if (!Contains(element)) return false;
    }

    return true;
}

bool X509IdentitySet::operator==(X509IdentitySet const & rhs) const
{
    if (set_.size() != rhs.set_.size()) return false;

    return Contains(rhs) && rhs.Contains(*this);
}

bool X509IdentitySet::operator!=(X509IdentitySet const & rhs) const
{
    return !(*this == rhs);
}

void X509IdentitySet::WriteTo(TextWriter & w, FormatOptions const &) const
{
    bool outputGenerated = false;
    for (auto const & id : set_)
    {
        if (outputGenerated)
        {
            w.Write(",{0}", id);
        }
        else
        {
            w.Write("{0}", id);
            outputGenerated = true;
        }
    }
}

std::wstring X509IdentitySet::ToString() const
{
    std::wstring result;
    StringWriter(result).Write(*this);
    return result;
}

std::vector<std::wstring> X509IdentitySet::ToStrings() const
{
    std::vector<std::wstring> result;
    for (auto const & id : set_)
    {
        // Only thumbprint is supported for now, as this is used by SecuritySettings::ToPublicApi. Ignore otherwise.
        if (id->IdType() == X509Identity::Thumbprint)
        {
            result.emplace_back(wformatString(*id));
        }      
    }

    return result;
}
