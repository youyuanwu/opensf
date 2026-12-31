// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "Common/ComBaseImports.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
import opensf.fabrictypes.internal;
import opensf.fabricimagestore.internal;
#include "Common/AsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricSerialization.h"
#include "Common/Serializable.h"
import opensf.common.json;
#include "ServiceModel/Constants.h"
#include "ServiceModel/ProgressUnitType.h"
#include "ServiceModel/StringList.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "ServiceModel/management/ImageStore/ImageStoreListDescription.h"
#include "ServiceModel/management/FileStoreService/FileState.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "ServiceModel/management/FileStoreService/StoreFileInfo.h"
#include "ServiceModel/management/FileStoreService/StoreFolderInfo.h"
#include "ServiceModel/management/FileStoreService/storecontentinfo.h"
#include "ServiceModel/management/FileStoreService/StorePagedContentInfo.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "api/definitions/InterfacePointers.h"

namespace Management::FileStoreService { class UploadSession; }

#include "api/definitions/INativeImageStoreProgressEventHandler.h"
#include "api/definitions/INativeImageStoreClient.h"
#include "api/wrappers/ComProxyNativeImageStoreProgressEventHandler.h"
#include "api/wrappers/ComNativeImageStoreClient.h"

import std;
import opensf.common.tracing;
import opensf.api.conversion;

using namespace Common;
using namespace Api;
using namespace ServiceModel;

StringLiteral const TraceComponent("ComNativeImageStoreClient");

ComNativeImageStoreClient::ComNativeImageStoreClient(INativeImageStoreClientPtr const& clientPtr)
    : client_(clientPtr)
{
}

ComNativeImageStoreClient::~ComNativeImageStoreClient()
{
}

ComPointer<IFabricNativeImageStoreClient> ComNativeImageStoreClient::CreateComNativeImageStoreClient(
    INativeImageStoreClientPtr const & ptr)
{
    return make_com<ComNativeImageStoreClient, IFabricNativeImageStoreClient>(ptr);
}

HRESULT ComNativeImageStoreClient::SetSecurityCredentials(
    /* [in] */ FABRIC_SECURITY_CREDENTIALS const* securityCredentials)
{
    Transport::SecuritySettings securitySettings;
    auto error = Transport::SecuritySettings::FromPublicApi(*securityCredentials, securitySettings);
    if(!error.IsSuccess()) {return ComUtility::OnPublicApiReturn(std::move(error));}

    Common::ErrorCode errorCode = client_->SetSecurity(std::move(securitySettings));
    if (!errorCode.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(errorCode));
    }

    return S_OK;
}

HRESULT ComNativeImageStoreClient::UploadContent2(
    LPCWSTR remoteDestination,
    LPCWSTR localSource,
    IFabricNativeImageStoreProgressEventHandler const * progressHandler,
    DWORD timeoutMilliseconds,
    FABRIC_IMAGE_STORE_COPY_FLAG copyFlag)
{
    std::wstring dest;
    auto hr = StringUtility::LpcwstrToWstring(remoteDestination, false, dest);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    std::wstring src;
    hr = StringUtility::LpcwstrToWstring(localSource, false, src);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto error = client_->UploadContent(
        dest,
        src,
        ComProxyNativeImageStoreProgressEventHandler::Create(progressHandler),
        this->GetTimeSpan(timeoutMilliseconds),
        Management::ImageStore::CopyFlag::FromPublicApi(copyFlag));
    return ComUtility::OnPublicApiReturn(std::move(error));
}

HRESULT ComNativeImageStoreClient::UploadContent(
    LPCWSTR remoteDestination,
    LPCWSTR localSource,
    DWORD timeoutMilliseconds,
    FABRIC_IMAGE_STORE_COPY_FLAG copyFlag)
{
    return this->UploadContent2(
        remoteDestination,
        localSource,
        NULL,
        timeoutMilliseconds,
        copyFlag);
}

