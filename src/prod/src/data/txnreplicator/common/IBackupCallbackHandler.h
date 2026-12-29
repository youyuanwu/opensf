// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct IBackupCallbackHandler
    {
        K_SHARED_INTERFACE(IBackupCallbackHandler)

    public:
        virtual ktl::Awaitable<bool> UploadBackupAsync(
            BackupInfo backupInfo,
            ktl::CancellationToken const & cancellationToken) = 0;
    };
}
