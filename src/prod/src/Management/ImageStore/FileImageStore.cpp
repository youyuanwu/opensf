// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AccessToken.h"
#include "Common/SecurityUtility.h"
#include "ImageStoreTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management;
using namespace ImageModel;
using namespace ImageStore;
using namespace FileStoreService;

StringLiteral const FileImageStoreLiteral("FileImageStore");
GlobalWString FileImageStore::SchemaTag = make_global<std::wstring>(L"file:");

FileImageStore::FileImageStore(    
    std::wstring const & rootUri,
    std::wstring const & cacheUri,
    std::wstring const & localRoot,
    ImageStoreAccessDescriptionUPtr && accessDescription)
    : IImageStore(localRoot, cacheUri)
    , rootUri_(RemoveSchemaTag(rootUri))
    , accessDescription_(std::move(accessDescription))
{    
    markFile_ = std::wstring(L"");
}

std::wstring FileImageStore::GetRemoteFileName(std::wstring const & tag)
{
    return Path::Combine(rootUri_, tag);
}

std::wstring FileImageStore::RemoveSchemaTag(std::wstring const & uri)
{
    return uri.substr(FileImageStore::SchemaTag->size());
}

ErrorCode FileImageStore::OnRemoveObjectFromStore(
    std::vector<std::wstring> const & objects,
    Common::TimeSpan const timeout)
{
    std::vector<std::wstring> objectsToDelete;
    for (std::size_t i = 0; i < objects.size(); i++)
    {
        objectsToDelete.push_back(GetRemoteFileName(objects[i]));
    }

    ImpersonationContextUPtr impersonationContext;
    if(accessDescription_)
    {        
        auto error = accessDescription_->AccessToken->Impersonate(impersonationContext);
        if(!error.IsSuccess()) { return error; }
    }

    return DeleteObjects(objectsToDelete, timeout);
}

ErrorCode FileImageStore::OnDownloadFromStore(
    std::vector<std::wstring> const & remoteObjects,
    std::vector<std::wstring> const & localObjects,
    std::vector<CopyFlag::Enum> const & flags,
    Common::TimeSpan const timeout)
{           
    TimeoutHelper timeoutHelper(timeout);

    std::vector<std::wstring> remoteFileNames;
    std::vector<std::wstring> localFileNames;
    std::vector<bool> checkMakeFiles;
    std::vector<std::shared_ptr<std::vector<std::wstring>>> skipFiles;

    for(std::size_t i = 0; i < remoteObjects.size(); i++)
    {
        remoteFileNames.push_back(GetRemoteFileName(remoteObjects[i]));        
        localFileNames.push_back(GetLocalFileNameForDownload(localObjects[i]));   
        checkMakeFiles.push_back(false);
        skipFiles.push_back(nullptr);
    }
    
    if(accessDescription_ && !accessDescription_->HasWriteAccess)
    {                
        std::unique_ptr<ResourceHolder<std::wstring>> directoryHolder;
        auto error = CreateAndAclTempDirectory(
            accessDescription_->Sid,
            Common::FileAccess::ReadWrite,
            directoryHolder);
        if(!error.IsSuccess()) { return error; }

        std::vector<std::wstring> tempLocalFileNames;
        for(std::size_t i = 0; i < remoteObjects.size(); i++)
        {
            tempLocalFileNames.push_back(Path::Combine(directoryHolder->Value, remoteObjects[i]));
        }

        // Copy to temp location from the remote store as impersonated user
        {
            ImpersonationContextUPtr impersonationContext;
            error = accessDescription_->AccessToken->Impersonate(impersonationContext);
            if(!error.IsSuccess()) { return error; }

            error = CopyObjects(remoteFileNames, tempLocalFileNames, skipFiles, flags, checkMakeFiles, timeoutHelper.GetRemainingTime());
            if(!error.IsSuccess()) { return error; }
        }        

        // copy from temp location to local destination folder
        return CopyObjects(tempLocalFileNames, localFileNames, skipFiles, flags, checkMakeFiles, timeoutHelper.GetRemainingTime());
    }

    ImpersonationContextUPtr impersonationContext;
    if(accessDescription_)
    {
        // The ImpersonateUser has write access to the local destination
        auto error = accessDescription_->AccessToken->Impersonate(impersonationContext);
        if(!error.IsSuccess()) { return error; }
    }

    return CopyObjects(remoteFileNames, localFileNames, skipFiles, flags, checkMakeFiles, timeoutHelper.GetRemainingTime());
}