HRESULT ComNativeImageStoreClient::BeginUploadContent(
    LPCWSTR,
    LPCWSTR,
    DWORD,
    FABRIC_IMAGE_STORE_COPY_FLAG,
    IFabricAsyncOperationCallback *,
    IFabricAsyncOperationContext **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::EndUploadContent(
    IFabricAsyncOperationContext *)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::CopyContent(
    LPCWSTR remoteSource,
    LPCWSTR remoteDestination,
    DWORD timeoutMilliseconds,
    FABRIC_STRING_LIST * skipFiles,
    FABRIC_IMAGE_STORE_COPY_FLAG copyFlag,
    BOOLEAN checkMarkFile)
{
    auto skipFileList = static_cast<FABRIC_STRING_LIST*>(skipFiles);
    if (skipFileList == nullptr) { return ErrorCodeValue::InvalidArgument; }

    std::vector<std::wstring> nativeSkipFiles;

    for (ULONG ix = 0; ix < skipFileList->Count; ++ix)
    {
        std::wstring fileName;
        HRESULT hr = StringUtility::LpcwstrToWstring(skipFileList->Items[ix], false, fileName);
        if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

        nativeSkipFiles.push_back(fileName);
    }

    std::wstring src;
    auto hr = StringUtility::LpcwstrToWstring(remoteSource, false, src);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    std::wstring dest;
    hr = StringUtility::LpcwstrToWstring(remoteDestination, false, dest);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }    

    auto error = client_->CopyContent(
        src,
        dest,
        this->GetTimeSpan(timeoutMilliseconds),
        std::shared_ptr<std::vector<std::wstring>>(new std::vector<std::wstring>(nativeSkipFiles)),
        Management::ImageStore::CopyFlag::FromPublicApi(copyFlag),
        checkMarkFile != 0);
    
    if (!error.IsSuccess())
    {
        Trace.WriteInfo(TraceComponent, "CopyContent returning error {0}", error);
    }

    return ComUtility::OnPublicApiReturn(std::move(error));
}

HRESULT ComNativeImageStoreClient::BeginCopyContent(
    LPCWSTR,
    LPCWSTR,
    FABRIC_STRING_LIST *,
    FABRIC_IMAGE_STORE_COPY_FLAG,
    BOOLEAN,
    DWORD,
    IFabricAsyncOperationCallback *,
    IFabricAsyncOperationContext **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::EndCopyContent(
    IFabricAsyncOperationContext *)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::DownloadContent(
    LPCWSTR remoteSource, 
    LPCWSTR localDestination, 
    DWORD timeoutMilliseconds,
    FABRIC_IMAGE_STORE_COPY_FLAG copyFlag)
{
    return this->DownloadContent2(
        remoteSource,
        localDestination,
        NULL,
        timeoutMilliseconds,
        copyFlag);
}

HRESULT ComNativeImageStoreClient::DownloadContent2(
    LPCWSTR remoteSource, 
    LPCWSTR localDestination, 
    IFabricNativeImageStoreProgressEventHandler const * progressHandler,
    DWORD timeoutMilliseconds,
    FABRIC_IMAGE_STORE_COPY_FLAG copyFlag)
{
    std::wstring dest;
    auto hr = StringUtility::LpcwstrToWstring(localDestination, false, dest);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    std::wstring src;
    hr = StringUtility::LpcwstrToWstring(remoteSource, false, src);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto error = client_->DownloadContent(
        src,
        dest,
        ComProxyNativeImageStoreProgressEventHandler::Create(progressHandler),
        this->GetTimeSpan(timeoutMilliseconds),
        Management::ImageStore::CopyFlag::FromPublicApi(copyFlag));
    return ComUtility::OnPublicApiReturn(std::move(error));
}

HRESULT ComNativeImageStoreClient::ListContent(
    LPCWSTR remoteLocation,
    DWORD timeoutMilliseconds,
    IFabricStringListResult ** result)
{
    std::wstring location;
    auto hr = StringUtility::LpcwstrToWstring(remoteLocation, true, location);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    Management::FileStoreService::StoreContentInfo content;
    auto error = client_->ListContent(
        location,
        true,
        this->GetTimeSpan(timeoutMilliseconds),
        content);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(error));
    }
    else
    {
        StringCollection innerResult;
        if (content.StoreFiles.size() > 0)
        {
            for (auto ix = 0; ix != content.StoreFiles.size(); ++ix)
            {
                innerResult.push_back(content.StoreFiles[ix].StoreRelativePath);
            }
        }

        return ComStringCollectionResult::ReturnStringCollectionResult(std::move(innerResult), result);
    }
}

