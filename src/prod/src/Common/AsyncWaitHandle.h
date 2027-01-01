// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include "Common/AsyncOperationFwd.h"
#include "Common/WaitHandle.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"

namespace Common
{
    class TimeSpan;

    template<bool ManualReset>
    class AsyncWaitHandle : public WaitHandle<ManualReset>
    {
        DENY_COPY(AsyncWaitHandle)

    public:
        AsyncWaitHandle(bool initialState = false, std::wstring const & eventName = L"");
        ~AsyncWaitHandle() override;

        Common::AsyncOperationSPtr BeginWaitOne(
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        Common::ErrorCode EndWaitOne(
            Common::AsyncOperationSPtr const & operation);

    private:
        void OnClose() override;
        void OnSetEvent() override;

        struct WaitState;
        class WaitAsyncOperation;
        std::shared_ptr<WaitState> state_;
    };

    using AsyncAutoResetEvent = AsyncWaitHandle<false>;
    using AsyncManualResetEvent = AsyncWaitHandle<true>;
}
