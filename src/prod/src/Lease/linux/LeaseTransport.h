// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

typedef Transport::IDatagramTransportSPtr PLEASE_TRANSPORT;
typedef Transport::ISendTarget::SPtr PTRANSPORT_SENDTARGET;

typedef void (*TRANSPORT_MESSAGE_RECEIVED_CALLBACK)(PLEASE_TRANSPORT Listener, PTRANSPORT_SENDTARGET const & Target, PVOID Message, std::uint32_t MessageSize, PVOID State);
typedef void (*TRANSPORT_MESSAGE_SENDING_CALLBACK)(PVOID State, BOOLEAN sending);

NTSTATUS TransportCreate(
    /* [in] */ PTRANSPORT_LISTEN_ENDPOINT pAddress,
    Transport::SecuritySettings const* securitySettings,
    /* [in] */ PVOID Context,
    /* [out] */ PLEASE_TRANSPORT & transport);

NTSTATUS TransportListen(PLEASE_TRANSPORT const & transport, /* [in] */ TRANSPORT_MESSAGE_RECEIVED_CALLBACK callback, /* [in] */ PVOID state);
void TransportRelease(PLEASE_TRANSPORT & transport);

VOID TransportAbortConnections(/* [in] */ PTRANSPORT_SENDTARGET const & Target);
void TransportClearConnections(/* [in] */ PLEASE_TRANSPORT const & Transport);

struct _LEASE_AGENT_CONTEXT;
NTSTATUS TransportClose(_LEASE_AGENT_CONTEXT* leaseAgent);
VOID TransportAbort(_LEASE_AGENT_CONTEXT* pTransport);
bool IsTransportClosed(_LEASE_AGENT_CONTEXT const* pTransport);

NTSTATUS TransportResolveTarget(/* [in] */ PLEASE_TRANSPORT const & pTransport, /* [in] */ PTRANSPORT_LISTEN_ENDPOINT address, /* [out] */ PTRANSPORT_SENDTARGET & ppTarget);
NTSTATUS TransportReleaseTarget(/* [in] */ PTRANSPORT_SENDTARGET & pTarget);
NTSTATUS TransportBlockConnection(/* [in] */ PTRANSPORT_SENDTARGET const & Target, /* [in] */ BOOLEAN isBlocking);

std::wstring const & TransportListenEndpoint(/* [in] */ PTRANSPORT_SENDTARGET Target);
std::wstring const & TransportTargetEndpoint(/* [in] */ PTRANSPORT_SENDTARGET Target);
unsigned short TransportTargetSenderListenPort(/* [in] */ PTRANSPORT_SENDTARGET Target);
PWCHAR TransportIdentifier(/* [in] */ PLEASE_TRANSPORT const & Transport);
PWCHAR TransportIdentifier(/* [in] */ PTRANSPORT_LISTEN_ENDPOINT endpoint);
PWCHAR TransportTargetIdentifier(/* [in] */ PTRANSPORT_SENDTARGET const & Target);

NTSTATUS ListenEndpointToWString(
    TRANSPORT_LISTEN_ENDPOINT const * endpoint,
    /* [out][byte_count(sizeInBytes)] */ PWCHAR string,
    std::uint16_t sizeInBytes);

NTSTATUS TransportSendBuffer(/* [in] */ PTRANSPORT_SENDTARGET const & pTarget, /* [in] */ PVOID Buffer, std::uint32_t Size);
NTSTATUS TransportSendBufferNotification(
    /* [in] */ PTRANSPORT_SENDTARGET const & pTarget,
    /* [in] */ PVOID Buffer,
    std::uint32_t Size,
    /* [in][optional] */ TRANSPORT_MESSAGE_SENDING_CALLBACK messageSendingCallback,
    /* [in][optional] */ PVOID sendingCallbackState);