HRESULT ComNativeImageStoreClient::ListPagedContent(
    FABRIC_IMAGE_STORE_LIST_DESCRIPTION const* listDescription,
    DWORD timeoutMilliseconds,
    FABRIC_IMAGE_STORE_PAGED_RELATIVEPATH_QUERY_RESULT ** result)
{
    Management::ImageStore::ImageStoreListDescription listDesc;
    ErrorCode error = listDesc.FromPublicApi(*listDescription);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    Management::FileStoreService::StorePagedContentInfo content;
    error = client_->ListPagedContent(
        listDesc,
        this->GetTimeSpan(timeoutMilliseconds),
        content);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(std::move(error));
    }
    else
    {
        std::vector<std::wstring> relativePaths;
        if (content.StoreFiles.size() > 0)
        {
            for (auto ix = 0; ix != content.StoreFiles.size(); ++ix)
            {
                relativePaths.push_back(content.StoreFiles[ix].StoreRelativePath);
            }
        }

        auto filePaths = this->heap_.AddItem<FABRIC_STRING_LIST>();
        StringList::ToPublicAPI(this->heap_, relativePaths, filePaths);
        *result = this->heap_.AddItem<FABRIC_IMAGE_STORE_PAGED_RELATIVEPATH_QUERY_RESULT>().GetRawPointer();
        (*result)->Files = filePaths.GetRawPointer();
        (*result)->ContinuationToken = this->heap_.AddString(content.ContinuationToken);
        return ComUtility::OnPublicApiReturn(S_OK);
    }
}

HRESULT ComNativeImageStoreClient::ListContentWithDetails(
    /* [in] */ LPCWSTR remoteLocation,
    /* [in] */ BOOLEAN isRecursive,
    /* [in] */ DWORD timeoutMilliseconds,
    /* [out] */ FABRIC_IMAGE_STORE_CONTENT_QUERY_RESULT ** result)
{
    std::wstring location;
    auto hr = StringUtility::LpcwstrToWstring(remoteLocation, true, location);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    Management::FileStoreService::StoreContentInfo content;
    auto error = client_->ListContent(
        location,
        isRecursive != 0,
        this->GetTimeSpan(timeoutMilliseconds),
        content);

    if (!error.IsSuccess())
    {
        Trace.WriteInfo(TraceComponent, "ListContentWithDetails returning error {0}", error);
        return ComUtility::OnPublicApiReturn(std::move(error));
    }
    else
    {
        *result = this->heap_.AddItem<FABRIC_IMAGE_STORE_CONTENT_QUERY_RESULT>().GetRawPointer();
        Common::ReferencePointer<FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_LIST> fileList = this->heap_.AddItem<FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_LIST>();
        Common::ReferencePointer<FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_LIST> folderList = this->heap_.AddItem<FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_LIST>();

        ComConversionUtility::ToPublicList<Management::FileStoreService::StoreFileInfo, FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_ITEM, FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_LIST>(
            heap_, std::move(content.get_StoreFiles()), *fileList);

        ComConversionUtility::ToPublicList<Management::FileStoreService::StoreFolderInfo, FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_ITEM, FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_LIST>(
            heap_, std::move(content.get_StoreFolders()), *folderList);

        (*result)->Files = fileList.GetRawPointer();
        (*result)->Folders = folderList.GetRawPointer();
        return ComUtility::OnPublicApiReturn(S_OK);
    }
}

