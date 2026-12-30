// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        struct ILogManager
            : public LogRecordLib::ILogManagerReadOnly
        {
            K_SHARED_INTERFACE(ILogManager);

        public:

            virtual ktl::Awaitable<void> FlushAsync(
                /* [in] */ KStringView const & initiator) = 0;

        };
    }
}
