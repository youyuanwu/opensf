// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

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
            /* [in] */ LPCWSTR fromState,
            /* [in] */ LPCWSTR toState
            ) override;

    public:
        typedef KDelegate<void(/* [in] */ KBuffer&, /* [in] */ std::uint32_t, /* [in][optional] */ PVOID)> DnsRemoteQueryOpCallback;

    public:
        static void Create(
            /* [out] */ DnsRemoteQueryOp::SPtr& spRemoteQueryOp,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    private:
        DnsRemoteQueryOp(
            /* [in] */ IDnsTracer& tracer,
            /* [in] */ INetIoManager& netIoManager,
            /* [in] */ IDnsParser& dnsParser,
            /* [in] */ INetworkParams& networkParams,
            /* [in] */ const DnsServiceParams& params
        );

    public:
        void StartRemoteQuery(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in] */ KStringView& activityId,
            /* [in] */ KBuffer& buffer,
            /* [in] */ IDnsMessage& message,
            /* [in] */ DnsRemoteQueryOpCallback callback,
            /* [in][optional] */ PVOID context = nullptr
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
            /* [in] */ IDnsRecord& question,
            /* [in] */ KArray<KUri::SPtr>& arrResults
        );

        void OnRemoteDnsQueryCompleted(
            /* [in] */ NTSTATUS status,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t bytesRead
        );

        void OnDnsQueryCompleted(
            /* [in] */ NTSTATUS status,
            /* [in] */ std::uint32_t bytesSent
        );

        void OnUdpListenerClosed(
            /* [in] */ NTSTATUS status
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
        std::uint32_t _numberOfBytesInBuffer;
        PVOID _context;

        std::uint32_t _currentDnsServerIndex;
        std::uint32_t _currentDnsServiceIp;
        IUdpListener::SPtr _spUdpListener;
    };
}
