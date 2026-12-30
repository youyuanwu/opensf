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
        /* [in] */ KAllocator& allocator,
        /* [in] */ fnUploadAsync uploadAsyncCallback,
        /* [in] */ void* uploadAsyncCallbackContext_,
        /* [out] */ BackupCallbackHandler::SPtr& result);

    static HRESULT Create(
        /* [in] */ KAllocator& allocator,
        /* [in] */ fnUploadAsync2 uploadAsyncCallback,
        /* [in] */ void* uploadAsyncCallbackContext_,
        /* [out] */ BackupCallbackHandler::SPtr& result);

    ktl::Awaitable<bool> UploadBackupAsync(
        /* [in] */ TxnReplicator::BackupInfo backupInfo,
        /* [in] */ ktl::CancellationToken const & cancellationToken);
private:
    BackupCallbackHandler(
        /* [in] */ fnUploadAsync uploadAsyncCallback,
        /* [in] */ void* uploadAsyncCallbackContext);

    BackupCallbackHandler(
        /* [in] */ fnUploadAsync2 uploadAsyncCallback,
        /* [in] */ void* uploadAsyncCallbackContext);

    void SetResult(/* [in] */ bool result);
    fnUploadAsync uploadAsyncCallback_;
    fnUploadAsync2 uploadAsyncCallback2_;
    void* uploadAsyncCallbackContext_;
    ktl::AwaitableCompletionSource<bool>::SPtr acsSPtr_;
};

