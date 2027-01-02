// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Endpoint.h"
#include "Common/Global.h"
#include "Common/Socket.h"
#include "LeaseTypes.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Transport/TcpTransportUtility.h"
#include "Transport/TcpIoContext.h"
#include "Common/ByteBuffer.h"
#include "Common/TimeSpan.h"
#include "Transport/MessageBodyTypes.h"
#include "ServiceModel/transport/SecurityProvider.h"
#include "Transport/BufferTypes.h"
#include "ServiceModel/federation/NodeId.h"
#include "Transport/LTBufferFactory.h"
#include "Transport/SecurityUtil.h"
#include "Federation/FederationConfig.h"

import std;
import opensf.common.tracing;

using namespace Transport;
using namespace Common;

namespace
{
    const StringLiteral TraceType("LeaseTransport");
}

NTSTATUS TransportCreate(
    PTRANSPORT_LISTEN_ENDPOINT pAddress,
    SecuritySettings const* securitySettings,
    bool lookupOnly,
    PLEASE_TRANSPORT & transport)
{
    // Address-only lookup contexts never listen and have no credentials.
    bool useSscTls = false;
    if (!lookupOnly)
    {
        auto error = SecurityUtil::ReadUseSscTls(Config(), L"Lease", useSscTls);
        if (!error.IsSuccess()) return error.ToHResult();
        if (useSscTls && !securitySettings) return ErrorCodeValue::InvalidCredentials;
    }

    auto listenAddress = TcpTransportUtility::ConstructAddressString(pAddress->Address, pAddress->Port);
    transport = DatagramTransportFactory::CreateTcp(listenAddress, listenAddress, L"lease");
    // Keep lease traffic independent of application I/O and the Common thread pool.
    static auto leaseIo = make_global<TcpIoService>(2);
    transport->SetIoService(*leaseIo);
    transport->SetReadDispatchAsync(false);
    transport->SetWriteDispatchAsync(false);
    transport->SetBufferFactory(std::make_unique<LTBufferFactory>());
    transport->DisableListenInstanceMessage();
    transport->DisableThrottle();
    transport->SetConnectionOpenTimeout(Federation::FederationConfig::GetConfig().ConnectionOpenTimeout);

    if (securitySettings)
    {
        if (!securitySettings->IsRemotePeer() ||
            (securitySettings->SecurityProvider() != SecurityProvider::None &&
             securitySettings->SecurityProvider() != SecurityProvider::Ssl))
            return STATUS_INVALID_PARAMETER;
        auto error = useSscTls ? transport->SetSscSecurity(*securitySettings) : transport->SetSecurity(*securitySettings);
        if (!error.IsSuccess()) return error.ToHResult();
    }

    return STATUS_SUCCESS;
}

NTSTATUS TransportListen(PLEASE_TRANSPORT const & transport, /* [in] */ TRANSPORT_MESSAGE_RECEIVED_CALLBACK callback, /* [in] */ PVOID state)
{
    transport->SetMessageHandler([callback, state] (MessageUPtr & message, ISendTarget::SPtr const & sender) {
        std::vector<const_buffer> buffers;
        if (!message->GetBody(buffers))
        {
            LeaseTrace::WriteError(TraceType, "failed to get body buffers from incoming message");
            sender->Reset();
            return;
        }

        std::size_t totalBytes = 0;
        for(auto const & buffer : buffers)
        {
            totalBytes += buffer.size();
        }

        auto bufUPtr = std::make_unique<std::byte[]>(totalBytes);
        auto buf = bufUPtr.get(); 

        auto ptr = buf;
        for(auto const & buffer : buffers)
        {
            memcpy(ptr, buffer.data(), buffer.size());
            ptr += buffer.size();
        }

        callback(NULL, sender, buf, totalBytes, state);//jc
    });

    return transport->Start().ToHResult();
}

void TransportRelease(PLEASE_TRANSPORT & transport)
{
    transport.reset();
}

VOID TransportAbortConnections(/* [in] */ PTRANSPORT_SENDTARGET const & Target)
{
    Target->Reset();
}

void TransportClearConnections(/* [in] */ PLEASE_TRANSPORT const & Transport)
{
    Transport->Test_Reset();
}

static TimeSpan TransportStopWait = TimeSpan::FromSeconds(10);
NTSTATUS TransportClose(_LEASE_AGENT_CONTEXT* leaseAgent)
{
    leaseAgent->Transport->Stop(TransportStopWait);
    leaseAgent->TransportClosed = true;
    return STATUS_SUCCESS;
}

VOID TransportAbort(_LEASE_AGENT_CONTEXT* leaseAgent)
{
    leaseAgent->Transport->Stop(TransportStopWait);
}

