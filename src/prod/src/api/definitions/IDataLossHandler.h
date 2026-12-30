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
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & state) = 0;

        virtual Common::ErrorCode EndOnDataLoss(
            Common::AsyncOperationSPtr const & asyncOperation,
            bool & isStateChanged) = 0;
    };
}
