// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "Common/StringUtility.h"
#include "ServiceModel/AccessControl/IdentifierType.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.security;

using namespace AccessControl;
using namespace Common;
using namespace Serialization;

static GlobalWString AccessControlNamespace = Common::make_global<std::wstring>(L"/system/AccessControl/");

const ResourceType::Enum ResourceIdentifier::type_;

const ResourceType::Enum ResourceIdentifierPathInImageStore::type_;
DEFINE_IDENTIFIER_TYPE(ResourceIdentifierPathInImageStore, ResourceType)

const ResourceType::Enum ResourceIdentifierApplicationType::type_;
DEFINE_IDENTIFIER_TYPE(ResourceIdentifierApplicationType, ResourceType)

const ResourceType::Enum ResourceIdentifierApplication::type_;
DEFINE_IDENTIFIER_TYPE(ResourceIdentifierApplication, ResourceType)

const ResourceType::Enum ResourceIdentifierService::type_;
DEFINE_IDENTIFIER_TYPE(ResourceIdentifierService, ResourceType)

const ResourceType::Enum ResourceIdentifierName::type_;
DEFINE_IDENTIFIER_TYPE(ResourceIdentifierName, ResourceType)

ErrorCode ResourceIdentifier::FromPublic(const FABRIC_SECURITY_RESOURCE_IDENTIFIER *resource, SPtr & result)
{
    if (!resource)
    {
        result = nullptr;
        return ErrorCodeValue::ArgumentNull;
    }

    switch (resource->Kind)
    {
    case ResourceType::PathInImageStore:
        result = std::make_shared<ResourceIdentifierPathInImageStore>(((FABRIC_SECURITY_IMAGESTORE_PATH_RESOURCE_IDENTIFIER*)resource->Value)->Path);
        return result->Status();

    case ResourceType::ApplicationType:
        result = std::make_shared<ResourceIdentifierApplicationType>(((FABRIC_SECURITY_APPLICATION_TYPE_RESOURCE_IDENTIFIER*)resource->Value)->ApplicationTypeName);
        return result->Status();

    case ResourceType::Application:
        result = std::make_shared<ResourceIdentifierApplication>(((FABRIC_SECURITY_APPLICATION_RESOURCE_IDENTIFIER*)resource->Value)->ApplicationName);
        return result->Status();

    case ResourceType::Service:
        result = std::make_shared<ResourceIdentifierService>(((FABRIC_SECURITY_SERVICE_RESOURCE_IDENTIFIER*)resource->Value)->ServiceName);
        return result->Status();

    case ResourceType::Name:
        result = std::make_shared<ResourceIdentifierName>(((FABRIC_SECURITY_NAME_RESOURCE_IDENTIFIER*)resource->Value)->Name);
        return result->Status();

    default:
        return ErrorCodeValue::InvalidArgument;
    }
}

ErrorCode ResourceIdentifier::Status() const
{
    return error_;
}
NamingUri const & ResourceIdentifier::FabricUri() const
{
    return fabricUri_;
}

ResourceType::Enum ResourceIdentifier::Type() const
{
    return type_;
}

IFabricSerializable * ResourceIdentifier::FabricSerializerActivator(FabricTypeInformation typeInformation)
{
    if (typeInformation.buffer == nullptr || typeInformation.length != sizeof(ResourceType::Enum))
    {
        return nullptr;
    }

    switch (*((ResourceType::Enum*)typeInformation.buffer))
    {
    case ResourceType::PathInImageStore:
        return new ResourceIdentifierPathInImageStore();

    case ResourceType::ApplicationType:
        return new ResourceIdentifierApplicationType();

    case ResourceType::Application:
        return new ResourceIdentifierApplication();

    case ResourceType::Service:
        return new ResourceIdentifierService();

    case ResourceType::Name:
        return new ResourceIdentifierName();

    default:
        return nullptr;
    }
}

std::wstring ResourceIdentifier::StripAclNamespace(std::wstring const & aclNamespace) const
{
    if (StringUtility::StartsWith(fabricUri_.Path, aclNamespace))
    {
        return fabricUri_.Path.substr(aclNamespace.size(), fabricUri_.Path.size() - aclNamespace.size());
    }

    Assert::TestAssert(
        "Invalid ResourceIdentifier URI {0}: must start with {1} if generated",
        fabricUri_,
        aclNamespace);

    return fabricUri_.Path;
}

ResourceIdentifierPathInImageStore::ResourceIdentifierPathInImageStore()
{
}

