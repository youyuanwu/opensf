// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricVersionInstance.h"
#include <stddef.h>
#include "Common/Config.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FabricCodeVersion.h"
#include "Common/FabricConfigVersion.h"
#include "Common/Global.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

GlobalWString FabricVersionInstance::Delimiter = make_global<std::wstring>(L":");

FabricVersionInstance::FabricVersionInstance()
    : version_()
    , instanceId_(0)
{
}

FabricVersionInstance::FabricVersionInstance(
    FabricVersion const & fabricVersion, 
    std::uint64_t instanceId)
    : version_(fabricVersion)
    , instanceId_(instanceId)
{
}

FabricVersionInstance::FabricVersionInstance(
    FabricVersionInstance const & other)
    : version_(other.version_)
    , instanceId_(other.instanceId_)
{
}

FabricVersionInstance::FabricVersionInstance(
    FabricVersionInstance && other)
    : version_(std::move(other.version_))
    , instanceId_(other.instanceId_)
{
}

FabricVersionInstance::~FabricVersionInstance() 
{ 
}

FabricVersionInstance const & FabricVersionInstance::operator = (FabricVersionInstance const & other)
{
    if (this != &other)
    {
        this->version_ = other.version_;
        this->instanceId_ = other.instanceId_;
    }

    return *this;
}

FabricVersionInstance const & FabricVersionInstance::operator = (FabricVersionInstance && other)
{
    if (this != &other)
    {
        this->version_ = std::move(other.version_);
        this->instanceId_ = other.instanceId_;
    }

    return *this;
}

bool FabricVersionInstance::operator == (FabricVersionInstance const & other) const
{
    return (this->version_ == other.version_ && this->instanceId_ == other.instanceId_);
}

bool FabricVersionInstance::operator != (FabricVersionInstance const & other) const
{
    return !(*this == other);
}

int FabricVersionInstance::compare(FabricVersionInstance const & other) const
{
    int result = this->version_.compare(other.version_);

    if (this->instanceId_ > other.instanceId_)
    {
        result = 1;
    }
    else if (this->instanceId_ < other.instanceId_)
    {
        result = -1;
    }
    else 
    {
        result = 0;
    }

    return result;
}

bool FabricVersionInstance::operator < (FabricVersionInstance const & other) const
{
    return (this->compare(other) < 0);
}

void FabricVersionInstance::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring FabricVersionInstance::ToString() const
{
    return wformatString("{0}{1}{2}", version_.ToString(), Delimiter, instanceId_); 
}

template<>
bool Common::Config::TryParse<FabricVersionInstance>(FabricVersionInstance & result, std::wstring const & value)
{
    return FabricVersionInstance::FromString(value, result).IsSuccess();
}

ErrorCode FabricVersionInstance::FromString(std::wstring const & fabricVersionInstanceString, /* [out] */ FabricVersionInstance & fabricVersionInstance)
{
    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(fabricVersionInstanceString, tokens, Delimiter);
    
    std::uint64_t instanceId;
    if((tokens.size() != 3) || 
       (!StringUtility::TryFromWString<std::uint64_t>(tokens[2], instanceId)))
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument);
    }

    FabricCodeVersion fabricCodeVersion;
    auto error = FabricCodeVersion::FromString(tokens[0], fabricCodeVersion);
    if (!error.IsSuccess())
    {
        return error;
    }

    FabricConfigVersion fabricConfigVersion(tokens[1]);

    fabricVersionInstance = FabricVersionInstance(FabricVersion(fabricCodeVersion, fabricConfigVersion), instanceId);
    return ErrorCode(ErrorCodeValue::Success);
}

std::string FabricVersionInstance::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{   
    std::string format = "{0}:{1}";
    std::size_t index = 0;

    traceEvent.AddEventField<FabricVersion>(format, name + ".version", index);
    traceEvent.AddEventField<std::uint64_t>(format, name + ".instanceId", index);

    return format;
}

void FabricVersionInstance::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<FabricVersion>(version_);
    context.Write<std::uint64_t>(instanceId_);
}
