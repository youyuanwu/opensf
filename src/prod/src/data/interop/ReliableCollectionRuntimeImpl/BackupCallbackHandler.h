// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
class BackupCallbackHandler
    : public KObject<BackupCallbackHandler>
    , public KShared<BackupCallbackHandler>
    , public TxnReplicator::IBackupCallbackHandler
{
    K_FORCE_SHARED(BackupCallbackHandler);
    K_SHARED_INTERFACE_IMP(IBackupCallbackHandler);

public:
    static HRESULT Create(
        KAllocator& allocator,
        fnUploadAsync uploadAsyncCallback,
        void* uploadAsyncCallbackContext_,
        BackupCallbackHandler::SPtr& result);

    static HRESULT Create(
        KAllocator& allocator,
        fnUploadAsync2 uploadAsyncCallback,
        void* uploadAsyncCallbackContext_,
        BackupCallbackHandler::SPtr& result);

    ktl::Awaitable<bool> UploadBackupAsync(
        TxnReplicator::BackupInfo backupInfo,
        ktl::CancellationToken const & cancellationToken);
private:
    BackupCallbackHandler(
        fnUploadAsync uploadAsyncCallback,
        void* uploadAsyncCallbackContext);

    BackupCallbackHandler(
        fnUploadAsync2 uploadAsyncCallback,
        void* uploadAsyncCallbackContext);

    void SetResult(bool result);
    fnUploadAsync uploadAsyncCallback_;
    fnUploadAsync2 uploadAsyncCallback2_;
    void* uploadAsyncCallbackContext_;
    ktl::AwaitableCompletionSource<bool>::SPtr acsSPtr_;
};