static GlobalWString PathInImageStoreAclNamespace = Common::make_global<std::wstring>(
    *AccessControlNamespace + L"PathInImageStore/");

ResourceIdentifierPathInImageStore::ResourceIdentifierPathInImageStore(std::wstring const & path)
{
    fabricUri_ = NamingUri(*PathInImageStoreAclNamespace + path);
}

void ResourceIdentifierPathInImageStore::ToPublic(ScopedHeap & heap, FABRIC_SECURITY_RESOURCE_IDENTIFIER & resource) const
{
    resource.Kind = FABRIC_SECURITY_RESOURCE_IDENTIFIER_KIND_PATH_IN_FABRIC_IMAGESTORE;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_IMAGESTORE_PATH_RESOURCE_IDENTIFIER>();
    resource.Value = refPtr.GetRawPointer();
    refPtr->Path = heap.AddString(StripAclNamespace(*PathInImageStoreAclNamespace));
}

ResourceIdentifierApplicationType::ResourceIdentifierApplicationType()
{
}

static GlobalWString ApplicationTypeAclNamespace = Common::make_global<std::wstring>(
    *AccessControlNamespace + L"ApplicationType/");

ResourceIdentifierApplicationType::ResourceIdentifierApplicationType(std::wstring const & applicationType)
{
    fabricUri_ = NamingUri(*ApplicationTypeAclNamespace + applicationType);
}

void ResourceIdentifierApplicationType::ToPublic(ScopedHeap & heap, FABRIC_SECURITY_RESOURCE_IDENTIFIER & resource) const
{
    resource.Kind = FABRIC_SECURITY_RESOURCE_IDENTIFIER_KIND_APPLICATION_TYPE;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_APPLICATION_TYPE_RESOURCE_IDENTIFIER>();
    resource.Value = refPtr.GetRawPointer();
    refPtr->ApplicationTypeName = heap.AddString(StripAclNamespace(*ApplicationTypeAclNamespace));
}

ResourceIdentifierApplication::ResourceIdentifierApplication()
{
}

static GlobalWString ApplicationAclNamespace = Common::make_global<std::wstring>(*AccessControlNamespace + L"Application/");

ResourceIdentifierApplication::ResourceIdentifierApplication(std::wstring const & application)
{
    fabricUri_ = NamingUri(*ApplicationAclNamespace + application);
}

void ResourceIdentifierApplication::ToPublic(ScopedHeap & heap, FABRIC_SECURITY_RESOURCE_IDENTIFIER & resource) const
{
    resource.Kind = FABRIC_SECURITY_RESOURCE_IDENTIFIER_KIND_APPLICATION;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_APPLICATION_RESOURCE_IDENTIFIER>();
    resource.Value = refPtr.GetRawPointer();
    refPtr->ApplicationName = heap.AddString(StripAclNamespace(*ApplicationAclNamespace));
}

ResourceIdentifierService::ResourceIdentifierService()
{
}

static GlobalWString ServiceAclNamespace = Common::make_global<std::wstring>(*AccessControlNamespace + L"Service/");

ResourceIdentifierService::ResourceIdentifierService(std::wstring const & service)
{
    fabricUri_ = NamingUri(*ServiceAclNamespace + service);
}

void ResourceIdentifierService::ToPublic(ScopedHeap & heap, FABRIC_SECURITY_RESOURCE_IDENTIFIER & resource) const
{
    resource.Kind = FABRIC_SECURITY_RESOURCE_IDENTIFIER_KIND_SERVICE;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_SERVICE_RESOURCE_IDENTIFIER>();
    resource.Value = refPtr.GetRawPointer();
    refPtr->ServiceName = heap.AddString(StripAclNamespace(*ServiceAclNamespace));
}

ResourceIdentifierName::ResourceIdentifierName()
{
}

ResourceIdentifierName::ResourceIdentifierName(std::wstring const & name)
{
    if (!NamingUri::TryParse(name, fabricUri_))
    {
        error_ = ErrorCodeValue::InvalidNameUri;
    }
}

void ResourceIdentifierName::ToPublic(ScopedHeap & heap, FABRIC_SECURITY_RESOURCE_IDENTIFIER & resource) const
{
    resource.Kind = FABRIC_SECURITY_RESOURCE_IDENTIFIER_KIND_NAME;
    auto refPtr = heap.AddItem<FABRIC_SECURITY_NAME_RESOURCE_IDENTIFIER>();
    resource.Value = refPtr.GetRawPointer();
    refPtr->Name = heap.AddString(fabricUri_.Name);
}
