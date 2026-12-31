// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#include "Common/ThumbprintSet.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Thumbprint.h"

import std;
import opensf.common.strings;
import opensf.common.formatting;

using namespace Common;

ErrorCode ThumbprintSet::Add(std::wstring const & thumbprintString)
{
    Thumbprint thumbprint;
    auto error = thumbprint.Initialize(thumbprintString);
    if (!error.IsSuccess())
    {
        return error;
    }

    Add(thumbprint);
    return error;
}

ErrorCode ThumbprintSet::Add(wchar_t const * thumbprintptr)
{
    std::wstring thumbprintString;
    auto hr = StringUtility::LpcwstrToWstring(thumbprintptr, false, thumbprintString);
    if (hr < 0)
    {
        return ErrorCode::FromHResult(hr); 
    }

    auto error = Add(thumbprintString);
    return error;
}

void ThumbprintSet::Add(Thumbprint const& thumbprint)
{
    value_.emplace(std::move(thumbprint));
}

void ThumbprintSet::Add(ThumbprintSet const & other)
{
    value_.insert(other.value_.cbegin(), other.value_.cend());
}

ErrorCode ThumbprintSet::Set(std::wstring const & thumbprints)
{
    value_.clear();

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
        ErrorCode error = Add(thumbprintString);
        if (!error.IsSuccess())
        {
            return error;
        }
    }

    return ErrorCode();
}

std::set<Thumbprint> const & ThumbprintSet::Value() const
{
    return value_;
}

bool ThumbprintSet::Contains(Common::Thumbprint const & thumbprint) const
{
    return value_.find(thumbprint) != value_.cend();
}

bool ThumbprintSet::Contains(ThumbprintSet const & other) const
{
    for (auto const & itemInOther : other.value_)
    {
        if (!Contains(itemInOther))
        {
            return false;
        }
    }

    return true;
}

bool ThumbprintSet::operator == (ThumbprintSet const & rhs) const
{
    return (value_.size() == rhs.value_.size()) && this->Contains(rhs) && rhs.Contains(*this);
}

bool ThumbprintSet::operator != (ThumbprintSet const & rhs) const
{
    return !(*this == rhs);
}

void ThumbprintSet::WriteTo(TextWriter & w, FormatOptions const &) const
{
    bool outputGenerated = false;
    for (auto const & thumbprint : value_)
    {
        if (outputGenerated)
        {
            w.Write(",{0}", thumbprint);
        }
        else
        {
            w.Write("{0}", thumbprint);
            outputGenerated = true;
        }
    }
}

std::wstring ThumbprintSet::ToString() const
{
    std::wstring result;
    StringWriter(result).Write(*this);
    return result;
}
