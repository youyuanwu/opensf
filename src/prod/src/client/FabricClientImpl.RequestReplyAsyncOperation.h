// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Client
{
    class FabricClientImpl::RequestReplyAsyncOperation : public FabricClientImpl::ClientAsyncOperationBase
    {
    public:
        RequestReplyAsyncOperation(
            /* [in] */ FabricClientImpl & client,
            /* [in] */ Common::NamingUri const& associatedName,
            /* [in] */ ClientServerRequestMessageUPtr && message,
            /* [in] */ Common::TimeSpan timeout,
            /* [in] */ Common::AsyncCallback const& callback,
            /* [in] */ Common::AsyncOperationSPtr const& parent,
            /* [in][optional] */ Common::ErrorCode && passThroughError = Common::ErrorCode::Success());

        static Common::ErrorCode End(
            Common::AsyncOperationSPtr const & asyncOperation,
            /* [out] */ ClientServerReplyMessageUPtr & reply);

        static Common::ErrorCode End(
            Common::AsyncOperationSPtr const & asyncOperation,
            /* [out] */ ClientServerReplyMessageUPtr & reply,
            /* [out] */ Common::ActivityId & activityId);

        static Common::ErrorCode End(
            Common::AsyncOperationSPtr const & asyncOperation,
            /* [out] */ ClientServerReplyMessageUPtr & reply,
            /* [out] */ Common::NamingUri & associatedName,
            /* [out] */ Transport::FabricActivityHeader & activityHeader);

    protected:
        virtual void OnStartOperation(Common::AsyncOperationSPtr const & thisSPtr);

    private:
        void SendRequest(
            Common::AsyncOperationSPtr const & thisSPtr);

        void OnSendRequestComplete(
            Common::AsyncOperationSPtr const & operation,
            bool expectedCompletedSynchronously);

        ClientServerRequestMessageUPtr message_;
        ClientServerReplyMessageUPtr reply_;
        Common::NamingUri associatedName_;
    };
}
