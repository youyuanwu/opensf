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
        class ComWinFabRunLayoutSpecification :
            public IFabricWinFabRunLayoutSpecification,
            private Common::ComUnknownBase
        {
            DENY_COPY(ComWinFabRunLayoutSpecification)

                COM_INTERFACE_LIST1(
                ComWinFabRunLayoutSpecification,
                IID_IFabricWinFabRunLayoutSpecification,
                IFabricWinFabRunLayoutSpecification)

        public:
            ComWinFabRunLayoutSpecification();
            ~ComWinFabRunLayoutSpecification();

            HRESULT STDMETHODCALLTYPE SetRoot(
                /* [in] */ LPCWSTR value);

            HRESULT STDMETHODCALLTYPE GetRoot(
                /* [retval][out] */ IFabricStringResult **value);

            HRESULT STDMETHODCALLTYPE GetPatchFile(
                /* [in] */ LPCWSTR codeVersion,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE GetCabPatchFile(
                /* [in] */ LPCWSTR codeVersion,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE GetCodePackageFolder(
                /* [in] */ LPCWSTR codeVersion,
                /* [retval][out] */ IFabricStringResult **result);

            HRESULT STDMETHODCALLTYPE GetClusterManifestFile(
                /* [in] */ LPCWSTR clusterManifestVersion,
                /* [retval][out] */ IFabricStringResult **result);

        private:
            WinFabRunLayoutSpecification winFabRunLayout_;
        };
    }
}

using namespace std;
using namespace Common;
using namespace Management;
using namespace ImageModel;


HRESULT Management::ImageModel::CreateWinFabRunLayoutSpecification(
    /* [in] */ REFIID riid,
    /* [retval][out] */ void **fabricLayoutSpecification)
{
    ComPointer<ComWinFabRunLayoutSpecification> comWinFabRunLayoutSpecificationCPtr = make_com<ComWinFabRunLayoutSpecification>();
    return comWinFabRunLayoutSpecificationCPtr->QueryInterface(riid, (LPVOID*)fabricLayoutSpecification);
}

ComWinFabRunLayoutSpecification::ComWinFabRunLayoutSpecification()
    : winFabRunLayout_()
{
}

ComWinFabRunLayoutSpecification::~ComWinFabRunLayoutSpecification()
{
}

HRESULT ComWinFabRunLayoutSpecification::SetRoot( 
    /* [in] */ LPCWSTR root)
{
    TRY_COM_PARSE_PUBLIC_FILEPATH(root)

    winFabRunLayout_.Root = parsed_root;

    return ComUtility::OnPublicApiReturn(S_OK);
}

HRESULT ComWinFabRunLayoutSpecification::GetRoot(
    /* [retval][out] */ IFabricStringResult **value)
{
    return ComUtility::OnPublicApiReturn(ComStringResult::ReturnStringResult(winFabRunLayout_.Root, value));
}

HRESULT ComWinFabRunLayoutSpecification::GetPatchFile( 
    /* [in] */ LPCWSTR codeVersion,   
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(codeVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
        winFabRunLayout_.GetPatchFile(parsed_codeVersion),
        result));
}

HRESULT ComWinFabRunLayoutSpecification::GetCabPatchFile(
    /* [in] */ LPCWSTR codeVersion,   
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(codeVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
        winFabRunLayout_.GetCabPatchFile(parsed_codeVersion),
        result));
}

HRESULT ComWinFabRunLayoutSpecification::GetCodePackageFolder(
    /* [in] */ LPCWSTR codeVersion,
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(codeVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
        winFabRunLayout_.GetCodePackageFolder(parsed_codeVersion),
        result));
}

HRESULT ComWinFabRunLayoutSpecification::GetClusterManifestFile( 
    /* [in] */ LPCWSTR clusterManifestVersion,   
    /* [retval][out] */ IFabricStringResult **result)
{
    TRY_COM_PARSE_PUBLIC_STRING(clusterManifestVersion)

    return ComUtility::OnPublicApiReturn(
        ComStringResult::ReturnStringResult(
        winFabRunLayout_.GetClusterManifestFile(parsed_clusterManifestVersion),
        result));
}
