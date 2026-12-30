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
            FabricClientImpl & client,
            Common::NamingUri const& associatedName,
            ClientServerRequestMessageUPtr && message,
            Common::TimeSpan timeout,
            Common::AsyncCallback const& callback,
            Common::AsyncOperationSPtr const& parent,
            Common::ErrorCode && passThroughError = Common::ErrorCode::Success());

        static Common::ErrorCode End(
            Common::AsyncOperationSPtr const & asyncOperation,
            ClientServerReplyMessageUPtr & reply);

        static Common::ErrorCode End(
            Common::AsyncOperationSPtr const & asyncOperation,
            ClientServerReplyMessageUPtr & reply,
            Common::ActivityId & activityId);

        static Common::ErrorCode End(
            Common::AsyncOperationSPtr const & asyncOperation,
            ClientServerReplyMessageUPtr & reply,
            Common::NamingUri & associatedName,
            Transport::FabricActivityHeader & activityHeader);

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