HRESULT ComNativeImageStoreClient::ListPagedContentWithDetails(
    /* [in] */ const FABRIC_IMAGE_STORE_LIST_DESCRIPTION * listDescription,
    /* [in] */ DWORD timeoutMilliseconds,
    /* [out] */ FABRIC_IMAGE_STORE_PAGED_CONTENT_QUERY_RESULT ** result)
{
    Management::ImageStore::ImageStoreListDescription listDesc;
    ErrorCode error = listDesc.FromPublicApi(*listDescription);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(E_POINTER);
    }

    Trace.WriteInfo(
        TraceComponent,
        "ListContentWithDetails RemoteLocation:{0}, ContinuationToken:{1}, IsRecursive:{2}",
        listDesc.RemoteLocation,
        listDesc.ContinuationToken,
        listDesc.IsRecursive);

    Management::FileStoreService::StorePagedContentInfo content;
    error = client_->ListPagedContent(
        listDesc,
        this->GetTimeSpan(timeoutMilliseconds),
        content);

    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }
    else
    {
        *result = this->heap_.AddItem<FABRIC_IMAGE_STORE_PAGED_CONTENT_QUERY_RESULT>().GetRawPointer();
        Common::ReferencePointer<FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_LIST> fileList = this->heap_.AddItem<FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_LIST>();
        Common::ReferencePointer<FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_LIST> folderList = this->heap_.AddItem<FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_LIST>();

        ComConversionUtility::ToPublicList<Management::FileStoreService::StoreFileInfo, FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_ITEM, FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_LIST>(
            heap_, std::move(content.get_StoreFiles()), *fileList);

        ComConversionUtility::ToPublicList<Management::FileStoreService::StoreFolderInfo, FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_ITEM, FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_LIST>(
            heap_, std::move(content.get_StoreFolders()), *folderList);

        (*result)->Files = fileList.GetRawPointer();
        (*result)->Folders = folderList.GetRawPointer();
        (*result)->ContinuationToken = this->heap_.AddString(content.ContinuationToken);
        return ComUtility::OnPublicApiReturn(S_OK);
    }
}

HRESULT ComNativeImageStoreClient::BeginListContent(
    LPCWSTR,
    BOOLEAN,
    DWORD,
    IFabricAsyncOperationCallback *,
    IFabricAsyncOperationContext **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::EndListContent(
    IFabricAsyncOperationContext *,
    FABRIC_IMAGE_STORE_CONTENT_QUERY_RESULT **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::BeginListPagedContent(
    const FABRIC_IMAGE_STORE_LIST_DESCRIPTION *,
    DWORD,
    IFabricAsyncOperationCallback *,
    IFabricAsyncOperationContext **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::EndListPagedContent(
    IFabricAsyncOperationContext *,
    FABRIC_IMAGE_STORE_PAGED_CONTENT_QUERY_RESULT **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::DoesContentExist(
    LPCWSTR remoteLocation, 
    DWORD timeoutMilliseconds,
    BOOLEAN * result)
{
    if (result == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    std::wstring location;
    auto hr = StringUtility::LpcwstrToWstring(remoteLocation, false, location);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    bool innerResult = false;
    auto error = client_->DoesContentExist(
        location, 
        this->GetTimeSpan(timeoutMilliseconds),
        innerResult);

    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(std::move(error)); }

    *result = innerResult;

    return S_OK;
}

HRESULT ComNativeImageStoreClient::DeleteContent(
    LPCWSTR remoteLocation,
    DWORD timeoutMilliseconds)
{
    std::wstring location;
    auto hr = StringUtility::LpcwstrToWstring(remoteLocation, false, location);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto error = client_->DeleteContent(location, this->GetTimeSpan(timeoutMilliseconds));
    return ComUtility::OnPublicApiReturn(std::move(error));
}

HRESULT ComNativeImageStoreClient::BeginDeleteContent(
    LPCWSTR,
    DWORD,
    IFabricAsyncOperationCallback *,
    IFabricAsyncOperationContext **)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

HRESULT ComNativeImageStoreClient::EndDeleteContent(
    IFabricAsyncOperationContext *)
{
    //to be implemented at the item #7202109
    return ComUtility::OnPublicApiReturn(ErrorCodeValue::NotImplemented);
}

Common::TimeSpan ComNativeImageStoreClient::GetTimeSpan(DWORD timeoutMilliseconds)
{
    return timeoutMilliseconds == UINT32_MAX ? Common::TimeSpan::MaxValue : TimeSpan::FromMilliseconds(static_cast<double>(timeoutMilliseconds));
}
