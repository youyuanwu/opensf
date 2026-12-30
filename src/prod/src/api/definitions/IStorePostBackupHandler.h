// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Api
{
    class IStorePostBackupHandler
    {
    public:
        virtual ~IStorePostBackupHandler() {};

        virtual Common::AsyncOperationSPtr BeginPostBackup(
            /* [in] */ FABRIC_STORE_BACKUP_INFO const & info,
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndPostBackup(
            /* [in] */ Common::AsyncOperationSPtr const & operation,
            /* [out] */ bool & status) = 0;
    };
}
