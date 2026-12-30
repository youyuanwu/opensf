// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AsyncOperationFwd.h"
#include "Common/ErrorCode.h"

import std;
import opensf.fabrictypes;
import opensf.store.lifecycle;

using namespace Common;

namespace Store
{
    ErrorCode ReplicatedStore::ChangeRoleAsyncOperation::End(AsyncOperationSPtr const & operation, /* [out] */ ::FABRIC_REPLICA_ROLE & newRole)
    {
        auto casted = AsyncOperation::End<ChangeRoleAsyncOperation>(operation);

        if (casted->Error.IsSuccess())
        {
            newRole = casted->newRole_;
        }

        return casted->Error;
    }
}
