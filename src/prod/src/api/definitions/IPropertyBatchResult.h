// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Api
{
    class IPropertyBatchResult
    {
    public:
        virtual ~IPropertyBatchResult() {};

        virtual Common::Win32ULong GetFailedOperationIndexInRequest() = 0;

        virtual Common::ErrorCode GetError() = 0;

        virtual Common::ErrorCode GetProperty(
            /* [in] */ Common::Win32ULong operationIndexInRequest,
            /* [out] */ Naming::NamePropertyResult &) = 0;
    };
}
