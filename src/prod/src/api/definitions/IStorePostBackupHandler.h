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
            FABRIC_STORE_BACKUP_INFO const & info,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndPostBackup(
            Common::AsyncOperationSPtr const & operation,
            bool & status) = 0;
    };
}
