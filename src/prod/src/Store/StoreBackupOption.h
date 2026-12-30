// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Win32Types.h"

namespace Store
{
    namespace StoreBackupOption
    {
        /// <summary>
        /// Backup options for the store.
        /// </summary>		
        enum Enum : Common::Win32ULong
        {
            Full = 1,
            Incremental = 2,
            TruncateLogsOnly = 3,			
            FirstValidEnum = Full,
            LastValidEnum = TruncateLogsOnly
        };

        Common::ErrorCode ToPublicApi(
            /* [in] */ StoreBackupOption::Enum storeBackupOption,
            /* [out] */ FABRIC_STORE_BACKUP_OPTION & backupOption);

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_STORE_BACKUP_OPTION backupOption,
            /* [out] */ StoreBackupOption::Enum & storeBackupOption);

        void WriteToTextWriter(/* [in] */ Common::TextWriter & w, Enum const & e);

        DECLARE_ENUM_STRUCTURED_TRACE(StoreBackupOption)
    };
};
