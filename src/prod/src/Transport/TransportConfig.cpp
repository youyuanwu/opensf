// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#if defined(PLATFORM_UNIX)
#include "Common/Common.h"
#include "Transport/TransportConfig.h"
#else
#include "stdafx.h"
#endif

namespace Transport
{
    using namespace Common;

    DEFINE_SINGLETON_COMPONENT_CONFIG(TransportConfig)
}
