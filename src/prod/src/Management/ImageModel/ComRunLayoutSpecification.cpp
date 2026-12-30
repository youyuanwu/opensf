// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "ServiceModel/InternalFabricTypes.h"
#include "Common/ComStringResult.h"
#include "Common/ComUnknownBase.h"
#include "Common/StringUtility.h"

module opensf.imagemodel;
import opensf.fabriccommon.internal;

import std;
import opensf.common.tracing;

namespace Management
{
    namespace ImageModel
    {
        class ComRunLayoutSpecification :
            public IFabricRunLayoutSpecification2,
            private Common::ComUnknownBase
        {
            DENY_COPY(ComRunLayoutSpecification)

            BEGIN_COM_INTERFACE_LIST(ComRunLayoutSpecification)
                COM_INTERFACE_ITEM(IID_IUnknown, IFabricRunLayoutSpecification)
                COM_INTERFACE_ITEM(IID_IFabricRunLayoutSpecification, IFabricRunLayoutSpecification)
                COM_INTERFACE_ITEM(IID_IFabricRunLayoutSpecification2, IFabricRunLayoutSpecification2)
            END_COM_INTERFACE_LIST()

        public:
            ComRunLayoutSpecification();
            ~ComRunLayoutSpecification();

            HRESULT STDMETHODCALLTYPE SetRoot(
                /* [in] */ LPCWSTR value);

            HRESULT STDMETHODCALLTYPE GetRoot(
                /* [retval][out] */ IFabricStringResult **value);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetApplicationFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetApplicationWorkFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetApplicationLogFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetApplicationTempFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE GetApplicationPackageFile(
                /* [in] */ LPCWSTR aplicationId,
                /* [in] */ LPCWSTR applicationRolloutVersion,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetServicePackageFile(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [in] */ LPCWSTR servicePackageRolloutVersion,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetCurrentServicePackageFile(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetCurrentServicePackageFile2(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [in] */ LPCWSTR servicePackageActivationId,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetEndpointDescriptionsFile(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE GetEndpointDescriptionsFile2(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [in] */ LPCWSTR servicePackageActivationId,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetServiceManifestFile(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR serviceManifestName,
                /* [in] */ LPCWSTR serviceManifestVersion,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetCodePackageFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [in] */ LPCWSTR codePackageName,
                /* [in] */ LPCWSTR codePackageVersion,
                /* [in] */ BOOLEAN isSharedPackage,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetConfigPackageFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [in] */ LPCWSTR configPackageName,
                /* [in] */ LPCWSTR configPackageVersion,
                /* [in] */ BOOLEAN isSharedPackage,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetDataPackageFolder(
                /* [in] */ LPCWSTR applicationId,
                /* [in] */ LPCWSTR servicePackageName,
                /* [in] */ LPCWSTR dataPackageName,
                /* [in] */ LPCWSTR dataPackageVersion,
                /* [in] */ BOOLEAN isSharedPackage,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE STDMETHODCALLTYPE GetSettingsFile(
                /* [in] */ LPCWSTR configPackageFolder,
                /* [retval][out] */ IFabricStringResult **result);

        private:
            RunLayoutSpecification runLayout_;
        };
    }
}

using namespace std;
using namespace Common;
using namespace Management;
using namespace ImageModel;


HRESULT Management::ImageModel::CreateRunLayoutSpecification(
    /* [in] */ REFIID riid,
    /* [retval][out] */ void **runLayoutSpecification)
{
    ComPointer<ComRunLayoutSpecification> comRunLayoutSpecificationCPtr = make_com<ComRunLayoutSpecification>();
    return comRunLayoutSpecificationCPtr->QueryInterface(riid, (LPVOID*)runLayoutSpecification);
}

ComRunLayoutSpecification::ComRunLayoutSpecification()
    : runLayout_()
{
}

ComRunLayoutSpecification::~ComRunLayoutSpecification()
{
}

HRESULT ComRunLayoutSpecification::SetRoot( 
    /* [in] */ LPCWSTR root)
{
    TRY_COM_PARSE_PUBLIC_FILEPATH(root)

    runLayout_.Root = parsed_root;

    return ComUtility::OnPublicApiReturn(S_OK);
}
        
HRESULT ComRunLayoutSpecification::GetRoot(
    /* [retval][out] */ IFabricStringResult **value)
{
    return ComUtility::OnPublicApiReturn(ComStringResult::ReturnStringResult(runLayout_.Root, value));
}

HRESULT ComRunLayoutSpecification::GetApplicationFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetApplicationFolder(parsed_applicationId),
            result));
}

HRESULT ComRunLayoutSpecification::GetApplicationWorkFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetApplicationWorkFolder(parsed_applicationId),
            result));
}

HRESULT ComRunLayoutSpecification::GetApplicationLogFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetApplicationLogFolder(parsed_applicationId),
            result));
}

