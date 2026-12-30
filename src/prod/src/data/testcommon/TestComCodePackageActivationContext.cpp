// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "ComTestPartitionTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TestCommon;

#define TESTCODEPACKAGE 'ppCT'

TestComCodePackageActivationContext::TestComCodePackageActivationContext(/* [in] */ LPCWSTR workingDirectory)
{
    NTSTATUS status = KString::Create(workDirectory_, GetThisAllocator(), workingDirectory);
    THROW_ON_FAILURE(status);
}

TestComCodePackageActivationContext::~TestComCodePackageActivationContext()
{
}

TestComCodePackageActivationContext::SPtr TestComCodePackageActivationContext::Create(
    /* [in] */ LPCWSTR workingDirectory,
    /* [in] */ KAllocator & allocator)
{
    TestComCodePackageActivationContext * pointer = _new(TESTCODEPACKAGE, allocator) TestComCodePackageActivationContext(workingDirectory);
    THROW_ON_ALLOCATION_FAILURE(pointer);

    return SPtr(pointer);
}

LPCWSTR TestComCodePackageActivationContext::get_ContextId()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

LPCWSTR TestComCodePackageActivationContext::get_CodePackageName()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

LPCWSTR TestComCodePackageActivationContext::get_CodePackageVersion()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}
            
LPCWSTR TestComCodePackageActivationContext::get_WorkDirectory()
{
    return *workDirectory_;
}

LPCWSTR TestComCodePackageActivationContext::get_LogDirectory()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

LPCWSTR TestComCodePackageActivationContext::get_TempDirectory()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_LIST * TestComCodePackageActivationContext::get_ServiceEndpointResources()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

const FABRIC_SERVICE_TYPE_DESCRIPTION_LIST * TestComCodePackageActivationContext::get_ServiceTypes()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

const FABRIC_SERVICE_GROUP_TYPE_DESCRIPTION_LIST * TestComCodePackageActivationContext::get_ServiceGroupTypes()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

const FABRIC_APPLICATION_PRINCIPALS_DESCRIPTION * TestComCodePackageActivationContext::get_ApplicationPrincipals()
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetCodePackageNames(
    /*[out, retval]*/ IFabricStringListResult ** names)
{
    (void)names;
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetDataPackageNames(
    /*[out, retval]*/ IFabricStringListResult ** names)
{
    (void)names;
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetConfigurationPackageNames(
    /*[out, retval]*/ IFabricStringListResult ** names)
{
    (void)names;
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetCodePackage(
    /* [in][string] */ LPCWSTR CodePackageName,
    /* [out] */ IFabricCodePackage **codePackage)
{
    (void)CodePackageName;
    (void)codePackage;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetConfigurationPackage(
    /* [in][string] */ LPCWSTR ConfigPackageName,
    /* [out] */ IFabricConfigurationPackage **configPackage)
{
    (void)ConfigPackageName;
    (void)configPackage;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetDataPackage(
    /* [in][string] */ LPCWSTR DataPackageName,
    /* [out] */ IFabricDataPackage **dataPackage)
{
    (void)DataPackageName;
    (void)dataPackage;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::GetServiceEndpointResource(
    /*[in]*/ LPCWSTR serviceEndpointResourceName,
    /*[out, retval]*/ const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION ** bufferedValue)
{
    (void)serviceEndpointResourceName;
    (void)bufferedValue;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::RegisterCodePackageChangeHandler(
    /* [in] */ IFabricCodePackageChangeHandler * callback,
    /* [out, retval] */ LONGLONG * callbackHandle)
{
    (void)callback;
    (void)callbackHandle;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::UnregisterCodePackageChangeHandler(
    /* [in] */ LONGLONG callbackHandle)
{
    (void)callbackHandle;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}
    
HRESULT TestComCodePackageActivationContext::RegisterConfigurationPackageChangeHandler(
    /* [in] */ IFabricConfigurationPackageChangeHandler * callback,
    /* [out, retval] */ LONGLONG * callbackHandle)
{
    (void)callback;
    (void)callbackHandle;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::UnregisterConfigurationPackageChangeHandler(
    /* [in] */ LONGLONG callbackHandle)
{
    (void)callbackHandle;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::RegisterDataPackageChangeHandler(
    /* [in] */ IFabricDataPackageChangeHandler * callback,
    /* [out, retval] */ LONGLONG * callbackHandle)
{
    (void)callback;
    (void)callbackHandle;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}

HRESULT TestComCodePackageActivationContext::UnregisterDataPackageChangeHandler(
    /* [in] */ LONGLONG callbackHandle)
{
    (void)callbackHandle;

    throw Exception(STATUS_NOT_IMPLEMENTED);
}
