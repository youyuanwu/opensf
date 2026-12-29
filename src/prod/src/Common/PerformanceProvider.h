// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#include <perflib.h>
#endif
#include "Common/Guid.h"

namespace Common
{
    class PerformanceProvider
    {
    public:
        PerformanceProvider(Guid const & providerId);
        ~PerformanceProvider(void);

        inline void * Handle() { return providerHandle_; }

    private:

        Guid providerId_;
        void * providerHandle_;
    };

    typedef std::shared_ptr<PerformanceProvider> PerformanceProviderSPtr;
}