HRESULT ComRunLayoutSpecification::GetApplicationTempFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetApplicationTempFolder(parsed_applicationId),
            result));
}

HRESULT  ComRunLayoutSpecification::GetApplicationPackageFile( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR applicationRolloutVersion,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(applicationRolloutVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetApplicationPackageFile(
                parsed_applicationId,
                parsed_applicationRolloutVersion),
            result));
}

HRESULT ComRunLayoutSpecification::GetServicePackageFile( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [in] */ LPCWSTR servicePackageRolloutVersion,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageRolloutVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetServicePackageFile(
                parsed_applicationId,
                parsed_servicePackageName,
                parsed_servicePackageRolloutVersion),
            result));
}

HRESULT ComRunLayoutSpecification::GetCurrentServicePackageFile( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetCurrentServicePackageFile(
                parsed_applicationId,
                parsed_servicePackageName,
                wstring()),
            result));
}

HRESULT ComRunLayoutSpecification::GetCurrentServicePackageFile2(
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [in] */ LPCWSTR servicePackageActivationId,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId);
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName);
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageActivationId);
    
    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetCurrentServicePackageFile(
            parsed_applicationId,
            parsed_servicePackageName,
            parsed_servicePackageActivationId),
        result));
}

HRESULT ComRunLayoutSpecification::GetEndpointDescriptionsFile( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetEndpointDescriptionsFile(
                parsed_applicationId,
                parsed_servicePackageName,
                wstring()),
            result));
}

HRESULT STDMETHODCALLTYPE ComRunLayoutSpecification::GetEndpointDescriptionsFile2(
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [in] */ LPCWSTR servicePackageActivationId,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId);
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName);
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageActivationId);
    
    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetEndpointDescriptionsFile(
                parsed_applicationId,
                parsed_servicePackageName,
                parsed_servicePackageActivationId),
            result));
}

HRESULT ComRunLayoutSpecification::GetServiceManifestFile( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR serviceManifestName,
    /* [in] */ LPCWSTR serviceManifestVersion,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(serviceManifestName)
    TRY_COM_PARSE_PUBLIC_STRING(serviceManifestVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetServiceManifestFile(
                parsed_applicationId,
                parsed_serviceManifestName,
                parsed_serviceManifestVersion),
            result));
}

HRESULT ComRunLayoutSpecification::GetCodePackageFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [in] */ LPCWSTR codePackageName,
    /* [in] */ LPCWSTR codePackageVersion,
    /* [in] */ BOOLEAN isSharedPackage,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName)
    TRY_COM_PARSE_PUBLIC_STRING(codePackageName)
    TRY_COM_PARSE_PUBLIC_STRING(codePackageVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetCodePackageFolder(
                parsed_applicationId,
                parsed_servicePackageName,
                parsed_codePackageName,
                parsed_codePackageVersion,
                isSharedPackage == 1),
            result));
}

HRESULT ComRunLayoutSpecification::GetConfigPackageFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [in] */ LPCWSTR configPackageName,
    /* [in] */ LPCWSTR configPackageVersion,
    /* [in] */ BOOLEAN isSharedPackage,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName)
    TRY_COM_PARSE_PUBLIC_STRING(configPackageName)
    TRY_COM_PARSE_PUBLIC_STRING(configPackageVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetConfigPackageFolder(
                parsed_applicationId,
                parsed_servicePackageName,
                parsed_configPackageName,
                parsed_configPackageVersion,
                isSharedPackage == 1),
            result));
}

HRESULT ComRunLayoutSpecification::GetDataPackageFolder( 
    /* [in] */ LPCWSTR applicationId,
    /* [in] */ LPCWSTR servicePackageName,
    /* [in] */ LPCWSTR dataPackageName,
    /* [in] */ LPCWSTR dataPackageVersion,
    /* [in] */ BOOLEAN isSharedPackage,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(applicationId)
    TRY_COM_PARSE_PUBLIC_STRING(servicePackageName)
    TRY_COM_PARSE_PUBLIC_STRING(dataPackageName)
    TRY_COM_PARSE_PUBLIC_STRING(dataPackageVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetDataPackageFolder(
                parsed_applicationId,
                parsed_servicePackageName,
                parsed_dataPackageName,
                parsed_dataPackageVersion,
                isSharedPackage == 1),
            result));
}

HRESULT ComRunLayoutSpecification::GetSettingsFile( 
    /* [in] */ LPCWSTR configPackageFolder,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_FILEPATH(configPackageFolder)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
            runLayout_.GetSettingsFile(parsed_configPackageFolder),
            result));
}
