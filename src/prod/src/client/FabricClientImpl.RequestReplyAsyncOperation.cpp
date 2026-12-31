// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ClientRequestTypes.h"
#include "Transport/ClientRoleHeader.h"

import std;
import opensf.common.tracing;

namespace Client
{
    using namespace Common;
    using namespace Transport;
    using namespace ClientServerTransport;

    FabricClientImpl::RequestReplyAsyncOperation::RequestReplyAsyncOperation(
        /* [in] */ FabricClientImpl & client,
        /* [in] */ NamingUri const& associatedName,
        /* [in][optional] */ ClientServerRequestMessageUPtr && message,
        /* [in] */ TimeSpan timeout,
        /* [in] */ AsyncCallback const& callback,
        /* [in] */ AsyncOperationSPtr const& parent,
        /* [in][optional] */ ErrorCode && passThroughError)
        : ClientAsyncOperationBase(
            client, 
            message ? Transport::FabricActivityHeader(message->ActivityId) : FabricActivityHeader(Guid::Empty()),
            std::move(passThroughError),
            timeout, 
            callback, 
            parent)
        , message_(std::move(message))
        , reply_()
        , associatedName_(associatedName)
    {
        this->Trace.RequestReplyCtor(
            this->TraceContext,
            this->ActivityId,
            timeout);
    }

    ErrorCode FabricClientImpl::RequestReplyAsyncOperation::End(
        AsyncOperationSPtr const & asyncOperation,
        /* [out] */ ClientServerReplyMessageUPtr & reply)
    {
        auto casted = AsyncOperation::End<RequestReplyAsyncOperation>(asyncOperation); 

        if (casted->Error.IsSuccess())
        {
            reply = std::move(casted->reply_);
        }

        return casted->Error;
    }

    ErrorCode FabricClientImpl::RequestReplyAsyncOperation::End(
        AsyncOperationSPtr const & asyncOperation,
        /* [out] */ ClientServerReplyMessageUPtr & reply,
        /* [out] */ Common::ActivityId & activityId)
    {
        auto casted = AsyncOperation::End<RequestReplyAsyncOperation>(asyncOperation); 

        if (casted->Error.IsSuccess())
        {
            reply = std::move(casted->reply_);
        }

        activityId = casted->ActivityId;
        return casted->Error;
    }

    ErrorCode FabricClientImpl::RequestReplyAsyncOperation::End(
        AsyncOperationSPtr const & asyncOperation,
        /* [out] */ ClientServerReplyMessageUPtr & reply,
        /* [out] */ NamingUri & associatedName,
        /* [out] */ FabricActivityHeader & activityHeader)
    {
        auto casted = AsyncOperation::End<RequestReplyAsyncOperation>(asyncOperation); 

        if (casted->Error.IsSuccess())
        {
            reply = std::move(casted->reply_);
        }

        associatedName = std::move(casted->associatedName_);
        activityHeader = std::move(casted->ActivityHeader);
        return casted->Error;
    }

    void FabricClientImpl::RequestReplyAsyncOperation::OnStartOperation(AsyncOperationSPtr const & thisSPtr)
    {
        if (this->Client.IsOpened())
        {
            this->SendRequest(thisSPtr);
        }
        else
        {
            ErrorCode error(ErrorCodeValue::ObjectClosed);
            this->Trace.EndRequestFail(this->TraceContext, this->ActivityId, error);
            this->TryComplete(thisSPtr, error);
        }
    }

    void FabricClientImpl::RequestReplyAsyncOperation::SendRequest(AsyncOperationSPtr const & thisSPtr)
    {
        if (this->Client.role_ != RoleMask::None && this->Client.IsClientRoleAuthorized)
        {
            message_->Headers.Replace(ClientRoleHeader(this->Client.role_));
        }

        auto inner = this->Client.Connection->BeginSendToGateway(
            std::move(message_),
            this->RemainingTime,
            [this] (AsyncOperationSPtr const & operation) 
            { 
                this->OnSendRequestComplete(operation, false);
            },
            thisSPtr);
        this->OnSendRequestComplete(inner, true);
    }

    void FabricClientImpl::RequestReplyAsyncOperation::OnSendRequestComplete(
        AsyncOperationSPtr const & operation,
        bool expectedCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectedCompletedSynchronously) { return; }

        ClientServerReplyMessageUPtr reply;
        auto error = this->Client.Connection->EndSendToGateway(operation, reply);

        if (error.IsSuccess())
        {
            reply_ = std::move(reply);
        }
        else
        {
            if (LruClientCacheManager::ErrorIndicatesInvalidService(error.ReadValue()))
            {
                this->Client.Cache.ClearCacheEntriesWithName(associatedName_, this->ActivityId);
            }

            if (error.IsError(ErrorCodeValue::NodeIsStopped))
            {   
                this->Client.Connection->ForceDisconnect();

                // If the current node is in zombie mode, then disconnect and let
                // the connection manager connect to a different node.
                // Return a generic retryable error to the application.
                //
                error = ErrorCodeValue::OperationCanceled;
            }
        }

        this->TryComplete(operation->Parent, error);
    }
}
