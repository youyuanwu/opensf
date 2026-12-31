// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricConfigVersion.h"
#include <stddef.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FabricVersion.h"
#include "Common/macro.h"
#include "Common/StringLiteral.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

StringLiteral const TraceCategory("FabricConfigVersion");

FabricConfigVersion::FabricConfigVersion()
    : value_()
{
}

FabricConfigVersion::FabricConfigVersion(
    std::wstring const & value)
    : value_(value)
{
}

FabricConfigVersion::FabricConfigVersion(
    FabricConfigVersion const & other)
    : value_(other.value_)
{
}

FabricConfigVersion::FabricConfigVersion(
    FabricConfigVersion && other)
    : value_(std::move(other.value_))
{
}

FabricConfigVersion::~FabricConfigVersion() 
{ 
}

FabricConfigVersion const & FabricConfigVersion::operator = (FabricConfigVersion const & other)
{
    if (this != &other)
    {
        this->value_ = other.value_;
    }

    return *this;
}

FabricConfigVersion const & FabricConfigVersion::operator = (FabricConfigVersion && other)
{
    if (this != &other)
    {
        this->value_ = std::move(other.value_);
    }

    return *this;
}

int FabricConfigVersion::compare(FabricConfigVersion const & other) const
{
    return StringUtility::CompareCaseInsensitive(this->value_, other.value_);
}

bool FabricConfigVersion::operator < (FabricConfigVersion const & other) const
{
    return (this->compare(other) < 0);
}

bool FabricConfigVersion::operator == (FabricConfigVersion const & other) const
{
    return (this->compare(other) == 0);
}

bool FabricConfigVersion::operator != (FabricConfigVersion const & other) const
{
    return !(*this == other);
}

void FabricConfigVersion::WriteTo(/* [in] */ Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring FabricConfigVersion::ToString() const
{
    return value_;
}

ErrorCode FabricConfigVersion::FromString(std::wstring const & input)
{
    if (StringUtility::Contains<std::wstring>(input, FabricVersion::Delimiter))
    {
        auto msg = wformatString(GET_COMMON_RC(Invalid_FabricVersion), input, FabricVersion::Delimiter);

        Trace.WriteWarning(TraceCategory, "{0}", msg);

        return ErrorCode(ErrorCodeValue::InvalidArgument, std::move(msg));
    }
    else
    {
        value_ = input;
        return ErrorCodeValue::Success;
    }
}

ErrorCode FabricConfigVersion::FromString(std::wstring const & input, /* [out] */ FabricConfigVersion & result)
{
    FabricConfigVersion configVersion;
    auto error = configVersion.FromString(input);
    if (error.IsSuccess())
    {
        result = std::move(configVersion);
    }

    return error;
}

bool FabricConfigVersion::TryParse(std::wstring const & input, /* [out] */ FabricConfigVersion & result)
{
    auto error = FabricConfigVersion::FromString(input, result);
    return error.IsSuccess();
}

std::string FabricConfigVersion::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{   
    std::string format = "{0}";
    std::size_t index = 0;

    traceEvent.AddEventField<std::wstring>(format, name + ".value", index);

    return format;
}

void FabricConfigVersion::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<std::wstring>(value_);
}
