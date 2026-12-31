// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Api
{
    class IServiceEndpointsVersion
    {
    public:
        virtual ~IServiceEndpointsVersion() {};

        virtual Common::Win32Long Compare(IServiceEndpointsVersion const & other) const = 0;

        virtual Reliability::GenerationNumber GetGeneration() const = 0; 

        virtual std::int64_t GetVersion() const = 0;
    };
}
