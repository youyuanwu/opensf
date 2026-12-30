// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace Api
{
    class IDataLossHandler
    {
    public:
        virtual ~IDataLossHandler() {};

        virtual Common::AsyncOperationSPtr BeginOnDataLoss(
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & state) = 0;

        virtual Common::ErrorCode EndOnDataLoss(
            /* [in] */ Common::AsyncOperationSPtr const & asyncOperation,
            /* [out] */ bool & isStateChanged) = 0;
    };
}
