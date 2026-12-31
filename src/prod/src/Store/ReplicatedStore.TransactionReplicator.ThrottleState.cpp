// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/EnumTrace.h"
#include "Common/EnumTraceMacros.h"
#include "ReplicatedStore.TransactionReplicator.ThrottleState.h"

import std;
import opensf.common.tracing;

using namespace std;

namespace Store
{
    namespace ReplicatedStoreTransactionReplicatorThrottleState
    {
        void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
        {
            switch (e)
            {
                case Uninitialized: w << "Uninitialized"; return;
                case Initialized: w << "Initialized"; return;
                case Started: w << "Started"; return;
                case Stopped: w << "Stopped"; return;
            }
            w << "ReplicatedStoreTransactionReplicatorThrottleState(" << static_cast<unsigned int>(e) << ')';
        }

        ENUM_STRUCTURED_TRACE( ReplicatedStoreTransactionReplicatorThrottleState, FirstValidEnum, LastValidEnum )
    }
}
