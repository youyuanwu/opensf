// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Transport
{
    class ListenSocket : public IListenSocket
    {
    public:
        ListenSocket(
            Common::Endpoint const & endpoint,
            AcceptCompleteCallback && acceptCompleteCallback,
            std::wstring const & traceId);

        ~ListenSocket() { Abort(); }

        Common::ErrorCode SubmitAccept() override;

    protected:
        Common::ErrorCode OnOpen() override;
        Common::ErrorCode OnClose() override;
        void OnAbort() override;

    private:
        struct AcceptState;
        std::shared_ptr<AcceptState> accept_;
    };
}
