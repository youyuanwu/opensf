// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/GlobalFwd.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.servicemodel.upgrades;

using namespace Common;
using namespace ServiceModel;

GlobalWString ServicePackageVersionInstance::Delimiter = make_global<std::wstring>(L":");
GlobalWString ServicePackageVersionInstance::EnvVarName_ServicePackageVersionInstance = make_global<std::wstring>(L"Fabric_ServicePackageVersionInstance");

const ServicePackageVersionInstance ServicePackageVersionInstance::Invalid(ServicePackageVersion::Invalid, 0);

ServicePackageVersionInstance::ServicePackageVersionInstance()
    : version_(),
    instanceId_()
{
}

ServicePackageVersionInstance::ServicePackageVersionInstance(
    ServicePackageVersion const & version,
    std::uint64_t instanceId)
    : version_(version),
    instanceId_(instanceId)
{
}

ServicePackageVersionInstance::ServicePackageVersionInstance(
    ServicePackageVersionInstance const & other)
    : version_(other.version_),
    instanceId_(other.instanceId_)
{
}

ServicePackageVersionInstance::ServicePackageVersionInstance(
    ServicePackageVersionInstance && other)
    : version_(std::move(other.version_)),
    instanceId_(other.instanceId_)
{
}

ServicePackageVersionInstance::~ServicePackageVersionInstance() 
{ 
}

ServicePackageVersionInstance const & ServicePackageVersionInstance::operator = (ServicePackageVersionInstance const & other)
{
    if (this != &other)
    {
        this->version_ = other.version_;
        this->instanceId_ = other.instanceId_;
    }

    return *this;
}

ServicePackageVersionInstance const & ServicePackageVersionInstance::operator = (ServicePackageVersionInstance && other)
{
    if (this != &other)
    {
        this->version_ = std::move(other.version_);
        this->instanceId_ = other.instanceId_;
    }

    return *this;
}

int ServicePackageVersionInstance::compare(ServicePackageVersionInstance const & other) const
{
    int comparision = 0;
    
    comparision = this->version_.compare(other.version_);
    if (comparision != 0) { return comparision; }

    if (this->instanceId_ > other.instanceId_)
    {
        comparision = 1;
    }
    else if (this->instanceId_ < other.instanceId_)
    {
        comparision = -1;
    }
    else 
    {
        comparision = 0;
    }

    return comparision;
}

bool ServicePackageVersionInstance::operator < (ServicePackageVersionInstance const & other) const
{
    return (this->compare(other) < 0);
}

bool ServicePackageVersionInstance::operator == (ServicePackageVersionInstance const & other) const
{
    return ((this->version_ == other.version_) && (this->instanceId_ == other.instanceId_));
}

bool ServicePackageVersionInstance::operator != (ServicePackageVersionInstance const & other) const
{
    return !(*this == other);
}

void ServicePackageVersionInstance::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring ServicePackageVersionInstance::ToString() const
{
    std::wstring result;
    StringWriter writer(result);
    writer.Write(
        "{0}{1}{2}{3}{4}", 
        this->version_.ApplicationVersionValue.ToString(), 
        Delimiter, 
        this->version_.RolloutVersionValue.ToString(), 
        Delimiter, 
        this->instanceId_);
    writer.Flush();

    return result;
}

ErrorCode ServicePackageVersionInstance::FromString(
    std::wstring const & servicePackageVersionInstanceString,
    /* [out] */ ServicePackageVersionInstance & servicePackageVersionInstance)
{
    std::vector<std::wstring> tokens;
    StringUtility::Split<std::wstring>(servicePackageVersionInstanceString, tokens, Delimiter);

    if (tokens.size() != 3)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    ApplicationVersion applicationVersion;
    RolloutVersion packageVersion;
    auto error = ApplicationVersion::FromString(tokens[0], applicationVersion);
    if (!error.IsSuccess()) { return error; }

    error = RolloutVersion::FromString(tokens[1], packageVersion);
    if (!error.IsSuccess()) { return error; }

    std::uint64_t instanceId;
    if (!StringUtility::TryFromWString<std::uint64_t>(tokens[2], instanceId))
    {
        return ErrorCodeValue::InvalidArgument;
    }

    servicePackageVersionInstance = ServicePackageVersionInstance(ServicePackageVersion(applicationVersion, packageVersion), instanceId);
    return ErrorCode(ErrorCodeValue::Success);
}

void ServicePackageVersionInstance::ToEnvironmentMap(EnvironmentMap & envMap) const
{
    envMap[ServicePackageVersionInstance::EnvVarName_ServicePackageVersionInstance] = ToString();
}

ErrorCode ServicePackageVersionInstance::FromEnvironmentMap(
    EnvironmentMap const & envMap, 
    /* [out] */ ServicePackageVersionInstance & servicePackageVersionInstance)
{
    auto servicePackageVersionInstanceIter = envMap.find(ServicePackageVersionInstance::EnvVarName_ServicePackageVersionInstance);

    if(servicePackageVersionInstanceIter == envMap.end())
    {
        return ErrorCode(ErrorCodeValue::NotFound);
    }

    return FromString(servicePackageVersionInstanceIter->second, servicePackageVersionInstance);
}

std::string ServicePackageVersionInstance::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "{0}:{1}";
    std::size_t index = 0;

    traceEvent.AddEventField<ServiceModel::ServicePackageVersion>(format, name + ".servicePackageVersion", index);
    traceEvent.AddEventField<std::uint64_t>(format, name + ".instanceId", index);
    return format;
}

void ServicePackageVersionInstance::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<ServiceModel::ServicePackageVersion>(version_);
    context.Write<std::uint64_t>(instanceId_);
}
