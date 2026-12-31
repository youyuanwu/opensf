// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ByteBufferTypes.h"
#include "Common/File.h"
#include "ClientRequestTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace ServiceModel;
using namespace Client;
using namespace Management::ClusterManager;
using namespace Transport;  

StringLiteral const TraceComponent("Client.CreateContainerApplication");

FabricClientImpl::CreateContainerAppAsyncOperation::CreateContainerAppAsyncOperation(
    FabricClientImpl &client,
    std::wstring const &deploymentName,
    std::wstring const &composeFilePath,
    std::wstring const &overridesFilepath,
    std::wstring const &repositoryUserName,
    std::wstring const &repositoryPassword,
    bool isPasswordEncrypted,
    Common::ActivityId const& activityId,
    TimeSpan const timeout,
    AsyncCallback const& callback,
    AsyncOperationSPtr const& parent)
        : ClientAsyncOperationBase(
                client, 
                FabricActivityHeader(activityId), 
                ErrorCode(ErrorCodeValue::Success), 
                timeout, 
                callback, 
                parent)
        , deploymentName_(deploymentName)
        , composeFilePath_(composeFilePath)
        , overridesFilePath_(overridesFilepath)
        , repositoryUserName_(repositoryUserName)
        , repositoryPassword_(repositoryPassword)
        , isPasswordEncrypted_(isPasswordEncrypted)
        , composeFileContents_()
        , overridesFileContents_()
{
}

void FabricClientImpl::CreateContainerAppAsyncOperation::OnStartOperation(AsyncOperationSPtr const &thisSPtr)
{
    auto composeFile = File::open(composeFilePath_, {FileMode::Open, FileAccess::Read, FileShare::Read, FileAttributes::SequentialScan});
    auto error = File::ToError(composeFile);

    if (!error.IsSuccess())
    {
        WriteInfo(
            TraceComponent, 
            "{0}: Failed to open ComposeFile '{1}', Error: {2}", 
            this->ActivityId,
            composeFilePath_,
            error);

        TryComplete(thisSPtr, error);
        return;
    }

    File overridesFile;
    if (!overridesFilePath_.empty())
    {
        auto opened = File::open(overridesFilePath_, {.share = FileShare::Read, .attributes = FileAttributes::SequentialScan});
        error = File::ToError(opened);
        if (!error.IsSuccess())
        {
            WriteInfo(
                TraceComponent, 
                "{0}: Failed to open Overrides file - filename : '{1}', error : {2}", 
                this->ActivityId,
                composeFilePath_,
                error);

            TryComplete(thisSPtr, error);
            return;
        }
        overridesFile = std::move(*opened);
    }

    error = ReadFileContents(*composeFile, overridesFile);
    if (!error.IsSuccess())
    {
        TryComplete(thisSPtr, error);
        return;
    }

    auto asyncOperation = Client.BeginInnerCreateComposeDeployment(
        deploymentName_,
        std::move(this->composeFileContents_),
        std::move(this->overridesFileContents_),
        this->repositoryUserName_,
        this->repositoryPassword_,
        this->isPasswordEncrypted_,
        this->ActivityId,
        this->RemainingTime,
        [this](AsyncOperationSPtr const operation)
        {
            this->OnCreateContainerAppComplete(operation, false);
        },
        thisSPtr);

    OnCreateContainerAppComplete(asyncOperation, true);
}

void FabricClientImpl::CreateContainerAppAsyncOperation::OnCreateContainerAppComplete(AsyncOperationSPtr const& operation, bool expectedCompletedSynchronously)
{
    if (expectedCompletedSynchronously != operation->CompletedSynchronously)
    {
        return;
    }

    auto error = this->Client.EndInnerCreateComposeDeployment(operation);
    TryComplete(operation->Parent, error);
}

ErrorCode FabricClientImpl::CreateContainerAppAsyncOperation::ReadFileContents(File &composeFile, File &overridesFile)
{
    auto length = composeFile.size();
    if (!length) { return File::ToError(length.error()); }
    auto composeFileSize = *length;
    std::uint64_t overridesFileSize = 0;
    if (overridesFile.IsValid())
    {
        auto overridesLength = overridesFile.size();
        if (!overridesLength) { return File::ToError(overridesLength.error()); }
        overridesFileSize = *overridesLength;
    }

    std::size_t totalSize = 0;
    if (__builtin_add_overflow(composeFileSize, overridesFileSize, &totalSize) ||
        (totalSize > INT_MAX) ||
        (totalSize > Utility::GetMessageContentThreshold()))
    {
        WriteInfo(
            TraceComponent, 
            "{0}: Total file sizes exceed the max message size threshold - ComposeFileSize - {1}, OverridesFileSize - {2}, Threshold - {3}",
            this->ActivityId,
            composeFileSize,
            overridesFileSize,
            Utility::GetMessageContentThreshold());

        return ErrorCodeValue::MessageTooLarge;
    }

    composeFileContents_.resize(composeFileSize);
    auto read = composeFile.read_exact(composeFileContents_);
    if (!read) { return File::ToError(read.error()); }
    if (overridesFile.IsValid())
    {
        overridesFileContents_.resize(overridesFileSize);
        return File::ToError(overridesFile.read_exact(overridesFileContents_));
    }
    return ErrorCodeValue::Success;
}

ErrorCode FabricClientImpl::CreateContainerAppAsyncOperation::End(AsyncOperationSPtr const &operation)
{
    auto casted = AsyncOperation::End<CreateContainerAppAsyncOperation>(operation);
    return casted->Error;
}

