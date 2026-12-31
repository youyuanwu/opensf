// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>

namespace Api
{
    class IPropertyBatchResult
    {
    public:
        virtual ~IPropertyBatchResult() {};

        virtual std::uint32_t GetFailedOperationIndexInRequest() = 0;

        virtual Common::ErrorCode GetError() = 0;

        virtual Common::ErrorCode GetProperty(
            /* [in] */ std::uint32_t operationIndexInRequest,
            /* [out] */ Naming::NamePropertyResult &) = 0;
    };
}
