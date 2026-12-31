// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Federation/VoteTypes.h"
#include "Federation/FederationMessage.h"
#include "Federation/FederationConfig.h"
#include "Federation/SeedNodeProxy.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace Federation;
using namespace LeaseWrapper;

StringLiteral const TraceTicketFile("TicketFile");

SeedNodeProxy::SeedNodeProxy(NodeConfig const & seedConfig, NodeId proxyId, bool shouldZeroTicketOnAbsentFile)
    :   VoteProxy(seedConfig.Id, proxyId, false),
        seedConfig_(seedConfig),
        shouldZeroTicketOnAbsentFile_(shouldZeroTicketOnAbsentFile), 
        store_()
{
}

SeedNodeProxy::SeedNodeProxy(NodeConfig const & seedConfig, NodeId proxyId)
    :   VoteProxy(seedConfig.Id, proxyId, false),
        seedConfig_(seedConfig),
        shouldZeroTicketOnAbsentFile_(true),
        store_()
{
}

SeedNodeProxy::~SeedNodeProxy()
{
    Abort();
}

ErrorCode SeedNodeProxy::OnAcquire(/* [in][out] */ NodeConfig & ownerConfig,
    Common::TimeSpan,
    bool,
    /* [out] */ VoteOwnerState & state)
{
    if (ProxyId != VoteId)
    {
        ownerConfig = seedConfig_;
        return ErrorCodeValue::OwnerExists;
    }

    std::wstring filePath = Path::Combine(ownerConfig.WorkingDir, VoteId.ToString() + L".tkt");

    auto file = File::open(filePath, {FileMode::OpenOrCreate, FileAccess::ReadWrite});
    auto error = File::ToError(file);

    if (!error.IsSuccess())
    {
        WriteError(TraceTicketFile,
            "{0} failed to open file {1}: {2}",
            VoteId, filePath, error);
        return ErrorCodeValue::VoteStoreAccessError;
    }

    store_ = std::move(*file);
    error = LoadTickets(state);
    if (!error.IsSuccess())
    {
        store_.close();
    }

    return error;
}

ErrorCode SeedNodeProxy::LoadTickets(/* [out] */ VoteOwnerState & state)
{
    FederationConfig & config = FederationConfig::GetConfig();
    DateTime now = DateTime::Now();

    if (!store_.seek(0, SeekOrigin::Begin)) { return ErrorCodeValue::VoteStoreAccessError; }

    const int ByteCount = 2 * sizeof(DateTime);
    DateTime dateTimes[2];

    // Read in two DateTimes
    auto bytesRead = store_.read(std::as_writable_bytes(std::span(dateTimes)));
    if (!bytesRead) { return ErrorCodeValue::VoteStoreAccessError; }
    if (*bytesRead == ByteCount)
    {
        state.setGlobalTicket(dateTimes[0]);
        state.setSuperTicket(dateTimes[1]);

        WriteInfo(TraceTicketFile,
            "Ticket file for {0} loaded: {1}",
            VoteId, state);
        return ErrorCodeValue::Success;
    }

    if (*bytesRead == 0 && shouldZeroTicketOnAbsentFile_)
    {
        state.GlobalTicket = DateTime::Zero;
        state.SuperTicket = DateTime::Zero;

        WriteInfo(TraceTicketFile,
            "Tickets not found for {0}, tickets set to zero",
            VoteId);
    }
    else
    {
        if (*bytesRead == 0)
        {
            WriteError(TraceTicketFile,
                "Ticket file not found for {0}, tickets set to lease interval",
                VoteId);
        }
        else
        {
            WriteError(TraceTicketFile,
                "Invalid data in ticket file for {0} ignored",
                VoteId);
        }
        state.GlobalTicket = now + config.GlobalTicketLeaseDuration;
        state.SuperTicket = now + config.BootstrapTicketLeaseDuration;
    }

    ErrorCode error = OnSetGlobalTicket(state.GlobalTicket);
    if (error.IsSuccess())
    {
        error = OnSetSuperTicket(state.SuperTicket);
    }

    if (!error.IsSuccess())
    {
        store_.close();
    }

    return error;
}

