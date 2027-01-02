// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <ktl.h>
import opensf.ktl.stream;
#include "data/utilities/IDisposable.h"

namespace Data
{
    namespace Log
    {
        struct ILogicalLogReadStream
            : public ktl::io::KStream
            , public Utilities::IDisposable
        {
            K_SHARED_INTERFACE(ILogicalLogReadStream);

        public:

            virtual std::int64_t GetLength() const = 0;
        };
    }
}
