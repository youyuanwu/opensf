// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ClientRequestTypes.h"
#include "HealthReportingTypes.h"
#include "ClientServerTransport/ClientServerRequestMessage_TransportMessageWrapper.h"

import std;
import opensf.common.tracing;

namespace Client
{
    using namespace Common;
    using namespace Transport;
    
    ClientHealthReporting::ClientHealthReporting(
        ComponentRoot const & root,
        /* [in] */ FabricClientImpl &client,
        std::wstring const & traceContext)
        : RootedObject(root)
        , healthReportTransportUPtr_()
        , healthClient_()
        , client_(client)
        , traceContext_(traceContext)
    {
    }

    ErrorCode ClientHealthReporting::OnOpen()
    {
        healthReportTransportUPtr_ = std::make_unique<FabricClientHealthReportTransport>(get_Root(), client_);

        healthClient_ = std::make_shared<HealthReportingComponent>(
            *healthReportTransportUPtr_,
            FabricClientInternalSettingsHolder(client_),
            traceContext_);

        return healthClient_->Open();
    }

    ErrorCode ClientHealthReporting::OnClose()
    {
        return healthClient_->Close();
    }

    void ClientHealthReporting::OnAbort()
    {
        healthClient_->Abort();
    }

    ClientHealthReporting::FabricClientHealthReportTransport::FabricClientHealthReportTransport(
        ComponentRoot const & root,
        /* [in] */ FabricClientImpl &client)
        : HealthReportingTransport(root)
        , client_(client)
    {
    }

    AsyncOperationSPtr ClientHealthReporting::FabricClientHealthReportTransport::BeginReport(
        Transport::MessageUPtr && message,
        Common::TimeSpan timeout,
        Common::AsyncCallback const & callback,
        Common::AsyncOperationSPtr const & parent)
    {
        return client_.BeginInternalForwardToService(
            std::move(ClientServerRequestMessageTransportMessageWrapper::Create(std::move(message))),
            timeout,
            callback,
            parent);
    }

    ErrorCode ClientHealthReporting::FabricClientHealthReportTransport::EndReport(
        AsyncOperationSPtr const & operation,
        /* [out] */ Transport::MessageUPtr & reply)
    {
        ClientServerReplyMessageUPtr replyMsg;
        ErrorCode error = client_.EndInternalForwardToService(operation, replyMsg);
        if (error.IsSuccess())
        {
            reply = std::move(replyMsg->GetTcpMessage());
        }
        return error;
    }
}