Common::ErrorCode SeedNodeProxy::WriteData(int offset, DateTime ticket)
{
    try
    {
        File::require(store_.seek(offset, Common::SeekOrigin::Begin));
        File::require(store_.write_all(std::as_bytes(std::span(&ticket, 1))));
        File::require(store_.flush());
        return ErrorCodeValue::Success;
    }
    catch(std::system_error const & e)
    {
        WriteError(TraceTicketFile,
            "{0} failed to update the vote store: {1}",
            VoteId, e);

        return ErrorCodeValue::VoteStoreAccessError;
    }
}

ErrorCode SeedNodeProxy::OnSetGlobalTicket(Common::DateTime globalTicket)
{
    WriteInfo(TraceTicketFile, "{0} Writing GlobalTicket to file: {1}", VoteId, globalTicket);
    return WriteData(0, globalTicket);
}

ErrorCode SeedNodeProxy::OnSetSuperTicket(Common::DateTime superTicket)
{
    WriteInfo(TraceTicketFile, "{0} Writing SuperTicket to file: {1}", VoteId, superTicket);
    return WriteData(sizeof(DateTime), superTicket);
}

ErrorCode SeedNodeProxy::OnOpen()
{
    return ErrorCodeValue::Success;
}

ErrorCode SeedNodeProxy::OnClose()
{
    Cleanup();
    return ErrorCodeValue::Success;
}

void SeedNodeProxy::OnAbort()
{
    Cleanup();
}

void SeedNodeProxy::Cleanup()
{
    if (isAcquired_)
    {
        try
        {
            File::require(store_.close());
        }
        catch(std::system_error const & e)
        {
            WriteError(TraceTicketFile,
                "{0} failed to close the vote store: {1}",
                VoteId, e);
        }

        isAcquired_ = false;
    }
}

NodeConfig SeedNodeProxy::GetConfig()
{
    return this->seedConfig_;
}

AsyncOperationSPtr SeedNodeProxy::BeginArbitrate(
    SiteNode & siteNode,
    ArbitrationRequestBody const & request,
    TimeSpan timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    MessageUPtr message;

    if (request.Type == ArbitrationType::TwoWaySimple ||
        request.Type == ArbitrationType::TwoWayExtended ||
        request.Type == ArbitrationType::RevertToReject)
    {
        message = FederationMessage::GetArbitrateRequest().CreateMessage(request);
    }
    else if (request.Type == ArbitrationType::KeepAlive)
    {
        message = FederationMessage::GetArbitrateKeepAlive().CreateMessage(request);
    }
    else
    {
        message = FederationMessage::GetExtendedArbitrateRequest().CreateMessage(request);
    }

    PartnerNodeSPtr seedNode = std::make_shared<PartnerNode>(this->GetConfig(), siteNode);

    // TODO: use one-way & extend request for RevertToReject after arbitrators all move to new version
    if (request.Type == ArbitrationType::RevertToNeutral ||
        request.Type == ArbitrationType::KeepAlive)
    {
        siteNode.Send(std::move(message), seedNode);
        return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
            ErrorCode::Success(),
            OperationContextCallback<bool>(callback, true), 
            parent);
    }
    else
    {
        return siteNode.BeginSendRequest(std::move(message), seedNode, timeout, callback, parent);
    }
}

ErrorCode SeedNodeProxy::EndArbitrate(AsyncOperationSPtr const & operation,
    SiteNode & siteNode,
    /* [out] */ ArbitrationReplyBody & result)
{
    if (operation->PopOperationContext<bool>())
    {
        return CompletedAsyncOperation::End(operation);
    }

    MessageUPtr reply;
    ErrorCode error = siteNode.EndSendRequest(operation, reply);
    if (error.IsSuccess())
    {
        if (!reply->GetBody<ArbitrationReplyBody>(result))
        {
            error = reply->FaultErrorCodeValue;
        }
    }

    return error;
}
