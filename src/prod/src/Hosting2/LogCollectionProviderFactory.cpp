// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentImports.h"
#include "Hosting2/ILogCollectionProvider.h"
#include "Hosting2/LogCollectionProviderFactory.h"

import std;

using namespace Common;
using namespace Hosting2;

// ********************************************************************************************************************
// LogCollectionProviderFactory::DummyLogCollectionProvider Implementation
//
class LogCollectionProviderFactory::DummyLogCollectionProvider : public ILogCollectionProvider
{
public:
    DummyLogCollectionProvider(ComponentRoot const & root, std::wstring const & nodePath)
        : ILogCollectionProvider(root, nodePath)
    {
    }

    AsyncOperationSPtr BeginAddLogPaths(
        std::wstring const & applicationId,
        std::vector<std::wstring> const & paths,
        TimeSpan const timeout,
        AsyncCallback const & callback, 
        AsyncOperationSPtr const & parent)
    {
        (void)applicationId;
        (void)paths;
        (void)timeout;
        return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
            ErrorCode(ErrorCodeValue::Success),
            callback, 
            parent);
    }

    ErrorCode EndAddLogPaths(AsyncOperationSPtr const & asyncOperation)
    {
        return CompletedAsyncOperation::End(asyncOperation);
    }

    // Remove log collection from the specified folder 
    // and all inner folders.
    AsyncOperationSPtr BeginRemoveLogPaths(
        std::wstring const & path,
        TimeSpan const timeout,
        AsyncCallback const & callback, 
        AsyncOperationSPtr const & parent)
    {
        (void)path;
        (void)timeout;
        return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
            ErrorCode(ErrorCodeValue::Success),
            callback, 
            parent);
    }

    ErrorCode EndRemoveLogPaths(AsyncOperationSPtr const & asyncOperation)
    {
        return CompletedAsyncOperation::End(asyncOperation);
    }

    void CleanupLogPaths(std::wstring const & path)
    {
        (void)path;
    }

    AsyncOperationSPtr OnBeginOpen(
        TimeSpan timeout,
        AsyncCallback const & callback, 
        AsyncOperationSPtr const & parent)
    {
        (void)timeout;
        return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
            ErrorCode(ErrorCodeValue::Success),
            callback, 
            parent);
    }

    ErrorCode OnEndOpen(AsyncOperationSPtr const & operation)
    {
        return CompletedAsyncOperation::End(operation);
    }

    AsyncOperationSPtr OnBeginClose(
        TimeSpan timeout,
        AsyncCallback const & callback, 
        AsyncOperationSPtr const & parent)
    {
        (void)timeout;
        return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
            ErrorCode(ErrorCodeValue::Success),
            callback, 
            parent);
    }

    ErrorCode OnEndClose(AsyncOperationSPtr const & operation)
    {
        return CompletedAsyncOperation::End(operation);
    }

    void OnAbort()
    {
        // Nothing to do
    }
};

ErrorCode LogCollectionProviderFactory::CreateLogCollectionProvider(
    ComponentRoot const & root,
    std::wstring const &,
    std::wstring const & nodePath,
    /* [out] */ std::unique_ptr<ILogCollectionProvider> & provider)
{
    // TODO: create correct provider based on the infrastructure
    provider = std::make_unique<DummyLogCollectionProvider>(root, nodePath);

    return ErrorCode(ErrorCodeValue::Success);
}