bool IsTransportClosed(_LEASE_AGENT_CONTEXT const* leaseAgent)
{
    return leaseAgent->TransportClosed;
}

NTSTATUS TransportResolveTarget(/* [in] */ PLEASE_TRANSPORT const & Transport, /* [in] */ PTRANSPORT_LISTEN_ENDPOINT Address, /* [out] */ PTRANSPORT_SENDTARGET & target)
{
    target = Transport->ResolveTarget(TcpTransportUtility::ConstructAddressString(Address->Address, Address->Port));
    return STATUS_SUCCESS;
}

NTSTATUS TransportReleaseTarget(/* [in] */ PTRANSPORT_SENDTARGET & Target)
{
    Target.reset();
    return STATUS_SUCCESS;
}

NTSTATUS TransportBlockConnection(/* [in] */ PTRANSPORT_SENDTARGET const & Target, /* [in] */ BOOLEAN isBlocking)
{
    //LINUXTODO consider use UnreliabableTransport
    if (isBlocking)
    {
        Target->Test_Block();
    }
    else
    {
        Target->Test_Unblock();
    }

    return STATUS_SUCCESS;
}



std::wstring const & TransportListenEndpoint(/* [in] */ PTRANSPORT_SENDTARGET Target)
{
    return Target->LocalAddress();//jc return &(Transport->InputListenEndpoint());
}

std::wstring const & TransportTargetEndpoint(/* [in] */ PTRANSPORT_SENDTARGET Target)
{
    return Target->Address();//jc return &(Target->GetAddress());
}

unsigned short TransportTargetSenderListenPort(/* [in] */ PTRANSPORT_SENDTARGET Target)
{
    return 0;//jc return Target->GetSenderListenPort();
}

PWCHAR TransportIdentifier(/* [in] */ PLEASE_TRANSPORT const & Transport)
{
    return (PWCHAR)Transport->IdString.c_str();
}

PWCHAR TransportIdentifier(/* [in] */ PTRANSPORT_LISTEN_ENDPOINT endpoint)
{
    return (PWCHAR) TcpTransportUtility::ConstructAddressString(endpoint->Address, endpoint->Port).c_str();
}

PWCHAR TransportTargetIdentifier(/* [in] */ PTRANSPORT_SENDTARGET const & Target)
{
    return (PWCHAR)Target->Id().c_str();
}

NTSTATUS ListenEndpointToWString(
    TRANSPORT_LISTEN_ENDPOINT const * endpoint,
    /* [out][byte_count(sizeInBytes)] */ PWCHAR string,
    std::uint16_t sizeInBytes)
{
    auto listenAddress = TcpTransportUtility::ConstructAddressString(endpoint->Address, endpoint->Port);
    auto toCopy = (listenAddress.size() + 1) * sizeof(WCHAR);
    if (sizeInBytes < toCopy) return STATUS_INVALID_PARAMETER;

    memcpy(string, listenAddress.c_str(), toCopy);
    return STATUS_SUCCESS;
}

NTSTATUS TransportSendBuffer(/* [in] */ PTRANSPORT_SENDTARGET const & pTarget, /* [in] */ PVOID Buffer, std::uint32_t Size)
{
    return TransportSendBufferNotification(pTarget, Buffer, Size, NULL, NULL);
}

NTSTATUS TransportSendBufferNotification(/* [in] */ PTRANSPORT_SENDTARGET const & Target, /* [in] */ PVOID Buffer, std::uint32_t Size, /* [in][optional] */ TRANSPORT_MESSAGE_SENDING_CALLBACK messageSendingCallback, /* [in][optional] */ PVOID sendingCallbackState)
{
    if (Target == nullptr)
    {
        ExFreePool(Buffer);
        return STATUS_INVALID_PARAMETER;
    }

    //LINUXTODO, consider derive lease message type from IFabricSerializble,
    //instead of relying on SerializeLeaseMessage and DeserializeLeaseMessage
    std::vector<const_buffer> bufferList(1, const_buffer(Buffer, Size));
    auto msg = std::make_unique<Message>(
        bufferList,
        [] (std::vector<Common::const_buffer> const &, void * buffer) { ExFreePool(buffer); },
        Buffer);

    auto error = Target->SendOneWay(std::move(msg), TimeSpan::MaxValue);
    NTSTATUS status = error.ToHResult();
    if (ktl::status::succeeded(status))
    {
        //LINUXTODO consider support sending callback in IDatagramTransport
        if (messageSendingCallback)
        Threadpool::Post([=] { messageSendingCallback(sendingCallbackState, true); });
    }

    return status;
}
