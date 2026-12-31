// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricCodeVersion.h"
#include <stddef.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Global.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

GlobalWString FabricCodeVersion::Delimiter = make_global<std::wstring>(L".");

FabricCodeVersion::FabricCodeVersion()
    : majorVersion_(0),
    minorVersion_(0),
    buildVersion_(0),
    hotfixVersion_(0)
{
}

FabricCodeVersion::FabricCodeVersion(
    unsigned int codeVersion,
    unsigned int configVersion,
    unsigned int buildVersion,
    unsigned int hotfixVersion)
    : majorVersion_(codeVersion),
    minorVersion_(configVersion),
    buildVersion_(buildVersion),
    hotfixVersion_(hotfixVersion)
{
}

FabricCodeVersion::FabricCodeVersion(
    FabricCodeVersion const & other)
    : majorVersion_(other.majorVersion_),
    minorVersion_(other.minorVersion_),
    buildVersion_(other.buildVersion_),
    hotfixVersion_(other.hotfixVersion_)
{
}

FabricCodeVersion::FabricCodeVersion(
    FabricCodeVersion && other)
    : majorVersion_(std::move(other.majorVersion_)),
    minorVersion_(std::move(other.minorVersion_)),
    buildVersion_(std::move(other.buildVersion_)),
    hotfixVersion_(std::move(other.hotfixVersion_))
{
}

FabricCodeVersion::~FabricCodeVersion() 
{ 
    
}

bool FabricCodeVersion::get_IsValid() const 
{ 
    return (!FabricCodeVersion::Invalid->compare(*this) == 0);
}

bool FabricCodeVersion::IsBaseline() const 
{
    return *this == *Baseline;
}

FabricCodeVersion const & FabricCodeVersion::operator = (FabricCodeVersion const & other)
{
    if (this != &other)
    {
        this->majorVersion_ = other.majorVersion_;
        this->minorVersion_ = other.minorVersion_;
        this->buildVersion_ = other.buildVersion_;
        this->hotfixVersion_ = other.hotfixVersion_;
    }

    return *this;
}

FabricCodeVersion const & FabricCodeVersion::operator = (FabricCodeVersion && other)
{
    if (this != &other)
    {
        this->majorVersion_ = std::move(other.majorVersion_);
        this->minorVersion_ = std::move(other.minorVersion_);
        this->buildVersion_ = std::move(other.buildVersion_);
        this->hotfixVersion_ = std::move(other.hotfixVersion_);
    }

    return *this;
}

int FabricCodeVersion::compare(FabricCodeVersion const & other) const
{
    if(this->majorVersion_ > other.majorVersion_)
    {
        return 1;
    }
    else if(this->majorVersion_ < other.majorVersion_)
    {
        return -1;
    }
    else
    {
        if(this->minorVersion_ > other.minorVersion_)
        {
            return 1;
        }
        else if(this->minorVersion_ < other.minorVersion_)
        {
            return -1;
        }
        else
        {
            if(this->buildVersion_ > other.buildVersion_)
            {
                return 1;
            }
            else if(this->buildVersion_ < other.buildVersion_)
            {
                return -1;
            }
            else
            {
                if(this->hotfixVersion_ > other.hotfixVersion_)
                {
                    return 1;
                }
                else if(this->hotfixVersion_ < other.hotfixVersion_)
                {
                    return -1;
                }
                else
                {
                    return 0;
                }
            }
        }
    }
}

bool FabricCodeVersion::operator < (FabricCodeVersion const & other) const
{
    return (this->compare(other) < 0);
}

bool FabricCodeVersion::operator == (FabricCodeVersion const & other) const
{
    return (this->compare(other) == 0);
}

bool FabricCodeVersion::operator != (FabricCodeVersion const & other) const
{
    return !(*this == other);
}

void FabricCodeVersion::WriteTo(/* [in] */ Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}    

std::wstring FabricCodeVersion::ToString() const
{
    return wformatString("{0}.{1}.{2}.{3}", majorVersion_, minorVersion_, buildVersion_, hotfixVersion_);
}

ErrorCode FabricCodeVersion::FromString(std::wstring const & fabricCodeVersionString, /* [out] */ FabricCodeVersion & fabricCodeVersion)
{
    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(fabricCodeVersionString, tokens, Delimiter);

    unsigned int major, minor, build, privateVer;
    if ((tokens.size() == 4) &&
        StringUtility::TryFromWString<unsigned int>(tokens[0], major) &&
        StringUtility::TryFromWString<unsigned int>(tokens[1], minor) &&
        StringUtility::TryFromWString<unsigned int>(tokens[2], build) &&
        StringUtility::TryFromWString<unsigned int>(tokens[3], privateVer))
    {
        fabricCodeVersion = FabricCodeVersion(major, minor, build, privateVer);
        return ErrorCode(ErrorCodeValue::Success);
    }
    else
    {
        return ErrorCode(ErrorCodeValue::InvalidArgument);
    }
}

bool FabricCodeVersion::TryParse(std::wstring const & input, /* [out] */ FabricCodeVersion & result)
{
    auto error = FabricCodeVersion::FromString(input, result);
    return error.IsSuccess();
}

std::string FabricCodeVersion::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{   
    std::string format = "{0}.{1}.{2}.{3}";
    std::size_t index = 0;

    traceEvent.AddEventField<unsigned int>(format, name + ".major", index);
    traceEvent.AddEventField<unsigned int>(format, name + ".minor", index);
    traceEvent.AddEventField<unsigned int>(format, name + ".build", index);
    traceEvent.AddEventField<unsigned int>(format, name + ".private", index);

    return format;
}

void FabricCodeVersion::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<unsigned int>(majorVersion_);
    context.Write<unsigned int>(minorVersion_);
    context.Write<unsigned int>(buildVersion_);
    context.Write<unsigned int>(hotfixVersion_);
}
