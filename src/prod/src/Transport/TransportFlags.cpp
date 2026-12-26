// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/flags.h"
#include "Common/Global.h"
#include "Common/TraceEvent.h"
#include "Transport/TransportFlags.h"

import opensf.common.tracing;

namespace Transport
{
    BEGIN_DEFINE_FLAG_CLASS( TransportFlags, DuplicateDetection, DuplicateDetection )

    DEFINE_FLAG( DuplicateDetection )

    END_DEFINE_FLAG_CLASS( )
};
