// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

typedef Transport::IDatagramTransportSPtr PLEASE_TRANSPORT;
typedef Transport::ISendTarget::SPtr PTRANSPORT_SENDTARGET;

typedef void (*TRANSPORT_MESSAGE_RECEIVED_CALLBACK)(PLEASE_TRANSPORT Listener, PTRANSPORT_SENDTARGET const & Target, PVOID Message, ULONG MessageSize, PVOID State);
typedef void (*TRANSPORT_MESSAGE_SENDING_CALLBACK)(PVOID State, BOOLEAN sending);

NTSTATUS TransportCreate(
    PTRANSPORT_LISTEN_ENDPOINT pAddress,
    Transport::SecuritySettings const* securitySettings,
    PVOID Context,
    PLEASE_TRANSPORT & transport);

NTSTATUS TransportListen(PLEASE_TRANSPORT const & transport, TRANSPORT_MESSAGE_RECEIVED_CALLBACK callback, PVOID state);
void TransportRelease(PLEASE_TRANSPORT & transport);

VOID TransportAbortConnections(PTRANSPORT_SENDTARGET const & Target);
void TransportClearConnections(PLEASE_TRANSPORT const & Transport);

struct _LEASE_AGENT_CONTEXT;
NTSTATUS TransportClose(_LEASE_AGENT_CONTEXT* leaseAgent);
VOID TransportAbort(_LEASE_AGENT_CONTEXT* pTransport);
bool IsTransportClosed(_LEASE_AGENT_CONTEXT const* pTransport);

NTSTATUS TransportResolveTarget(PLEASE_TRANSPORT const & pTransport, PTRANSPORT_LISTEN_ENDPOINT address, PTRANSPORT_SENDTARGET & ppTarget);
NTSTATUS TransportReleaseTarget(PTRANSPORT_SENDTARGET & pTarget);
NTSTATUS TransportBlockConnection(PTRANSPORT_SENDTARGET const & Target, BOOLEAN isBlocking);

std::wstring const & TransportListenEndpoint(PTRANSPORT_SENDTARGET Target);
std::wstring const & TransportTargetEndpoint(PTRANSPORT_SENDTARGET Target);
unsigned short TransportTargetSenderListenPort(PTRANSPORT_SENDTARGET Target);
PWCHAR TransportIdentifier(PLEASE_TRANSPORT const & Transport);
PWCHAR TransportIdentifier(PTRANSPORT_LISTEN_ENDPOINT endpoint);
PWCHAR TransportTargetIdentifier(PTRANSPORT_SENDTARGET const & Target);

NTSTATUS ListenEndpointToWString(
    TRANSPORT_LISTEN_ENDPOINT const * endpoint,
    PWCHAR string,
    USHORT sizeInBytes);

NTSTATUS TransportSendBuffer(PTRANSPORT_SENDTARGET const & pTarget, PVOID Buffer, ULONG Size);
NTSTATUS TransportSendBufferNotification(
    PTRANSPORT_SENDTARGET const & pTarget,
    PVOID Buffer,
    ULONG Size,
    TRANSPORT_MESSAGE_SENDING_CALLBACK messageSendingCallback,
    PVOID sendingCallbackState);
