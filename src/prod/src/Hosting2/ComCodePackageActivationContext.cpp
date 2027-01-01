// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Guid.h"
#include "Common/ReferencePointer.h"
#include "Common/StringUtility.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.hosting.hosts;
import opensf.hosting.packages;

using namespace Common;
using namespace Hosting2;
using namespace ServiceModel;

StringLiteral const TraceType("ComCodePackageActivationContext");

ComCodePackageActivationContext::ComCodePackageActivationContext(CodePackageActivationContextSPtr const& codePackageActivationContextSPtr)
    : codePackageActivationContextSPtr_(codePackageActivationContextSPtr)
{
    id_ = Guid::NewGuid().ToString();
    codePackageActivationContextSPtr_->RegisterITentativeCodePackageActivationContext(id_, *this);
}

ComCodePackageActivationContext::~ComCodePackageActivationContext()
{
    codePackageActivationContextSPtr_->UnregisterITentativeCodePackageActivationContext(id_);
}

Win32ULong ComCodePackageActivationContext::TryAddRef()
{
    return this->BaseTryAddRef();
}

wchar_t const * ComCodePackageActivationContext::get_ContextId(void)
{
    return codePackageActivationContextSPtr_->ContextId.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_CodePackageName(void)
{
    return codePackageActivationContextSPtr_->CodePackageName.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_CodePackageVersion(void)
{
    return codePackageActivationContextSPtr_->CodePackageVersion.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_WorkDirectory(void)
{
    return codePackageActivationContextSPtr_->WorkDirectory.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_LogDirectory(void)
{
    return codePackageActivationContextSPtr_->LogDirectory.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_TempDirectory(void)
{
    return codePackageActivationContextSPtr_->TempDirectory.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_ServiceListenAddress(void)
{
    return codePackageActivationContextSPtr_->ServiceListenAddress.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_ServicePublishAddress(void)
{
    return codePackageActivationContextSPtr_->ServicePublishAddress.c_str();
}

const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_LIST * ComCodePackageActivationContext::get_ServiceEndpointResources(void)
{
    return codePackageActivationContextSPtr_->EndpointResourceList.GetRawPointer();
}

const FABRIC_SERVICE_TYPE_DESCRIPTION_LIST * ComCodePackageActivationContext::get_ServiceTypes(void)
{
    return codePackageActivationContextSPtr_->ServiceTypesList.GetRawPointer();
}

const FABRIC_SERVICE_GROUP_TYPE_DESCRIPTION_LIST * ComCodePackageActivationContext::get_ServiceGroupTypes(void)
{
    return codePackageActivationContextSPtr_->ServiceGroupTypesList.GetRawPointer();
}

const FABRIC_APPLICATION_PRINCIPALS_DESCRIPTION * ComCodePackageActivationContext::get_ApplicationPrincipals(void)
{
    return codePackageActivationContextSPtr_->ApplicationPrincipals.GetRawPointer();
}

SfResult ComCodePackageActivationContext::GetCodePackageNames(
    /*[out, retval]*/ IFabricStringListResult ** names)
{
    StringCollection nameCollection;
    codePackageActivationContextSPtr_->GetCodePackageNames(nameCollection);
    return ComStringCollectionResult::ReturnStringCollectionResult(std::move(nameCollection), names);
}

SfResult ComCodePackageActivationContext::GetDataPackageNames(
    /*[out, retval]*/ IFabricStringListResult ** names)
{
    StringCollection nameCollection;
    codePackageActivationContextSPtr_->GetDataPackageNames(nameCollection);
    return ComStringCollectionResult::ReturnStringCollectionResult(std::move(nameCollection), names);
}

SfResult ComCodePackageActivationContext::GetConfigurationPackageNames(
    /*[out, retval]*/ IFabricStringListResult ** names)
{
    StringCollection nameCollection;
    codePackageActivationContextSPtr_->GetConfigurationPackageNames(nameCollection);
    return ComStringCollectionResult::ReturnStringCollectionResult(std::move(nameCollection), names);
}

SfResult ComCodePackageActivationContext::GetCodePackage(
    /* [in] */ wchar_t const * codePackageName,
    /* [retval][out] */ IFabricCodePackage **codePackage)
{
    if (codePackageName == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }
    if (codePackage == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    std::wstring codePackageNameString(codePackageName);
    ComPointer<IFabricCodePackage> comCodePackage;
    ErrorCode error = codePackageActivationContextSPtr_->GetCodePackage(codePackageNameString, comCodePackage);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }
    return ComUtility::OnPublicApiReturn(comCodePackage->QueryInterface(IID_IFabricCodePackage, reinterpret_cast<void**>(codePackage)));
}

SfResult ComCodePackageActivationContext::GetConfigurationPackage(
    /* [in] */ wchar_t const * configPackageName,
    /* [retval][out] */ IFabricConfigurationPackage **configPackage)
{
    if (configPackageName == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }
    if (configPackage == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    std::wstring configPackageNameString(configPackageName);
    ComPointer<IFabricConfigurationPackage> comConfigPackage;
    ErrorCode error = codePackageActivationContextSPtr_->GetConfigurationPackage(configPackageNameString, comConfigPackage);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }
    return ComUtility::OnPublicApiReturn(comConfigPackage->QueryInterface(IID_IFabricConfigurationPackage, reinterpret_cast<void**>(configPackage)));
}

SfResult ComCodePackageActivationContext::GetDataPackage(
    /* [in] */ wchar_t const * dataPackageName,
    /* [retval][out] */ IFabricDataPackage **dataPackage)
{
    if (dataPackageName == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }
    if (dataPackage == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    std::wstring dataPackageNameString(dataPackageName);
    ComPointer<IFabricDataPackage> comDataPackage;
    ErrorCode error = codePackageActivationContextSPtr_->GetDataPackage(dataPackageNameString, comDataPackage);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }
    return ComUtility::OnPublicApiReturn(comDataPackage->QueryInterface(IID_IFabricDataPackage, reinterpret_cast<void**>(dataPackage)));
}

SfResult ComCodePackageActivationContext::GetServiceEndpointResource(
    /*[in]*/ wchar_t const * serviceEndpointResourceName,
    /*[out, retval]*/ const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION ** bufferedValue)
{
    if (serviceEndpointResourceName == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }
    if (bufferedValue == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    std::wstring endpointResourceNameString(serviceEndpointResourceName);

    for (std::uint32_t i = 0; i < codePackageActivationContextSPtr_->EndpointResourceList->Count; ++i)
    {
        if (StringUtility::AreEqualCaseInsensitive(endpointResourceNameString, std::wstring(codePackageActivationContextSPtr_->EndpointResourceList->Items[i].Name)))
        {
            *bufferedValue = &(codePackageActivationContextSPtr_->EndpointResourceList->Items[i]);
            return HResultValues::Success;
        }
    }

    return FABRIC_E_SERVICE_ENDPOINT_RESOURCE_NOT_FOUND;
}

SfResult ComCodePackageActivationContext::RegisterCodePackageChangeHandler(
    /* [in] */ IFabricCodePackageChangeHandler * callback,
    /* [out, retval] */ std::int64_t * callbackHandle)
{
    if (callback == NULL || callbackHandle == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    ComPointer<IFabricCodePackageChangeHandler> handlerCPtr;
    handlerCPtr.SetAndAddRef(callback);

    std::int64_t handleId = codePackageActivationContextSPtr_->RegisterCodePackageChangeHandler(
        handlerCPtr,
        id_);

    *callbackHandle = handleId;

    return HResultValues::Success;
}

SfResult ComCodePackageActivationContext::UnregisterCodePackageChangeHandler(
    /* [in] */ std::int64_t callbackHandle)
{
    codePackageActivationContextSPtr_->UnregisterCodePackageChangeHandler(callbackHandle);

    return HResultValues::Success;
}
SfResult ComCodePackageActivationContext::RegisterConfigurationPackageChangeHandler(
    /* [in] */ IFabricConfigurationPackageChangeHandler * callback,
    /* [out, retval] */ std::int64_t * callbackHandle)
{
    if (callback == NULL || callbackHandle == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    ComPointer<IFabricConfigurationPackageChangeHandler> handlerCPtr;
    handlerCPtr.SetAndAddRef(callback);

    std::int64_t handleId = codePackageActivationContextSPtr_->RegisterConfigurationPackageChangeHandler(
        handlerCPtr,
        id_);

    *callbackHandle = handleId;

    return HResultValues::Success;
}

SfResult ComCodePackageActivationContext::UnregisterConfigurationPackageChangeHandler(
    /* [in] */ std::int64_t callbackHandle)
{
    codePackageActivationContextSPtr_->UnregisterConfigurationPackageChangeHandler(callbackHandle);

    return HResultValues::Success;
}

SfResult ComCodePackageActivationContext::RegisterDataPackageChangeHandler(
    /* [in] */ IFabricDataPackageChangeHandler * callback,
    /* [out, retval] */ std::int64_t * callbackHandle)
{
    if (callback == NULL || callbackHandle == NULL) { return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull); }

    ComPointer<IFabricDataPackageChangeHandler> handlerCPtr;
    handlerCPtr.SetAndAddRef(callback);

    std::int64_t handleId = codePackageActivationContextSPtr_->RegisterDataPackageChangeHandler(
        handlerCPtr,
        id_);

    *callbackHandle = handleId;

    return HResultValues::Success;
}

SfResult ComCodePackageActivationContext::UnregisterDataPackageChangeHandler(
    /* [in] */ std::int64_t callbackHandle)
{
    codePackageActivationContextSPtr_->UnregisterDataPackageChangeHandler(callbackHandle);

    return HResultValues::Success;
}

FABRIC_URI ComCodePackageActivationContext::get_ApplicationName(void)
{
    return codePackageActivationContextSPtr_->ApplicationName.c_str();
}

wchar_t const * ComCodePackageActivationContext::get_ApplicationTypeName(void)
{
    return codePackageActivationContextSPtr_->ApplicationTypeName.c_str();
}

SfResult ComCodePackageActivationContext::GetServiceManifestName(
    /* [retval][out] */ IFabricStringResult **serviceManifestName)
{
    std::wstring result;
    codePackageActivationContextSPtr_->GetServiceManifestName(result);
    return ComUtility::OnPublicApiReturn(ComStringResult::ReturnStringResult(result, serviceManifestName));
}

SfResult ComCodePackageActivationContext::GetServiceManifestVersion(
    /* [retval][out] */ IFabricStringResult **serviceManifestVersion)
{
    std::wstring result;
    codePackageActivationContextSPtr_->GetServiceManifestVersion(result);
    return ComUtility::OnPublicApiReturn(ComStringResult::ReturnStringResult(result, serviceManifestVersion));
}

SfResult ComCodePackageActivationContext::ReportApplicationHealth(FABRIC_HEALTH_INFORMATION const *healthInformation)
{
    return ReportApplicationHealth2(healthInformation, nullptr);
}

SfResult ComCodePackageActivationContext::ReportDeployedApplicationHealth(FABRIC_HEALTH_INFORMATION const *healthInformation)
{
    return ReportDeployedApplicationHealth2(healthInformation, nullptr);
}

SfResult ComCodePackageActivationContext::ReportDeployedServicePackageHealth(FABRIC_HEALTH_INFORMATION const *healthInformation)
{
    return ReportDeployedServicePackageHealth2(healthInformation, nullptr);
}

SfResult ComCodePackageActivationContext::ReportApplicationHealth2(
    FABRIC_HEALTH_INFORMATION const *healthInformation,
    FABRIC_HEALTH_REPORT_SEND_OPTIONS const *sendOptions)
{
    if (!healthInformation)
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    HealthInformation healthInfoObj;
    auto error = healthInfoObj.FromCommonPublicApi(*healthInformation);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(error));
    }

    HealthReportSendOptionsUPtr sendOptionsObj;
    if (sendOptions != nullptr)
    {
        sendOptionsObj = std::make_unique<HealthReportSendOptions>();
        error = sendOptionsObj->FromPublicApi(*sendOptions);
        if (!error.IsSuccess())
        {
            return ComUtility::OnPublicApiReturn(std::move(error));
        }
    }

    error = codePackageActivationContextSPtr_->ReportApplicationHealth(std::move(healthInfoObj), std::move(sendOptionsObj));
    return ComUtility::OnPublicApiReturn(std::move(error));
}

SfResult ComCodePackageActivationContext::ReportDeployedApplicationHealth2(
    FABRIC_HEALTH_INFORMATION const *healthInformation,
    FABRIC_HEALTH_REPORT_SEND_OPTIONS const *sendOptions)
{
    if (!healthInformation)
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    HealthInformation healthInfoObj;
    auto error = healthInfoObj.FromCommonPublicApi(*healthInformation);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(error));
    }

    HealthReportSendOptionsUPtr sendOptionsObj;
    if (sendOptions != nullptr)
    {
        sendOptionsObj = std::make_unique<HealthReportSendOptions>();
        error = sendOptionsObj->FromPublicApi(*sendOptions);
        if (!error.IsSuccess())
        {
            return ComUtility::OnPublicApiReturn(std::move(error));
        }
    }

    error = codePackageActivationContextSPtr_->ReportDeployedApplicationHealth(std::move(healthInfoObj), std::move(sendOptionsObj));
    return ComUtility::OnPublicApiReturn(std::move(error));
}

SfResult ComCodePackageActivationContext::ReportDeployedServicePackageHealth2(
    FABRIC_HEALTH_INFORMATION const *healthInformation,
    FABRIC_HEALTH_REPORT_SEND_OPTIONS const *sendOptions)
{
    if (!healthInformation)
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    HealthInformation healthInfoObj;
    auto error = healthInfoObj.FromCommonPublicApi(*healthInformation);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(error));
    }

    HealthReportSendOptionsUPtr sendOptionsObj;
    if (sendOptions != nullptr)
    {
        sendOptionsObj = std::make_unique<HealthReportSendOptions>();
        error = sendOptionsObj->FromPublicApi(*sendOptions);
        if (!error.IsSuccess())
        {
            return ComUtility::OnPublicApiReturn(std::move(error));
        }
    }

    error = codePackageActivationContextSPtr_->ReportDeployedServicePackageHealth(std::move(healthInfoObj), std::move(sendOptionsObj));
    return ComUtility::OnPublicApiReturn(std::move(error));
}

SfResult ComCodePackageActivationContext::GetDirectory(
    /* [in] */ wchar_t const * logicalDirectoryName,
    /* [out, retval] */ IFabricStringResult **directoryPath)
{
    std::wstring logicalDirectoryNameStr;
    SfResult hr = StringUtility::LpcwstrToWstring(logicalDirectoryName, false /* acceptsNull */, logicalDirectoryNameStr);
    if (hr < 0)
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    std::wstring directoryNameString(logicalDirectoryNameStr);
    std::wstring result;
    auto error = codePackageActivationContextSPtr_->GetDirectory(directoryNameString, result);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }
    return ComUtility::OnPublicApiReturn(ComStringResult::ReturnStringResult(result, directoryPath));
}