ErrorCode FileImageStore::OnUploadToStore(
    std::vector<std::wstring> const & remoteObjects,
    std::vector<std::wstring> const & localObjects,
    std::vector<CopyFlag::Enum> const & flags,
    Common::TimeSpan const timeout)
{
    TimeoutHelper timeoutHelper(timeout);

    std::vector<std::wstring> remoteFileNames;
    std::vector<std::wstring> localFileNames;
    std::vector<bool> checkMakeFiles;
    std::vector<std::shared_ptr<std::vector<std::wstring>>> skipFiles;

    for(std::size_t i = 0; i < remoteObjects.size(); i++)
    {
        remoteFileNames.push_back(GetRemoteFileName(remoteObjects[i]));
        localFileNames.push_back(GetLocalFileNameForUpload(localObjects[i]));
        checkMakeFiles.push_back(false);
        skipFiles.push_back(nullptr);
    }

    if(accessDescription_ && !accessDescription_->HasReadAccess)
    {
        std::unique_ptr<ResourceHolder<std::wstring>> directoryHolder;
        auto error = CreateAndAclTempDirectory(            
            accessDescription_->Sid,
            Common::FileAccess::ReadWrite,
            directoryHolder);
        if(!error.IsSuccess()) { return error; }

        std::vector<std::wstring> tempLocalFileNames;
        for(std::size_t i = 0; i < remoteObjects.size(); i++)
        {
            tempLocalFileNames.push_back(Path::Combine(directoryHolder->Value, remoteObjects[i]));
        }        

        // Copy to temp location from local source
        error = CopyObjects(localFileNames, tempLocalFileNames, skipFiles, flags, checkMakeFiles, timeoutHelper.GetRemainingTime());
        if(!error.IsSuccess()) { return error; }        
        
        {
            ImpersonationContextUPtr impersonationContext;
            error = accessDescription_->AccessToken->Impersonate(impersonationContext);
            if(!error.IsSuccess()) { return error; }        

            // copy from temp location to remote store as impersonated user
            return CopyObjects(tempLocalFileNames, remoteFileNames, skipFiles, flags, checkMakeFiles, timeoutHelper.GetRemainingTime());
        }        
    }

    ImpersonationContextUPtr impersonationContext;
    if(accessDescription_)
    {
        // The ImpersonateUser has read access to the local source
        auto error = accessDescription_->AccessToken->Impersonate(impersonationContext);
        if(!error.IsSuccess()) { return error; }
    }

    return CopyObjects(localFileNames, remoteFileNames, skipFiles, flags, checkMakeFiles, timeoutHelper.GetRemainingTime());
}

ErrorCode FileImageStore::OnDoesContentExistInStore(
    std::vector<std::wstring> const & remoteObjects,
    Common::TimeSpan const timeout,
    /* [out] */ std::map<std::wstring, bool> & objectExistsMap)
{
    TimeoutHelper timeoutHelper(timeout);

    ImpersonationContextUPtr impersonationContext;
    if(accessDescription_)
    {
        auto error = accessDescription_->AccessToken->Impersonate(impersonationContext);
        if(!error.IsSuccess()) { return error; }
    }

    for(auto iter = remoteObjects.begin(); iter != remoteObjects.end(); ++iter)
    {
        if (timeoutHelper.GetRemainingTime() > Common::TimeSpan::Zero)
        {
            std::wstring fileName = GetRemoteFileName(*iter);
            objectExistsMap[*iter] = Directory::Exists(fileName) || File::Exists(fileName);
        }
        else
        {
            return ErrorCode(ErrorCodeValue::Timeout);
        }
    }

    return ErrorCodeValue::Success;
}

ErrorCode FileImageStore::CreateAndAclTempDirectory(    
    SidSPtr const & sid,
    Common::Win32ULong const accessMask,
    /* [out] */ std::unique_ptr<ResourceHolder<std::wstring>> & directoryHolder)
{
    std::wstring directoryName = File::GetTempFileNameW();
    if(!Directory::Exists(directoryName))
    {
        auto error = Directory::Create2(directoryName);
        if(!error.IsSuccess()) { return error; }

        directoryHolder = std::make_unique<ResourceHolder<std::wstring>>(
            directoryName,
            [](ResourceHolder<std::wstring> * thisPtr)
        {
            if(Directory::Exists(thisPtr->Value))
            {
                Directory::Delete(thisPtr->Value, true).ReadValue();
            }
        });

        error = SecurityUtility::UpdateFolderAcl(
            sid,
            directoryName,
            accessMask,
            TimeSpan::Zero);

        if(!error.IsSuccess()) { return error; }
    }
    else
    {
        return ErrorCode(ErrorCodeValue::AlreadyExists);
    }

    return ErrorCodeValue::Success;
}
