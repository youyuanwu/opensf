// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    using ::_delete;

    class DnsRemoteQueryOp :
        public StateMachineBase
    {
        K_FORCE_SHARED(DnsRemoteQueryOp);

        BEGIN_STATEMACHINE_DEFINITION
            DECLARE_STATES_11(InitNetworkParams, NextDnsServer, \
                TransportOpen, TransportClose, StartReceiveResponseOp, SendQuery, \
                SuccessfullyReceivedResponse, FailedToGetResponse, ShouldTryNextDnsServer, \
                RemoteQuerySucceeded, RemoteQueryFailed)
            BEGIN_TRANSITIONS
                TRANSITION(Start, InitNetworkParams)
                TRANSITION_BOOL(InitNetworkParams, NextDnsServer, RemoteQueryFailed)
                TRANSITION_BOOL(NextDnsServer, TransportOpen, RemoteQueryFailed)
                TRANSITION_BOOL(TransportOpen, SendQuery, FailedToGetResponse)
                TRANSITION_BOOL(SendQuery, StartReceiveResponseOp, FailedToGetResponse)
                TRANSITION(StartReceiveResponseOp, SuccessfullyReceivedResponse)
                TRANSITION(SuccessfullyReceivedResponse, TransportClose)
                TRANSITION(FailedToGetResponse, TransportClose)
                TRANSITION(TransportClose, ShouldTryNextDnsServer)
                TRANSITION_BOOL(ShouldTryNextDnsServer, NextDnsServer, RemoteQuerySucceeded)
                TRANSITION(RemoteQuerySucceeded, End)
                TRANSITION(RemoteQueryFailed, End)
            END_TRANSITIONS
        END_STATEMACHINE_DEFINITION

        virtual void OnBeforeStateChange(
            LPCWSTR fromState,
            LPCWSTR toState
            ) override;

    public:
        typedef KDelegate<void(KBuffer&, ULONG, PVOID)> DnsRemoteQueryOpCallback;

    public:
        static void Create(
            DnsRemoteQueryOp::SPtr& spRemoteQueryOp,
            KAllocator& allocator,
            IDnsTracer& tracer,
            INetIoManager& netIoManager,
            IDnsParser& dnsParser,
            INetworkParams& networkParams,
            const DnsServiceParams& params
        );

    private:
        DnsRemoteQueryOp(
            IDnsTracer& tracer,
            INetIoManager& netIoManager,
            IDnsParser& dnsParser,
            INetworkParams& networkParams,
            const DnsServiceParams& params
        );

    public:
        void StartRemoteQuery(
            KAsyncContextBase* const parent,
            KStringView& activityId,
            KBuffer& buffer,
            IDnsMessage& message,
            DnsRemoteQueryOpCallback callback,
            PVOID context = nullptr
        );

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCompleted() override;
        virtual void OnReuse() override;
        virtual void OnCancel() override;

    private:
        void OnRecurseCompleted(
            IDnsRecord& question,
            KArray<KUri::SPtr>& arrResults
        );

        void OnRemoteDnsQueryCompleted(
            NTSTATUS status,
            KBuffer& buffer,
            ULONG bytesRead
        );

        void OnDnsQueryCompleted(
            NTSTATUS status,
            ULONG bytesSent
        );

        void OnUdpListenerClosed(
            NTSTATUS status
        );

    private:
        IDnsTracer& _tracer;
        IDnsParser& _dnsParser;
        INetworkParams& _networkParams;
        const DnsServiceParams& _params;

        KStringView _activityId;
        IDnsMessage::SPtr _spQueryMessage;
        IDnsMessage::SPtr _spResultMessage;
        DnsRemoteQueryOpCallback _callback;
        KBuffer::SPtr _spBuffer;
        ULONG _numberOfBytesInBuffer;
        PVOID _context;

        ULONG _currentDnsServerIndex;
        ULONG _currentDnsServiceIp;
        IUdpListener::SPtr _spUdpListener;
    };
}
